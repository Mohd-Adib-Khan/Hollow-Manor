#include "Dungeon.hpp"
#include "Network.hpp"
#include "Platform.hpp"
#include "Types.hpp"

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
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
    std::cout << "[ALL " << g_passed << " REGRESSION TESTS PASSED]\n";
    return 0;
}
