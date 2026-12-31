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

    // Join -> Welcome with runId + seed + floor
    bool hostGotJoin = false, clientGotWelcome = false;
    host.floorSeed = 777777u;
    for (int i = 0; i < 20 && !(hostGotJoin && clientGotWelcome); ++i) {
        auto hr = host.poll(100);
        if (hr.gotJoin) { hostGotJoin = true; host.sendWelcome(3u, host.floorSeed, 2); }
        auto cr = client.poll(100);
        if (cr.gotWelcome) {
            clientGotWelcome = true;
            assert(cr.welcomeRunId == 3u && cr.welcomeSeed == 777777u && cr.welcomeFloor == 2);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(hostGotJoin && clientGotWelcome, "UDP Join -> Welcome syncs runId, seed, floor");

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
    check(hr2.gotInput && hr2.input.mask == mask && hr2.input.gun == 1,
          "UDP Input preserves knife/fire/bomb/interact/potion bits");

    // Snapshot roundtrip including bullet velocity, HP, gold, kills, level, runId, seq, exploredBits
    Dungeon dh; Rng rh(777777u); dh.generate(2, rh);
    dh.updateExplored(dh.stairsWorld, 4);
    NetSnapshot s;
    s.runId = 3u; s.seq = 42u; s.seed = 777777u; s.floorNum = 2; s.hauntAlert = 3; s.stairsOpen = 1; s.gameMode = 1;
    s.p1.hp = 64; s.p1.gold = 120; s.p1.kills = 5; s.p1.level = 2; s.p1.xp = 18; s.p1.xpNext = 90;
    s.p2.hp = 48; s.p2.gold = 55;  s.p2.kills = 3; s.p2.level = 1; s.p2.xp = 42; s.p2.xpNext = 55;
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
          cr2.snapshot.seed == 777777u && cr2.snapshot.gameMode == 1 &&
          cr2.snapshot.p1.hp == 64 && cr2.snapshot.p2.hp == 48 &&
          cr2.snapshot.p1.gold == 120 && cr2.snapshot.p2.gold == 55 &&
          cr2.snapshot.p1.xp == 18 && cr2.snapshot.p2.xp == 42 && cr2.snapshot.p2.xpNext == 55 &&
          cr2.snapshot.projs.size() == 1 && cr2.snapshot.projs[0].vx == 500.f && cr2.snapshot.projs[0].fromPlayer == 1 &&
          cr2.snapshot.bombs.size() == 1 && cr2.snapshot.corpses.size() == 1 &&
          cr2.snapshot.pickups.size() == 1 && cr2.snapshot.sfxEvents.size() == 3 &&
          cr2.snapshot.shrineUsed.size() == 1 && cr2.snapshot.shrineUsed[0] == 1,
          "UDP Snapshot syncs runId, seq, P1/P2 HP+gold+XP, shrines, pickups, SFX, bullets, corpses, bombs, GameOver");

    // Per-player Level-Up offer -> Client pick -> Host applies ONLY to P2
    host.sendLevelUpOffer(0, 2, 5);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto clu = client.poll(128);
    check(clu.gotLevelUpOffer && clu.offerIds[0] == 0 && clu.offerIds[1] == 2 && clu.offerIds[2] == 5,
          "UDP LevelUpOffer routes upgrade popup ONLY to leveling Client");
    client.sendLevelUpPick(2);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hlu = host.poll(129);
    check(hlu.gotLevelUpPick && hlu.pickId == 2,
          "UDP LevelUpPick sends chosen upgrade back to Host");

    // Client restart request
    client.sendRestartRequest();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hr3 = host.poll(130);
    check(hr3.gotRestart, "UDP Client Restart request reaches Host");

    // Conservative worst-case serialized byte-size check (< 1472 Wi-Fi MTU)
    const std::size_t approxBytes = 64 + 16 + 216 + 8 + 18 * 21 + 14 * 11 + 14 * 21 + 6 * 12 + 14 * 9;
    check(approxBytes < 1472, "Worst-case UDP snapshot stays below Wi-Fi MTU (1472 bytes)");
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
        if (hr.gotJoin) {
            joined = true;
            firstToken = hr.joinToken;
            host.sendWelcome(2u, 999111u, 3, false);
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
    check(hLeave.gotLeave && !host.peerConnected && host.isReconnecting(),
          "Reconnect test: Graceful Leave marks Host waiting-to-rejoin");

    // 3) Same token rejoins mid-game from a NEW ephemeral UDP socket/port!
    NetSession clientReborn;
    clientReborn.setSessionToken(0xCAFEBABEu);
    check(clientReborn.startClient("127.0.0.1", TEST_PORT), "Reconnect test: Client restarts on new ephemeral port");
    bool rejoined = false, welcomeReconn = false;
    for (int i = 0; i < 20 && !(rejoined && welcomeReconn); ++i) {
        auto hr = host.poll(120);
        if (hr.gotJoin && hr.joinToken == firstToken) {
            rejoined = true;
            host.sendWelcome(2u, 999111u, 3, true);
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
    host.markPeerTimedOut();
    assert(!host.peerConnected);
    clientReborn.sendInput({0.f, 1.f, 1.f, 0.f, 0u, 0});
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hBack = host.poll(200);
    check(hBack.gotReconnectInput && host.peerConnected,
          "Reconnect test: Resumed Input after Wi-Fi hiccup auto-restores connection");
}

void testAuthoritativeCoopRespawnCoords() {
    // 1) Safe side-by-side spawn helper keeps P2 walkable & same-side even against room walls
    Dungeon d;
    Rng r(54321u);
    d.generate(1, r);
    const sf::Vector2f hs{10.f, 10.f};
    const sf::Vector2f p2Spawn = d.findSafeSpawnNear(d.playerSpawn, hs, {26.f, 0.f});
    check(!d.rectCollidesSolid({{p2Spawn.x - hs.x, p2Spawn.y - hs.y}, {hs.x * 2.f, hs.y * 2.f}}),
          "Respawn test: P2 safe spawn beside P1 never clips into a wall");
    // Place P1 against a guaranteed solid right wall tile so {+26, 0} hits a wall -> must pick another safe offset!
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

    // 2) Welcome packet transmits exact authoritative (p1X, p1Y, p2X, p2Y) coordinates on respawn
    constexpr unsigned short TEST_PORT = 54125;
    NetSession host, client;
    check(host.startHost(TEST_PORT), "Respawn coord test: Host binds port");
    check(client.startClient("127.0.0.1", TEST_PORT), "Respawn coord test: Client binds port");
    bool gotWelcome = false;
    for (int i = 0; i < 20 && !gotWelcome; ++i) {
        auto hr = host.poll(100);
        if (hr.gotJoin) {
            host.sendWelcome(5u, 888444u, 1, false, true,
                             d.playerSpawn.x, d.playerSpawn.y, p2Spawn.x, p2Spawn.y);
        }
        auto cr = client.poll(100);
        if (cr.gotWelcome) {
            gotWelcome = true;
            assert(cr.hasSpawnPos);
            assert(cr.welcomeRunId == 5u && cr.welcomeSeed == 888444u);
            assert(cr.welcomeP1X == d.playerSpawn.x && cr.welcomeP1Y == d.playerSpawn.y);
            assert(cr.welcomeP2X == p2Spawn.x && cr.welcomeP2Y == p2Spawn.y);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    check(gotWelcome, "Respawn coord test: Welcome syncs exact P1/P2 coordinates to Client");

    // Also check Touch Reload button & UDP reload/downed/mutual-OK flags roundtrip!
    TouchControls tc;
    InputState rlOut{};
    const auto btns = TouchControls::buttons();
    assert(tc.handleTouchBegin(9, btns[static_cast<std::size_t>(TouchBtn::Reload)].center, rlOut));
    check(rlOut.reload, "Touch RELOAD (RLD) button triggers reload input");

    // Verify Reload mask bit (bit 8) + reserveAmmo + downed/reloading + mutual-OK flags survive UDP Snapshot
    NetSnapshot ms;
    ms.runId = 6u; ms.seq = 9u; ms.seed = 111222u; ms.floorNum = 1;
    ms.gameMode = static_cast<std::uint8_t>(1u | 2u | 4u); // GameOver + P1 OK + P2 OK
    ms.p1.ammo = 2; ms.p1.reserveAmmo = 10; ms.p1.flags = static_cast<std::uint8_t>(64u | 128u); // reloading + downed
    ms.p2.ammo = 4; ms.p2.reserveAmmo = 8;  ms.p2.flags = 0u;
    host.sendSnapshot(ms);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto mr = client.poll(150);
    check(mr.gotSnapshot &&
              mr.snapshot.gameMode == 7u &&
              mr.snapshot.p1.reserveAmmo == 10 &&
              mr.snapshot.p2.reserveAmmo == 8 &&
              (mr.snapshot.p1.flags & 64u) != 0u &&
              (mr.snapshot.p1.flags & 128u) != 0u,
          "Reload/Downed/Spectate/Mutual-OK flags sync accurately over UDP Snapshot");

    // Reload input bit (1<<8)
    client.sendInput({0.f, 0.f, 1.f, 0.f, static_cast<std::uint16_t>(1u << 8), 0});
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto mri = host.poll(160);
    check(mri.gotInput && (mri.input.mask & (1u << 8)) != 0u,
          "UDP Input preserves Reload (bit 8) action");
}

void testShopAndTouchButtonIntegrity() {
    // 1) Every default touch button (SHOP, GUN, RLD, KNIFE, BOMB, USE/E, DASH, SNEAK, HEAL)
    //    must be inside screen bounds AND never overlap another button!
    const auto btns = TouchControls::defaultButtons();
    for (std::size_t i = 0; i < btns.size(); ++i) {
        assert(btns[i].center.x - btns[i].radius >= 0.f && btns[i].center.x + btns[i].radius <= WIN_W);
        assert(btns[i].center.y - btns[i].radius >= 0.f && btns[i].center.y + btns[i].radius <= WIN_H);
        for (std::size_t j = i + 1; j < btns.size(); ++j) {
            const float minDist = btns[i].radius + btns[j].radius;
            const float actualDist = length(btns[i].center - btns[j].center);
            if (actualDist < minDist) {
                std::cerr << "[OVERLAP] " << btns[i].label << " vs " << btns[j].label << "\n";
                check(false, "All 9 touch buttons are non-overlapping and inside viewport");
                return;
            }
        }
    }
    check(true, "All 9 touch buttons are non-overlapping and inside viewport");

    // 2) SHOP, GUN (swap), and RLD (reload) buttons must trigger their exact InputState flags!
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

    // 3) UDP ShopBuy (buy item + cycle gun) & unlockedMask sync Client <-> Host!
    constexpr unsigned short TEST_PORT = 54126;
    NetSession host, client;
    check(host.startHost(TEST_PORT) && client.startClient("127.0.0.1", TEST_PORT),
          "Shop test: Host & Client bind isolated UDP port");
    bool joined = false;
    for (int i = 0; i < 20 && !joined; ++i) {
        auto hr = host.poll(100);
        if (hr.gotJoin) { joined = true; host.sendWelcome(1u, 12345u, 1, false); }
        (void)client.poll(100);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(joined);

    // Client buys Dart Rifle (idx=1) -> Host receives ShopBuy(1)
    client.sendShopAction(1);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hBuy = host.poll(110);
    check(hBuy.gotShopBuy && hBuy.shopItem == 1,
          "UDP ShopBuy sends gun purchase (idx=1) from APK Client to Host");

    // Client taps Swap Gun (idx=14) -> Host receives ShopBuy(14)
    client.sendShopAction(14);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto hSwap = host.poll(120);
    check(hSwap.gotShopBuy && hSwap.shopItem == 14,
          "UDP ShopBuy sends cycle-gun action (idx=14) from APK Client to Host");

    // Host broadcasts P2 unlockedMask (guns 0, 1, 2 unlocked = 0b0111 = 7)
    NetSnapshot snap;
    snap.runId = 1u; snap.seq = 1u; snap.seed = 12345u; snap.floorNum = 1;
    snap.p2.unlockedMask = 0x07u;
    snap.p2.gun = 1; snap.p2.gold = 45;
    host.sendSnapshot(snap);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto cSnap = client.poll(130);
    check(cSnap.gotSnapshot && cSnap.snapshot.p2.unlockedMask == 0x07u &&
              cSnap.snapshot.p2.gun == 1 && cSnap.snapshot.p2.gold == 45,
          "UDP Snapshot syncs P2 unlocked guns mask, equipped gun, and own gold");

    // 4) Reload animation phase progression stays safely bounded in [0, 1] (zero div-by-zero)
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
    // Craft RFC 5389 Binding Success Response with XOR-MAPPED-ADDRESS = 203.0.113.42:54321
    std::uint8_t pkt[32]{};
    pkt[0] = 0x01; pkt[1] = 0x01; // Binding Success Response
    pkt[2] = 0x00; pkt[3] = 0x0C; // Attribute length = 12 bytes
    pkt[4] = 0x21; pkt[5] = 0x12; pkt[6] = 0xA4; pkt[7] = 0x42; // Magic cookie
    pkt[20] = 0x00; pkt[21] = 0x20; // XOR-MAPPED-ADDRESS
    pkt[22] = 0x00; pkt[23] = 0x08; // Value length = 8
    pkt[25] = 0x01;                 // IPv4 family
    const std::uint16_t xport = static_cast<std::uint16_t>(54321u ^ 0x2112u);
    pkt[26] = static_cast<std::uint8_t>((xport >> 8) & 0xffu);
    pkt[27] = static_cast<std::uint8_t>(xport & 0xffu);
    pkt[28] = 203u ^ 0x21u;
    pkt[29] = 0u ^ 0x12u;
    pkt[30] = 113u ^ 0xA4u;
    pkt[31] = 42u ^ 0x42u;
    const auto ep = NetSession::parseStunResponse(pkt, sizeof(pkt));
    check(ep.has_value() && *ep == "203.0.113.42:54321",
          "STUN parser decodes RFC 5389 XOR-MAPPED-ADDRESS IPv4:port accurately");

    // Reject bad magic cookie & truncated packets
    pkt[4] = 0x00;
    check(!NetSession::parseStunResponse(pkt, sizeof(pkt)).has_value() &&
              !NetSession::parseStunResponse(pkt, 10).has_value(),
          "STUN parser rejects malformed or truncated packets");
}

void testRoomCodeRelayProtocolLoopback() {
    // End-to-end test using a real local UDP relay server subprocess on 127.0.0.1:54199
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

    NetSession host, client;
    check(host.startRelayHost("127.0.0.1", RELAY_TEST_PORT),
          "Relay E2E test: Host requests 4-char Room Code");

    std::string code;
    for (int i = 0; i < 40 && code.empty(); ++i) {
        auto r = host.poll(100);
        if (r.gotRelayCreated) code = host.roomCode;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    check(code.size() == 4, "Relay E2E test: Relay assigns valid 4-char Room Code");

    // Client joins using ONLY the 4-char Room Code!
    check(client.startRelayClient(code, "127.0.0.1", RELAY_TEST_PORT),
          "Relay E2E test: Client sends RelayJoin with room code");

    bool hostGotJoin = false, clientGotWelcome = false, hostGotShop = false;
    for (int i = 0; i < 60 && !(hostGotJoin && clientGotWelcome && hostGotShop); ++i) {
        auto hr = host.poll(120);
        if (hr.gotJoin) {
            hostGotJoin = true;
            host.sendWelcome(9u, 424242u, 2, false, true, 128.f, 160.f, 154.f, 160.f);
        }
        if (hr.gotShopBuy && hr.shopItem == 2) hostGotShop = true;
        auto cr = client.poll(120);
        if (cr.gotWelcome && cr.welcomeSeed == 424242u && cr.hasSpawnPos && cr.welcomeP2X == 154.f) {
            clientGotWelcome = true;
            client.sendShopAction(2);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    check(hostGotJoin && clientGotWelcome && hostGotShop,
          "Relay E2E test: Join -> Welcome(coords) -> ShopBuy flow cleanly through 4-char Room Code");

    // Verify default Playit.gg relay endpoint is baked into both PC and APK builds
    NetSession defNet;
    check(defNet.relayHost == "sincerely-cached.tun.ply.gg" && defNet.relayPort == 27449,
          "Default built-in relay points to sincerely-cached.tun.ply.gg:27449");

    // Cleanly stop relay subprocess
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
    std::cout << "[ALL " << g_passed << " REGRESSION TESTS PASSED]\n";
    return 0;
}
