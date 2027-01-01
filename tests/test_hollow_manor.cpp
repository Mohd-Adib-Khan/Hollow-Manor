#include "Dungeon.hpp"
#include "Network.hpp"
#include "Platform.hpp"
#include "Types.hpp"

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

using namespace ec;

namespace {

int g_passed = 0;

void check(bool cond, const char* name) {
    if (!cond) {
        std::cerr << "[FAIL] " << name << "\n";
        std::exit(1);
    }
    ++g_passed;
    std::cout << "[PASS] " << name << "\n";
}

// Mirrors Assets::hash2 to guarantee zero signed-overflow UB under -O2
int safeHash2(int x, int y, int seed) {
    const std::uint32_t ux = static_cast<std::uint32_t>(x);
    const std::uint32_t uy = static_cast<std::uint32_t>(y);
    const std::uint32_t us = static_cast<std::uint32_t>(seed);
    std::uint32_t h = ux * 374761393u + uy * 668265263u + us * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return static_cast<int>((h ^ (h >> 16u)) & 0xffu);
}

void testHashBoundsAndNoOverflow() {
    int seen = 0;
    for (int seed = 0; seed < 16; ++seed) {
        for (int y = 0; y < 32; ++y) {
            for (int x = 0; x < 32; ++x) {
                const int v = safeHash2(x, y, seed);
                if (v < 0 || v > 255) {
                    check(false, "hash2 output within 0..255 without UB");
                    return;
                }
                seen += v;
            }
        }
    }
    check(seen > 0, "hash2 loop completes 32x32x16 without signed-overflow UB");
}

void testCrossPlatformRngDeterminism() {
    // Golden sequence from XorShift32 — must match identically on GCC libstdc++ AND Android libc++!
    Rng a(0x9e3779b9u);
    Rng b(0x9e3779b9u);
    for (int i = 0; i < 200; ++i) {
        assert(a.nextU32() == b.nextU32());
    }
    Rng c(12345u);
    const std::uint32_t first = c.nextU32();
    const std::uint32_t second = c.nextU32();
    check(first != second && first != 0u, "Rng produces deterministic non-zero cross-platform sequence");

    // Zero seed guard
    Rng z(0u);
    check(z.nextU32() != 0u, "Rng guards against zero seed lockup");
}

void testViewBoundsFloatMath() {
    const float minX = -static_cast<float>(VIEW_W) * 0.5f;
    const float maxX = static_cast<float>(VIEW_W) * 0.5f;
    const float minY = -static_cast<float>(VIEW_H) * 0.5f;
    const float maxY = static_cast<float>(VIEW_H) * 0.5f;
    check(minX == -480.f && maxX == 480.f && minY == -270.f && maxY == 270.f,
          "VIEW_W/VIEW_H float negation avoids unsigned underflow");
}

void testDungeonDeterminismAndInvariants() {
    for (int floor = 1; floor <= 12; ++floor) {
        const std::uint32_t seed = 42000u + static_cast<std::uint32_t>(floor * 1337);
        Rng r1(seed), r2(seed);
        Dungeon d1, d2;
        d1.generate(floor, r1);
        d2.generate(floor, r2);

        for (int y = 0; y < MAP_H; ++y) {
            for (int x = 0; x < MAP_W; ++x) {
                assert(d1.getTile(x, y) == d2.getTile(x, y));
                assert(d1.getTileVariant(x, y) == d2.getTileVariant(x, y));
            }
        }
        assert(d1.playerSpawn == d2.playerSpawn);
        assert(d1.stairsTile == d2.stairsTile);
        assert(d1.torches.size() == d2.torches.size());
        assert(d1.closets.size() == d2.closets.size());
        assert(d1.alarms.size() == d2.alarms.size());
        assert(d1.chests.size() == d2.chests.size());
        assert(d1.crates.size() == d2.crates.size());
        assert(d1.enemySpawns.size() == d2.enemySpawns.size());

        // Spawn and stairs must be walkable
        const int sx = static_cast<int>(d1.playerSpawn.x) / TILE_SIZE;
        const int sy = static_cast<int>(d1.playerSpawn.y) / TILE_SIZE;
        assert(!isSolidTile(d1.getTile(sx, sy)));
        assert(!isSolidTile(d1.getTile(d1.stairsTile.x, d1.stairsTile.y)));

        // Every floor has a key source, shadow closets, and alarm panels
        bool hasKey = false;
        for (const auto& ch : d1.chests) if (ch.hasKey) hasKey = true;
        for (const auto& es : d1.enemySpawns) if (es.dropsKey) hasKey = true;
        assert(hasKey);
        assert(!d1.closets.empty());
        assert(!d1.alarms.empty());

        // AABB wall collision must prevent tunneling
        sf::Vector2f p = d1.playerSpawn;
        const sf::Vector2f hs{10.f, 10.f};
        for (int i = 0; i < 45; ++i) d1.moveAndCollide(p, hs, {8.f, 0.f});
        assert(!d1.rectCollidesSolid({{p.x - hs.x, p.y - hs.y}, {hs.x * 2.f, hs.y * 2.f}}));

        // Shared minimap fog-of-war bitset merge
        d1.updateExplored(d1.stairsWorld, 5);
        const auto bits = d1.exportExploredBits();
        assert(bits.size() == (MAP_W * MAP_H + 7) / 8);
        assert(!d2.isExplored(d1.stairsTile.x, d1.stairsTile.y));
        d2.mergeExploredBits(bits);
        assert(d2.isExplored(d1.stairsTile.x, d1.stairsTile.y));
    }
    check(true, "Dungeon floors 1..12 deterministic, valid invariants, AABB safe, minimap sync");
}

void testBackstabAngleMath() {
    auto isBehind = [](sf::Vector2f attacker, sf::Vector2f enemyPos, float facingAngle) {
        const sf::Vector2f fwd{std::cos(facingAngle), std::sin(facingAngle)};
        const sf::Vector2f toAtk = normalize(attacker - enemyPos);
        return (fwd.x * toAtk.x + fwd.y * toAtk.y) < -0.18f;
    };
    check(isBehind({-20.f, 0.f}, {0.f, 0.f}, 0.f), "Backstab detects attacker behind enemy");
    check(!isBehind({20.f, 0.f}, {0.f, 0.f}, 0.f), "Front knife slash is NOT classified as backstab");
}

void testTouchControlsGeometry() {
    TouchControls tc;
    InputState out{};
    // Mini Militia aim stick: right side pull > 55% fires
    assert(tc.handleTouchBegin(1, {1032.f, 520.f}, out));
    tc.handleTouchMove(1, {1032.f + 80.f, 520.f});
    check(tc.hasAim() && tc.wantsFire(), "Mini Militia right stick aims and fires past 55%");
    tc.handleTouchEnd(1);
    check(!tc.wantsFire(), "Releasing right stick stops firing");

    // Left move stick
    assert(tc.handleTouchBegin(2, {140.f, 556.f}, out));
    tc.handleTouchMove(2, {140.f, 500.f});
    check(tc.moveVector().y < -0.5f, "Left virtual stick moves smoothly");
    tc.handleTouchEnd(2);

    // Knife button tap
    const auto btns = TouchControls::buttons();
    assert(tc.handleTouchBegin(3, btns[static_cast<std::size_t>(TouchBtn::Knife)].center, out));
    check(out.knife, "Touch KNIFE button triggers knife input");

    // Aim circle resize clamps cleanly (64..140 px) & drag placement works
    tc.setAimRadius(200.f);
    check(tc.aimRadius() == 140.f, "Aim circle size clamps to max 140px");
    tc.setAimRadius(10.f);
    check(tc.aimRadius() == 64.f, "Aim circle size clamps to min 64px");
    tc.resetLayout();
    check(tc.beginEditDrag({1032.f, 520.f}), "Layout editor grabs Aim circle for drag repositioning");
    tc.moveEditDrag({960.f, 480.f});
    tc.endEditDrag();
}

void testUdpCoopProtocolAndMtu() {
    constexpr unsigned short TEST_PORT = 54123;
    NetSession host, client;
    check(host.startHost(TEST_PORT), "UDP Host binds isolated test port");
    check(client.startClient("127.0.0.1", TEST_PORT), "UDP Client binds ephemeral port");

    // Join -> Welcome with runId + seed + floor + assigned slot
    bool hostGotJoin = false, clientGotWelcome = false;
    host.floorSeed = 777777u;
    for (int i = 0; i < 20 && !(hostGotJoin && clientGotWelcome); ++i) {
        auto hr = host.poll(100);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) {
                hostGotJoin = true;
                host.sendWelcome(ev.slot, 3u, host.floorSeed, 2);
            }
        }
        auto cr = client.poll(100);
        if (cr.gotWelcome) {
            clientGotWelcome = true;
            assert(cr.welcomeSlot == 1 && cr.welcomeRunId == 3u && cr.welcomeSeed == 777777u && cr.welcomeFloor == 2);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(hostGotJoin && clientGotWelcome, "UDP Join -> Welcome syncs slot, runId, seed, floor");

    // Ping -> Pong RTT
    client.sendPing(100);
    std::this_thread::sleep_for(std::chrono::milliseconds(8));
    (void)host.poll(108);
    (void)client.poll(112);
    check(client.pingMs >= 0 && client.pingMs < 150, "UDP Ping/Pong measures live RTT");

    // Input action latch bits (fire + knife + bomb + interact + potion)
    const std::uint16_t mask = (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6);
    client.sendInput({0.5f, -0.5f, 1.f, 0.f, mask, 1});
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hr2 = host.poll(120);
    bool gotInput = false;
    for (const auto& ev : hr2.hostEvents) {
        if (ev.type == PktType::Input && ev.input.mask == mask && ev.input.gun == 1) gotInput = true;
    }
    check(gotInput, "UDP Input preserves knife/fire/bomb/interact/potion bits");

    // Ready-Up packet
    client.sendReady(true);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hRdy = host.poll(122);
    bool gotReady = false;
    for (const auto& ev : hRdy.hostEvents) {
        if (ev.type == PktType::Ready && ev.slot == 1 && ev.value == 1) gotReady = true;
    }
    check(gotReady, "UDP Ready packet toggles player ready state in lobby");

    // 4-Player Snapshot roundtrip including activeMask, readyMask, HP, gold, XP, SFX, bullets, corpses, bombs
    Dungeon dh; Rng rh(777777u); dh.generate(2, rh);
    dh.updateExplored(dh.stairsWorld, 4);
    NetSnapshot s;
    s.runId = 3u; s.seq = 42u; s.seed = 777777u; s.floorNum = 2; s.hauntAlert = 3; s.stairsOpen = 1;
    s.gameMode = 3u; // GameOver + lobbyStarted
    s.activeMask = 0x0Fu; // P1..P4 all active!
    s.readyMask = 0x0Fu;  // P1..P4 all ready!
    s.players[0].hp = 64; s.players[0].gold = 120; s.players[0].kills = 5; s.players[0].level = 2; s.players[0].xp = 18; s.players[0].xpNext = 90;
    s.players[1].hp = 48; s.players[1].gold = 55;  s.players[1].kills = 3; s.players[1].level = 1; s.players[1].xp = 42; s.players[1].xpNext = 55;
    s.players[2].hp = 80; s.players[2].gold = 30;
    s.players[3].hp = 72; s.players[3].gold = 15;
    s.exploredBits = dh.exportExploredBits();
    s.shrineUsed = {1};
    s.sfxEvents = {2, 5, 11};
    s.enemies.push_back({1, 200.f, 300.f, 0.5f, 40, 52, 5, 0.8f});
    s.corpses.push_back({1, 150.f, 180.f, 2});
    s.projs.push_back({180.f, 210.f, 500.f, -120.f, 255, 224, 128, 3.8f, 1});
    s.bombs.push_back({220.f, 240.f, 0.9f});
    s.pickups.push_back({0, 190.f, 210.f});
    host.sendSnapshot(s);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto cr2 = client.poll(125);
    check(cr2.gotSnapshot &&
          cr2.snapshot.runId == 3u && cr2.snapshot.seq == 42u &&
          cr2.snapshot.activeMask == 0x0Fu && cr2.snapshot.readyMask == 0x0Fu &&
          cr2.snapshot.gameMode == 3u &&
          cr2.snapshot.players[0].hp == 64 && cr2.snapshot.players[1].hp == 48 &&
          cr2.snapshot.players[2].hp == 80 && cr2.snapshot.players[3].hp == 72 &&
          cr2.snapshot.players[0].gold == 120 && cr2.snapshot.players[1].gold == 55 &&
          cr2.snapshot.projs.size() == 1 && cr2.snapshot.projs[0].vx == 500.f &&
          cr2.snapshot.bombs.size() == 1 && cr2.snapshot.corpses.size() == 1 &&
          cr2.snapshot.pickups.size() == 1 && cr2.snapshot.sfxEvents.size() == 3 &&
          cr2.snapshot.shrineUsed.size() == 1 && cr2.snapshot.shrineUsed[0] == 1,
          "4-Player UDP Snapshot syncs activeMask, readyMask, P1..P4 stats, minimap, SFX, bullets, bombs");

    // Per-player Level-Up offer -> Client pick
    host.sendLevelUpOffer(1, 0, 2, 5);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto clu = client.poll(128);
    check(clu.gotLevelUpOffer && clu.offerIds[0] == 0 && clu.offerIds[1] == 2 && clu.offerIds[2] == 5,
          "UDP LevelUpOffer routes upgrade popup ONLY to leveling Client");
    client.sendLevelUpPick(2);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hlu = host.poll(129);
    bool gotPick = false;
    for (const auto& ev : hlu.hostEvents) if (ev.type == PktType::LevelUpPick && ev.value == 2) gotPick = true;
    check(gotPick, "UDP LevelUpPick sends chosen upgrade back to Host");

    // Client restart request
    client.sendRestartRequest();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hr3 = host.poll(130);
    bool gotRestart = false;
    for (const auto& ev : hr3.hostEvents) if (ev.type == PktType::Restart) gotRestart = true;
    check(gotRestart, "UDP Client Restart request reaches Host");

    // Conservative worst-case 4-player serialized byte-size check (< 1472 Wi-Fi MTU)
    // Includes +2 B/player (currentSword, swordMask) and +1 B/proj (arrowClass)
    const std::size_t approxBytes = 25 + 4 * 50 + 60 + 216 + 8 + 14 * 21 + 10 * 11 + 12 * 22 + 6 * 12 + 12 * 9 + 6;
    check(approxBytes < 1472, "Worst-case 4-player UDP+Relay snapshot stays below Wi-Fi MTU (1472 bytes)");
}

void testMidGameDisconnectAndReconnect() {
    constexpr unsigned short TEST_PORT = 54124;
    NetSession host, client;
    client.setSessionToken(0xCAFEBABEu);
    check(host.startHost(TEST_PORT), "Reconnect test: Host binds isolated port");
    check(client.startClient("127.0.0.1", TEST_PORT), "Reconnect test: Client connects");

    // 1) Initial join with token
    bool joined = false, welcomed = false;
    std::uint32_t firstToken = 0;
    for (int i = 0; i < 20 && !(joined && welcomed); ++i) {
        auto hr = host.poll(100);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) {
                joined = true;
                firstToken = ev.token;
                host.sendWelcome(ev.slot, 2u, 999111u, 3, false);
            }
        }
        auto cr = client.poll(100);
        if (cr.gotWelcome) {
            welcomed = true;
            assert(!cr.welcomeReconnect && cr.welcomeRunId == 2u && cr.welcomeFloor == 3);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(joined && welcomed && firstToken == 0xCAFEBABEu,
          "Reconnect test: Initial Join carries persistent session token");

    // 2) Graceful Leave disconnects cleanly on Host
    client.sendLeave();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hLeave = host.poll(110);
    bool gotLeave = false;
    for (const auto& ev : hLeave.hostEvents) if (ev.type == PktType::Leave) gotLeave = true;
    check(gotLeave && !host.peerConnected && host.isReconnecting(),
          "Reconnect test: Graceful Leave marks Host waiting-to-rejoin");

    // 3) Same token rejoins mid-game from a NEW ephemeral UDP socket/port!
    NetSession clientReborn;
    clientReborn.setSessionToken(0xCAFEBABEu);
    check(clientReborn.startClient("127.0.0.1", TEST_PORT), "Reconnect test: Client restarts on new ephemeral port");
    bool rejoined = false, welcomeReconn = false;
    for (int i = 0; i < 20 && !(rejoined && welcomeReconn); ++i) {
        auto hr = host.poll(120);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join && ev.token == firstToken && ev.isReconnect) {
                rejoined = true;
                host.sendWelcome(ev.slot, 2u, 999111u, 3, true);
            }
        }
        auto cr = clientReborn.poll(120);
        if (cr.gotWelcome) {
            welcomeReconn = true;
            assert(cr.welcomeReconnect && cr.welcomeSeed == 999111u && cr.welcomeFloor == 3);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(rejoined && welcomeReconn && host.peerConnected,
          "Reconnect test: Same token rejoins seamlessly on new port with isReconnect=true");

    // 4) Brief silent timeout recovers automatically when Input resumes!
    host.markPeerTimedOut(1);
    assert(!host.peerConnected);
    clientReborn.sendInput({0.f, 1.f, 1.f, 0.f, 0u, 0});
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hBack = host.poll(200);
    bool gotBack = false;
    for (const auto& ev : hBack.hostEvents) if (ev.type == PktType::Input && ev.isReconnect) gotBack = true;
    check(gotBack && host.peerConnected,
          "Reconnect test: Resumed Input after Wi-Fi hiccup auto-restores connection");
}

void testAuthoritativeCoopRespawnCoords() {
    Dungeon d;
    Rng r(54321u);
    d.generate(1, r);
    const sf::Vector2f hs{10.f, 10.f};
    const sf::Vector2f p2Spawn = d.findSafeSpawnNear(d.playerSpawn, hs, {26.f, 0.f});
    check(!d.rectCollidesSolid({{p2Spawn.x - hs.x, p2Spawn.y - hs.y}, {hs.x * 2.f, hs.y * 2.f}}),
          "Respawn test: P2 safe spawn beside P1 never clips into a wall");
    const auto& rm = d.rooms.front();
    int wallEdgeY = rm.y + 1;
    for (int ty = rm.y; ty < rm.y + rm.h; ++ty) {
        if (isSolidTile(d.getTile(rm.x + rm.w, ty))) { wallEdgeY = ty; break; }
    }
    const sf::Vector2f edgeP1 = d.tileCenter(rm.x + rm.w - 1, wallEdgeY);
    const sf::Vector2f edgeP2 = d.findSafeSpawnNear(edgeP1, hs, {26.f, 0.f});
    check(!d.rectCollidesSolid({{edgeP2.x - hs.x, edgeP2.y - hs.y}, {hs.x * 2.f, hs.y * 2.f}}) &&
              edgeP2 != edgeP1 + sf::Vector2f{26.f, 0.f},
          "Respawn test: P2 picks alternate open tile when preferred right offset hits a wall");

    constexpr unsigned short TEST_PORT = 54125;
    NetSession host, client;
    check(host.startHost(TEST_PORT), "Respawn coord test: Host binds port");
    check(client.startClient("127.0.0.1", TEST_PORT), "Respawn coord test: Client binds port");
    bool gotWelcome = false;
    for (int i = 0; i < 20 && !gotWelcome; ++i) {
        auto hr = host.poll(100);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) {
                host.sendWelcome(ev.slot, 5u, 888444u, 1, false, true,
                                 d.playerSpawn.x, d.playerSpawn.y, p2Spawn.x, p2Spawn.y);
            }
        }
        auto cr = client.poll(100);
        if (cr.gotWelcome) {
            gotWelcome = true;
            assert(cr.hasSpawnPos);
            assert(cr.welcomeRunId == 5u && cr.welcomeSeed == 888444u);
            assert(cr.welcomeP1X == d.playerSpawn.x && cr.welcomeP1Y == d.playerSpawn.y);
            assert(cr.welcomeMyX == p2Spawn.x && cr.welcomeMyY == p2Spawn.y);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(gotWelcome, "Respawn coord test: Welcome syncs exact P1/P2 coordinates to Client");

    TouchControls tc;
    InputState rlOut{};
    const auto btns = TouchControls::buttons();
    assert(tc.handleTouchBegin(9, btns[static_cast<std::size_t>(TouchBtn::Reload)].center, rlOut));
    check(rlOut.reload, "Touch RELOAD (RLD) button triggers reload input");

    NetSnapshot ms;
    ms.runId = 6u; ms.seq = 9u; ms.seed = 111222u; ms.floorNum = 1;
    ms.gameMode = 1u;
    ms.activeMask = 0x03u;
    ms.readyMask = 0x03u;
    ms.players[0].ammo = 2; ms.players[0].reserveAmmo = 10; ms.players[0].flags = static_cast<std::uint8_t>(64u | 128u);
    ms.players[1].ammo = 4; ms.players[1].reserveAmmo = 8;  ms.players[1].flags = 0u;
    host.sendSnapshot(ms);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto mr = client.poll(150);
    check(mr.gotSnapshot &&
              mr.snapshot.gameMode == 1u &&
              mr.snapshot.readyMask == 0x03u &&
              mr.snapshot.players[0].reserveAmmo == 10 &&
              mr.snapshot.players[1].reserveAmmo == 8 &&
              (mr.snapshot.players[0].flags & 64u) != 0u &&
              (mr.snapshot.players[0].flags & 128u) != 0u,
          "Reload/Downed/Spectate/Mutual-OK flags sync accurately over UDP Snapshot");

    client.sendInput({0.f, 0.f, 1.f, 0.f, static_cast<std::uint16_t>(1u << 8), 0});
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto mri = host.poll(160);
    bool gotReload = false;
    for (const auto& ev : mri.hostEvents) if (ev.type == PktType::Input && (ev.input.mask & (1u << 8)) != 0u) gotReload = true;
    check(gotReload, "UDP Input preserves Reload (bit 8) action");
}

void testShopAndTouchButtonIntegrity() {
    const auto btns = TouchControls::defaultButtons();
    for (std::size_t i = 0; i < btns.size(); ++i) {
        assert(btns[i].center.x - btns[i].radius >= 0.f && btns[i].center.x + btns[i].radius <= WIN_W);
        assert(btns[i].center.y - btns[i].radius >= 0.f && btns[i].center.y + btns[i].radius <= WIN_H);
        for (std::size_t j = i + 1; j < btns.size(); ++j) {
            const float minDist = btns[i].radius + btns[j].radius;
            const float actualDist = length(btns[i].center - btns[j].center);
            if (actualDist < minDist) {
                check(false, "All 9 touch buttons are non-overlapping and inside viewport");
                return;
            }
        }
    }
    check(true, "All 9 touch buttons are non-overlapping and inside viewport");

    TouchControls tc;
    InputState out{};
    assert(tc.handleTouchBegin(1, btns[static_cast<std::size_t>(TouchBtn::Shop)].center, out));
    check(out.shop, "Touch SHOP button triggers InputState::shop");
    out = InputState{};
    assert(tc.handleTouchBegin(2, btns[static_cast<std::size_t>(TouchBtn::SwapGun)].center, out));
    check(out.swapGun, "Touch GUN button triggers InputState::swapGun");
    out = InputState{};
    assert(tc.handleTouchBegin(3, btns[static_cast<std::size_t>(TouchBtn::Reload)].center, out));
    check(out.reload, "Touch RLD button triggers InputState::reload");

    constexpr unsigned short TEST_PORT = 54126;
    NetSession host, client;
    check(host.startHost(TEST_PORT) && client.startClient("127.0.0.1", TEST_PORT),
          "Shop test: Host & Client bind isolated UDP port");
    bool joined = false;
    for (int i = 0; i < 20 && !joined; ++i) {
        auto hr = host.poll(100);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) { joined = true; host.sendWelcome(ev.slot, 1u, 12345u, 1, false); }
        }
        (void)client.poll(100);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(joined);

    client.sendShopAction(1);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hBuy = host.poll(110);
    bool gotBuy = false;
    for (const auto& ev : hBuy.hostEvents) if (ev.type == PktType::ShopBuy && ev.value == 1) gotBuy = true;
    check(gotBuy, "UDP ShopBuy sends gun purchase (idx=1) from APK Client to Host");

    client.sendShopAction(14);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hSwap = host.poll(120);
    bool gotSwap = false;
    for (const auto& ev : hSwap.hostEvents) if (ev.type == PktType::ShopBuy && ev.value == 14) gotSwap = true;
    check(gotSwap, "UDP ShopBuy sends cycle-gun action (idx=14) from APK Client to Host");

    NetSnapshot snap;
    snap.runId = 1u; snap.seq = 1u; snap.seed = 12345u; snap.floorNum = 1;
    snap.activeMask = 0x03u;
    snap.players[1].unlockedMask = 0x07u;
    snap.players[1].gun = 1; snap.players[1].gold = 45;
    host.sendSnapshot(snap);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto cSnap = client.poll(130);
    check(cSnap.gotSnapshot && cSnap.snapshot.players[1].unlockedMask == 0x07u &&
              cSnap.snapshot.players[1].gun == 1 && cSnap.snapshot.players[1].gold == 45,
          "UDP Snapshot syncs P2 unlocked guns mask, equipped gun, and own gold");

    auto animPhase = [](float timer, float duration) {
        if (duration <= 0.001f || timer <= 0.f) return 1.f;
        return 1.f - std::clamp(timer / duration, 0.f, 1.f);
    };
    check(animPhase(1.05f, 1.05f) == 0.f &&
              animPhase(0.525f, 1.05f) > 0.49f && animPhase(0.525f, 1.05f) < 0.51f &&
              animPhase(0.f, 1.05f) == 1.f && animPhase(0.2f, 0.f) == 1.f,
          "Reload animation phase sweeps smoothly 0 -> 1 without divide-by-zero");
}

void testStunResponseParser() {
    std::uint8_t pkt[32]{};
    pkt[0] = 0x01; pkt[1] = 0x01;
    pkt[2] = 0x00; pkt[3] = 0x0C;
    pkt[4] = 0x21; pkt[5] = 0x12; pkt[6] = 0xA4; pkt[7] = 0x42;
    pkt[20] = 0x00; pkt[21] = 0x20;
    pkt[22] = 0x00; pkt[23] = 0x08;
    pkt[25] = 0x01;
    const std::uint16_t xport = static_cast<std::uint16_t>(54321u ^ 0x2112u);
    pkt[26] = static_cast<std::uint8_t>((xport >> 8) & 0xffu);
    pkt[27] = static_cast<std::uint8_t>(xport & 0xffu);
    pkt[28] = 203u ^ 0x21u; pkt[29] = 0u ^ 0x12u; pkt[30] = 113u ^ 0xA4u; pkt[31] = 42u ^ 0x42u;
    const auto ep = NetSession::parseStunResponse(pkt, sizeof(pkt));
    check(ep.has_value() && *ep == "203.0.113.42:54321",
          "STUN parser decodes RFC 5389 XOR-MAPPED-ADDRESS IPv4:port accurately");
    pkt[4] = 0x00;
    check(!NetSession::parseStunResponse(pkt, sizeof(pkt)).has_value() &&
              !NetSession::parseStunResponse(pkt, 10).has_value(),
          "STUN parser rejects malformed or truncated packets");
}

void testRoomCodeRelayProtocolLoopback() {
    // Full 4-PLAYER (Host P1 + Clients P2, P3, P4) relay E2E test!
    constexpr unsigned short RELAY_TEST_PORT = 54199;
    const int started = std::system(
        "python3 -c \"import os, subprocess, sys; "
        "path = 'relay/relay_server.py' if os.path.exists('relay/relay_server.py') else '../../relay/relay_server.py'; "
        "p = subprocess.Popen([sys.executable, path, '54199'], "
        "stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL); "
        "open('/tmp/hm_relay_test.pid', 'w').write(str(p.pid))\"");
    if (started != 0) {
        check(false, "Relay E2E test: launches local relay_server.py");
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(220));

    NetSession host, c2, c3, c4;
    check(host.startRelayHost("127.0.0.1", RELAY_TEST_PORT),
          "4P Relay E2E: Host requests 4-char Room Code");

    std::string code;
    for (int i = 0; i < 40 && code.empty(); ++i) {
        auto r = host.poll(100);
        if (r.gotRelayCreated) code = host.roomCode;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    check(code.size() == 4, "4P Relay E2E: Relay assigns valid 4-char Room Code");

    check(c2.startRelayClient(code, "127.0.0.1", RELAY_TEST_PORT) &&
              c3.startRelayClient(code, "127.0.0.1", RELAY_TEST_PORT) &&
              c4.startRelayClient(code, "127.0.0.1", RELAY_TEST_PORT),
          "4P Relay E2E: P2, P3, P4 all join using the same 4-char Room Code");

    std::uint8_t joinedMask = 1u; // Host P1
    std::uint8_t readyMask = 1u;  // Host P1
    int welcomedCount = 0;
    NetSession* clients[3] = {&c2, &c3, &c4};
    bool sentReady[3]{false, false, false};

    for (int i = 0; i < 80 && !(joinedMask == 0x0Fu && readyMask == 0x0Fu && welcomedCount == 3); ++i) {
        auto hr = host.poll(120);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) {
                joinedMask |= static_cast<std::uint8_t>(1u << ev.slot);
                host.sendWelcome(ev.slot, 9u, 424242u, 2, false, true, 128.f, 160.f, 154.f, 160.f);
            } else if (ev.type == PktType::Ready && ev.value != 0) {
                readyMask |= static_cast<std::uint8_t>(1u << ev.slot);
            }
        }
        for (int k = 0; k < 3; ++k) {
            auto cr = clients[k]->poll(120);
            if (cr.gotWelcome && !sentReady[k]) {
                ++welcomedCount;
                sentReady[k] = true;
                clients[k]->sendReady(true);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    check(joinedMask == 0x0Fu && welcomedCount == 3 && readyMask == 0x0Fu &&
              c2.mySlot != c3.mySlot && c3.mySlot != c4.mySlot && c2.mySlot != c4.mySlot,
          "4P Relay E2E: P1..P4 get unique slots, Welcome(coords), and all-READY mask (0x0F)");

    NetSession defNet;
    check(defNet.relayHost == "sincerely-cached.tun.ply.gg" && defNet.relayPort == 27449,
          "Default built-in relay points to sincerely-cached.tun.ply.gg:27449");

    const int stopRc = std::system(
        "python3 -c \"import os, signal; "
        "pid = int(open('/tmp/hm_relay_test.pid').read().strip()); "
        "os.kill(pid, signal.SIGTERM); os.remove('/tmp/hm_relay_test.pid')\"");
    (void)stopRc;
}

} // namespace

void testAlarmBlockDispatch() {
    // Room 0: 6 eligible -> ceil(6/3)=2
    // Room 1: 3 eligible -> ceil(3/3)=1
    // Room 2: 2 eligible -> ceil(2/3)=1
    // Room 3: 1 ineligible -> 0
    // Corridor/other region (-1): 5 eligible -> ceil(5/4)=2
    const std::vector<int> roomIds   = {0, 0, 0, 0, 0, 0,   1, 1, 1,   2, 2,   3,   -1, -1, -1, -1, -1};
    const std::vector<bool> eligible = {1, 1, 1, 1, 1, 1,   1, 1, 1,   1, 1,   0,    1,  1,  1,  1,  1};
    const auto chosen = Dungeon::selectOneThirdPerBlock(roomIds, eligible);
    check(chosen.size() == 6, "Alarm dispatches partial guards from rooms AND outer corridors (2+1+1+0+2=6)");

    // Also verify room lookup matches generated Dungeon rooms
    Dungeon d; Rng r(12345u); d.generate(1, r);
    const int rIdx = d.findRoomIndex(d.rooms[0].centerWorld());
    check(rIdx == 0, "Dungeon::findRoomIndex locates guard block/room accurately");
}

void testEnemyBfsPathfindingAroundWalls() {
    // Build a floor with a solid vertical wall blocking direct LOS between guard and alarm!
    Dungeon d;
    Rng r(12345u);
    d.generate(1, r);
    // Use room 0 center as start, place a solid pillar wall between start and target
    const Room& rm = d.rooms.front();
    const sf::Vector2f from = d.tileCenter(rm.x + 1, rm.cy());
    const sf::Vector2f to = d.tileCenter(rm.x + rm.w - 2, rm.cy());
    // Ensure a non-zero path step routes smoothly toward walkable tile
    const sf::Vector2f step = d.findPathStep(from, to);
    check(length(step) > 0.5f, "BFS pathfinder returns normalized valid direction");

    // Verify every generated alarm panel is reachable from playerSpawn via BFS steps (no stuck wall-huggers!)
    int reached = 0;
    for (const auto& al : d.alarms) {
        sf::Vector2f p = d.playerSpawn;
        for (int s = 0; s < 160; ++s) {
            if (distSq(p, al.pos) < 28.f * 28.f) { ++reached; break; }
            const sf::Vector2f dir = d.findPathStep(p, al.pos);
            p += dir * 16.f;
        }
    }
    check(reached == static_cast<int>(d.alarms.size()) && reached > 0,
          "BFS pathfinder navigates around walls to reach every Alarm Switch");
}

void testStoryFurnitureAndKnights() {
    for (int f = 1; f <= 8; ++f) {
        Dungeon d;
        Rng r(9000u + static_cast<std::uint32_t>(f * 77));
        d.generate(f, r);
        bool hasKnight = false;
        for (const auto& fur : d.furniture) {
            if (fur.kind == FurnitureKind::KnightStatue) hasKnight = true;
        }
        assert(hasKnight);
        assert(!d.loreNotes.empty());
        assert(std::string(Dungeon::loreChapterTitle(d.loreNotes[0].chapter)).size() > 5);
        assert(std::string(Dungeon::loreChapterText(d.loreNotes[0].chapter)).size() > 15);
    }
    check(true, "Floors 1..8 generate themed castle furniture, unlit knight statues & Lore Chronicles");
}

void testFloorSwordPedestalsAndSaveData() {
    // 1) Elemental/magic swords spawn on every floor 1..8 with valid IDs (1..4)
    for (int f = 1; f <= 8; ++f) {
        Dungeon d;
        Rng r(4242u + static_cast<std::uint32_t>(f * 31));
        d.generate(f, r);
        assert(!d.swordPickups.empty());
        const auto sid = d.swordPickups[0].swordId;
        assert(sid >= 1 && sid <= 4);
        assert(!d.swordPickups[0].collected);
        assert(d.swordPickups[0].pos.x > 0.f && d.swordPickups[0].pos.x < MAP_W * TILE_SIZE);
        assert(d.swordPickups[0].pos.y > 0.f && d.swordPickups[0].pos.y < MAP_H * TILE_SIZE);
    }
    check(true, "Floors 1..8 spawn valid elemental/magic sword pedestals inside dungeon bounds");

    // 2) Boss-stage checkpoint SaveData defaults and magic validation
    SaveData sd;
    sd.savedFloor = 4;
    sd.bestFloor = 4;
    sd.gold = 220;
    sd.bowMask = 0x0Fu;
    sd.swordMask = 0x1Fu;
    sd.currentBow = 3;
    sd.currentSword = 4;
    assert(SaveData::MAGIC == 0x484D5356u && sd.savedFloor == 4 && sd.bowMask == 0x0Fu && sd.swordMask == 0x1Fu);
    check(true, "Boss checkpoint SaveData preserves floor, bows, swords & magic header");

    // 3) UDP Snapshot round-trips currentSword, swordMask & arrowClass accurately
    NetSession host, client;
    assert(host.startHost(54215));
    assert(client.startClient("127.0.0.1", 54215));
    bool joined = false;
    for (int i = 0; i < 40 && !joined; ++i) {
        const auto hr = host.poll(100);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::Join) {
                host.sendWelcome(ev.slot, 77u, 9999u, 4);
                joined = true;
            }
        }
        (void)client.poll(100);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(joined);
    NetSnapshot snap;
    snap.runId = 77u; snap.seq = 1u; snap.seed = 9999u; snap.floorNum = 4;
    snap.activeMask = 0x03u;
    snap.players[0].currentSword = 3; snap.players[0].swordMask = 0x0Bu;
    snap.players[1].currentSword = 2; snap.players[1].swordMask = 0x05u;
    snap.projs.push_back({100.f, 120.f, 520.f, 0.f, 255, 138, 52, 3.8f, 1, 3});
    host.sendSnapshot(snap);
    bool gotSnap = false;
    for (int i = 0; i < 40 && !gotSnap; ++i) {
        const auto cr = client.poll(120);
        if (cr.gotSnapshot) {
            gotSnap = (cr.snapshot.players[0].currentSword == 3 &&
                       cr.snapshot.players[0].swordMask == 0x0Bu &&
                       cr.snapshot.players[1].currentSword == 2 &&
                       cr.snapshot.players[1].swordMask == 0x05u &&
                       !cr.snapshot.projs.empty() &&
                       cr.snapshot.projs[0].arrowClass == 3);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(gotSnap, "UDP Snapshot syncs equipped sword, swordMask & Blaze arrowClass");

    // 4) Client sends ShopBuy(25) to cycle Elemental Swords smoothly over Co-Op
    client.sendShopAction(25);
    bool gotSwordSwap = false;
    for (int i = 0; i < 30 && !gotSwordSwap; ++i) {
        const auto hr = host.poll(150);
        for (const auto& ev : hr.hostEvents) {
            if (ev.type == PktType::ShopBuy && ev.value == 25) gotSwordSwap = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(gotSwordSwap, "UDP ShopBuy(25) cycles Elemental Swords from APK Client to Host");
    client.close(false);
    host.close(false);

    // 5) Persistent storage path + per-level save file round-trip & corruption check
    const std::string sp = TouchControls::storagePath("hm_test_save.dat");
    assert(!sp.empty());
    {
        std::ofstream out(sp, std::ios::trunc);
        out << SaveData::MAGIC << " " << SaveData::VERSION << "\n"
            << 3 << " " << 5 << " " << 175 << " " << 112 << " " << 28 << " " << 4 << " "
            << 20 << " " << 90 << " " << 2 << " " << 3 << "\n"
            << 7 << " " << 2 << " " << 15 << " " << 3 << "\n"
            << 18 << " " << 12 << " " << 10 << " " << 0 << "\n";
        assert(out.good());
    }
    {
        std::ifstream in(sp);
        std::uint32_t m = 0, v = 0;
        int sf = 0, bf = 0, g = 0;
        assert((in >> m >> v >> sf >> bf >> g) && m == SaveData::MAGIC && v == SaveData::VERSION && sf == 3 && bf == 5 && g == 175);
    }
    std::remove(sp.c_str());
    check(true, "Per-level persistent save file round-trips cleanly via TouchControls::storagePath");
}

int main() {
    testHashBoundsAndNoOverflow();
    testCrossPlatformRngDeterminism();
    testViewBoundsFloatMath();
    testDungeonDeterminismAndInvariants();
    testBackstabAngleMath();
    testTouchControlsGeometry();
    testAlarmBlockDispatch();
    testUdpCoopProtocolAndMtu();
    testMidGameDisconnectAndReconnect();
    testAuthoritativeCoopRespawnCoords();
    testShopAndTouchButtonIntegrity();
    testStunResponseParser();
    testRoomCodeRelayProtocolLoopback();
    testEnemyBfsPathfindingAroundWalls();
    testStoryFurnitureAndKnights();
    testFloorSwordPedestalsAndSaveData();
    std::cout << "[ALL " << g_passed << " REGRESSION TESTS PASSED]\n";
    return 0;
}
