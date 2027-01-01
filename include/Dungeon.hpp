#pragma once

#include "Types.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ec {

struct Room {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    int cx() const { return x + w / 2; }
    int cy() const { return y + h / 2; }

    sf::Vector2f centerWorld() const {
        return {(static_cast<float>(cx()) + 0.5f) * TILE_SIZE,
                (static_cast<float>(cy()) + 0.5f) * TILE_SIZE};
    }

    bool overlaps(const Room& o, int pad = 2) const {
        return x - pad < o.x + o.w && x + w + pad > o.x &&
               y - pad < o.y + o.h && y + h + pad > o.y;
    }
};

struct Torch {
    sf::Vector2f pos;
    float phase = 0.f;
    sf::Color color{255, 168, 72};
    bool lit = true;
};

struct CrackDecal {
    int tx = 0;
    int ty = 0;
    std::uint8_t variant = 0;
};

struct Crate {
    sf::Vector2f pos;
    bool broken = false;
    sf::FloatRect bounds() const { return {{pos.x - 11.f, pos.y - 10.f}, {22.f, 20.f}}; }
};

struct Chest {
    sf::Vector2f pos;
    bool opened = false;
    bool hasKey = false;
    sf::FloatRect bounds() const { return {{pos.x - 13.f, pos.y - 11.f}, {26.f, 22.f}}; }
};

struct Shrine {
    sf::Vector2f pos;
    bool used = false;
};

struct HidingCloset {
    sf::Vector2f pos;
    int storedBodies = 0;
};

struct AlarmPanel {
    sf::Vector2f pos;
    bool active = false;
};

struct FloorProp {
    sf::Vector2f pos;
    std::uint8_t kind = 0; // 0 = skull, 1 = bones
};

enum class FurnitureKind : std::uint8_t {
    KnightStatue,
    Bookshelf,
    Table,
    Banner,
    Sarcophagus,
    GrandClock
};

struct Furniture {
    FurnitureKind kind = FurnitureKind::KnightStatue;
    sf::Vector2f pos{};
    float phase = 0.f;
    bool awakened = false;
    bool canAwaken = false;
    float awakenGlow = 0.f;
};

struct LoreNote {
    sf::Vector2f pos{};
    int chapter = 0; // 0..3
    bool read = false;
};

struct SwordPickup {
    sf::Vector2f pos{};
    std::uint8_t swordId = 1; // 1..4 (elemental/magic swords found on floor)
    bool collected = false;
};

struct FloorDecal {
    sf::Vector2f pos;
    float radius = 8.f;
    float angle = 0.f;
    sf::Color color{40, 32, 36, 140};
    std::uint8_t shape = 0; // 0 = splatter, 1 = scorch, 2 = plank
};

struct DeadBody {
    EnemyKind kind = EnemyKind::Skeleton;
    sf::Vector2f pos{};
    float angle = 0.f;
    bool facingLeft = false;
    bool hidden = false;
    bool discovered = false;
    float age = 0.f;
};

struct EnemySpawn {
    EnemyKind kind;
    sf::Vector2f pos;
    bool dropsKey = false;
};

class Dungeon {
public:
    BiomePalette biome;
    int floor = 1;
    bool isBossFloor = false;
    sf::Vector2f playerSpawn{};
    sf::Vector2i stairsTile{1, 1};
    sf::Vector2f stairsWorld{};
    bool stairsUnlocked = false;

    std::vector<Room> rooms;
    std::vector<Torch> torches;
    std::vector<CrackDecal> cracks;
    std::vector<Crate> crates;
    std::vector<Chest> chests;
    std::vector<Shrine> shrines;
    std::vector<HidingCloset> closets;
    std::vector<AlarmPanel> alarms;
    std::vector<FloorProp> props;
    std::vector<Furniture> furniture;
    std::vector<LoreNote> loreNotes;
    std::vector<SwordPickup> swordPickups;
    std::vector<FloorDecal> decals;
    std::vector<DeadBody> corpses;
    std::vector<EnemySpawn> enemySpawns;
    std::vector<std::uint8_t> tileVariant_;

    void generate(int floorNum, Rng& rng) {
        floor = floorNum;
        isBossFloor = (floorNum % 3 == 0);
        biome = getBiome(floorNum);
        stairsUnlocked = false;

        tiles_.assign(MAP_W * MAP_H, TileType::Void);
        tileVariant_.assign(MAP_W * MAP_H, 0);
        explored_.assign(MAP_W * MAP_H, 0);
        rooms.clear();
        torches.clear();
        cracks.clear();
        crates.clear();
        chests.clear();
        shrines.clear();
        closets.clear();
        alarms.clear();
        props.clear();
        furniture.clear();
        loreNotes.clear();
        swordPickups.clear();
        decals.clear();
        corpses.clear();
        enemySpawns.clear();

        if (isBossFloor) {
            buildBossFloor(rng);
        } else {
            buildNormalFloor(rng);
        }

        // Place 2-3 Alarm Switch Panels in central rooms (or 2 in boss arena)
        if (!isBossFloor && rooms.size() >= 3) {
            alarms.push_back({tileCenter(rooms[1].cx(), rooms[1].y + 1), false});
            const std::size_t mid = rooms.size() / 2;
            if (mid != 1) alarms.push_back({tileCenter(rooms[mid].cx(), rooms[mid].y + 1), false});
            if (rooms.size() >= 7) {
                alarms.push_back({tileCenter(rooms[rooms.size() - 2].cx(), rooms[rooms.size() - 2].y + 1), false});
            }
        } else if (isBossFloor && rooms.size() >= 2) {
            alarms.push_back({tileCenter(rooms[1].x + 3, rooms[1].y + 1), false});
            alarms.push_back({tileCenter(rooms[1].x + rooms[1].w - 4, rooms[1].y + 1), false});
        }

        buildWallsAndDecor(rng);
        buildFurnitureAndStory(rng);
        setTile(stairsTile.x, stairsTile.y, TileType::StairsLocked);
        stairsWorld = tileCenter(stairsTile.x, stairsTile.y);
        playerSpawn = rooms.front().centerWorld();
        updateExplored(playerSpawn, 6);
    }

    std::uint8_t getTileVariant(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return 0;
        return tileVariant_[static_cast<std::size_t>(y * MAP_W + x)];
    }

    void addDecal(const sf::Vector2f& pos, float radius, sf::Color c, std::uint8_t shape, float angle = 0.f) {
        if (decals.size() > 180) decals.erase(decals.begin());
        decals.push_back({pos, radius, angle, c, shape});
    }

    TileType getTile(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return TileType::Void;
        return tiles_[static_cast<std::size_t>(y * MAP_W + x)];
    }

    void setTile(int x, int y, TileType t) {
        if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return;
        tiles_[static_cast<std::size_t>(y * MAP_W + x)] = t;
    }

    bool isExplored(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return false;
        return explored_[static_cast<std::size_t>(y * MAP_W + x)] != 0;
    }

    // Compact bitset export/merge so Host & Client share identical minimap fog-of-war!
    std::vector<std::uint8_t> exportExploredBits() const {
        std::vector<std::uint8_t> bits((MAP_W * MAP_H + 7) / 8, 0);
        for (std::size_t i = 0; i < explored_.size(); ++i) {
            if (explored_[i]) bits[i >> 3] |= static_cast<std::uint8_t>(1u << (i & 7));
        }
        return bits;
    }

    void mergeExploredBits(const std::vector<std::uint8_t>& bits) {
        const std::size_t n = std::min(explored_.size(), bits.size() * 8);
        for (std::size_t i = 0; i < n; ++i) {
            if (bits[i >> 3] & static_cast<std::uint8_t>(1u << (i & 7))) {
                explored_[i] = 1;
            }
        }
    }

    void unlockStairs() {
        stairsUnlocked = true;
        setTile(stairsTile.x, stairsTile.y, TileType::StairsOpen);
    }

    int findRoomIndex(const sf::Vector2f& worldPos) const {
        const int tx = static_cast<int>(worldPos.x) / TILE_SIZE;
        const int ty = static_cast<int>(worldPos.y) / TILE_SIZE;
        for (std::size_t i = 0; i < rooms.size(); ++i) {
            const Room& r = rooms[i];
            if (tx >= r.x && tx < r.x + r.w && ty >= r.y && ty < r.y + r.h) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

        // Returns next unit direction around walls/pillars using zero-allocation Grid BFS!
    sf::Vector2f findPathStep(const sf::Vector2f& from, const sf::Vector2f& to) const {
        const int sx = std::clamp(static_cast<int>(from.x) / TILE_SIZE, 0, MAP_W - 1);
        const int sy = std::clamp(static_cast<int>(from.y) / TILE_SIZE, 0, MAP_H - 1);
        const int gx = std::clamp(static_cast<int>(to.x) / TILE_SIZE, 0, MAP_W - 1);
        const int gy = std::clamp(static_cast<int>(to.y) / TILE_SIZE, 0, MAP_H - 1);
        if (sx == gx && sy == gy) return normalize(to - from);

        const int start = sy * MAP_W + sx;
        const int goal = gy * MAP_W + gx;
        std::array<int, MAP_W * MAP_H> parent{};
        parent.fill(-1);
        std::array<int, MAP_W * MAP_H> q{};
        int qHead = 0, qTail = 0;
        parent[static_cast<std::size_t>(start)] = start;
        q[static_cast<std::size_t>(qTail++)] = start;

        static constexpr int DX[4] = {1, -1, 0, 0};
        static constexpr int DY[4] = {0, 0, 1, -1};
        bool found = false;
        while (qHead < qTail) {
            const int cur = q[static_cast<std::size_t>(qHead++)];
            if (cur == goal) { found = true; break; }
            const int cx = cur % MAP_W;
            const int cy = cur / MAP_W;
            for (int d = 0; d < 4; ++d) {
                const int nx = cx + DX[d];
                const int ny = cy + DY[d];
                if (nx < 0 || ny < 0 || nx >= MAP_W || ny >= MAP_H) continue;
                const int ni = ny * MAP_W + nx;
                if (parent[static_cast<std::size_t>(ni)] != -1) continue;
                if (ni != goal && isSolidTile(getTile(nx, ny))) continue;
                parent[static_cast<std::size_t>(ni)] = cur;
                q[static_cast<std::size_t>(qTail++)] = ni;
            }
        }
        if (!found) return normalize(to - from);

        // Backtrack from goal to the immediate next tile after start
        int step = goal;
        while (parent[static_cast<std::size_t>(step)] != start && parent[static_cast<std::size_t>(step)] != step) {
            step = parent[static_cast<std::size_t>(step)];
        }
        const int tx = step % MAP_W;
        const int ty = step / MAP_W;
        return normalize(tileCenter(tx, ty) - from);
    }

    static const char* loreChapterTitle(int ch) {
        static constexpr const char* TITLES[4] = {
            "CHRONICLE I: PARLOR",
            "CHRONICLE II: LIBRARY",
            "CHRONICLE III: CELLAR",
            "CHRONICLE IV: ATTIC"
        };
        return TITLES[static_cast<std::size_t>(std::clamp(ch, 0, 3))];
    }

    static const char* loreChapterText(int ch) {
        static constexpr const char* TEXTS[4] = {
            "The family stopped dining when the clock struck 13.",
            "Do not pull the brass bells — the suits of armor hear.",
            "We sealed the Lord below. His knights still keep watch.",
            "Light betrays the living. Shadows remember our names."
        };
        return TEXTS[static_cast<std::size_t>(std::clamp(ch, 0, 3))];
    }

    // Finds a guaranteed walkable, same-side spot right beside `origin` so P1/P2 never spawn inside or across a wall.
    sf::Vector2f findSafeSpawnNear(const sf::Vector2f& origin, const sf::Vector2f& halfSize,
                                   const sf::Vector2f& preferred = {26.f, 0.f}) const {
        const sf::Vector2f offsets[] = {
            preferred, {-26.f, 0.f}, {0.f, 26.f}, {0.f, -26.f},
            {24.f, 24.f}, {-24.f, 24.f}, {24.f, -24.f}, {-24.f, -24.f},
            {34.f, 0.f}, {-34.f, 0.f}, {0.f, 34.f}, {0.f, -34.f}
        };
        for (const auto& off : offsets) {
            const sf::Vector2f cand = origin + off;
            const sf::FloatRect box{{cand.x - halfSize.x, cand.y - halfSize.y}, {halfSize.x * 2.f, halfSize.y * 2.f}};
            const sf::Vector2f mid = (origin + cand) * 0.5f;
            const int mtx = static_cast<int>(mid.x) / TILE_SIZE;
            const int mty = static_cast<int>(mid.y) / TILE_SIZE;
            if (!rectCollidesSolid(box) && !isSolidTile(getTile(mtx, mty))) {
                return cand;
            }
        }
        return origin;
    }

    // Returns indices of partial responders from EACH room/block (ceil(n/3), min 1)
    // PLUS a subset (ceil(n/4), min 1) of hallway/other-region guards (roomId == -1)
    static std::vector<std::size_t> selectOneThirdPerBlock(const std::vector<int>& roomIds,
                                                           const std::vector<bool>& eligible) {
        int maxRoom = -1;
        for (int r : roomIds) maxRoom = std::max(maxRoom, r);
        std::vector<std::size_t> chosen;

        // 1) Each numbered room/block sends ceil(1/3) of eligible guards
        for (int r = 0; r <= maxRoom; ++r) {
            std::vector<std::size_t> inBlock;
            for (std::size_t i = 0; i < roomIds.size(); ++i) {
                if (roomIds[i] == r && eligible[i]) inBlock.push_back(i);
            }
            if (inBlock.empty()) continue;
            const std::size_t take = std::max<std::size_t>(1, (inBlock.size() + 2) / 3);
            for (std::size_t k = 0; k < take && k < inBlock.size(); ++k) {
                chosen.push_back(inBlock[k]);
            }
        }

        // 2) Hallway / outer-region guards (roomId == -1) send ceil(1/4), never all
        std::vector<std::size_t> outer;
        for (std::size_t i = 0; i < roomIds.size(); ++i) {
            if (roomIds[i] < 0 && eligible[i]) outer.push_back(i);
        }
        if (!outer.empty()) {
            const std::size_t take = std::max<std::size_t>(1, (outer.size() + 3) / 4);
            for (std::size_t k = 0; k < take && k < outer.size(); ++k) {
                chosen.push_back(outer[k]);
            }
        }
        return chosen;
    }

    static sf::Vector2f tileCenter(int tx, int ty) {
        return {(static_cast<float>(tx) + 0.5f) * TILE_SIZE,
                (static_cast<float>(ty) + 0.5f) * TILE_SIZE};
    }

    void updateExplored(const sf::Vector2f& worldPos, int radiusTiles) {
        const int cx = static_cast<int>(worldPos.x) / TILE_SIZE;
        const int cy = static_cast<int>(worldPos.y) / TILE_SIZE;
        const int r2 = radiusTiles * radiusTiles;
        for (int dy = -radiusTiles; dy <= radiusTiles; ++dy) {
            for (int dx = -radiusTiles; dx <= radiusTiles; ++dx) {
                if (dx * dx + dy * dy <= r2) {
                    const int tx = cx + dx;
                    const int ty = cy + dy;
                    if (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H) {
                        explored_[static_cast<std::size_t>(ty * MAP_W + tx)] = 1;
                    }
                }
            }
        }
    }

    bool rectCollidesSolid(const sf::FloatRect& r) const {
        const int minX = static_cast<int>(std::floor(r.position.x / TILE_SIZE));
        const int maxX = static_cast<int>(std::floor((r.position.x + r.size.x - 0.01f) / TILE_SIZE));
        const int minY = static_cast<int>(std::floor(r.position.y / TILE_SIZE));
        const int maxY = static_cast<int>(std::floor((r.position.y + r.size.y - 0.01f) / TILE_SIZE));
        for (int ty = minY; ty <= maxY; ++ty) {
            for (int tx = minX; tx <= maxX; ++tx) {
                if (isSolidTile(getTile(tx, ty))) return true;
            }
        }
        return false;
    }

    // Axis-separated AABB collision move with crate blocking
    bool moveAndCollide(sf::Vector2f& pos, const sf::Vector2f& halfSize, const sf::Vector2f& delta, bool checkCrates = true) const {
        bool hit = false;
        auto blocked = [&](const sf::FloatRect& r) {
            if (rectCollidesSolid(r)) return true;
            if (checkCrates) {
                for (const auto& c : crates) {
                    if (!c.broken && intersects(r, c.bounds())) return true;
                }
            }
            return false;
        };

        pos.x += delta.x;
        sf::FloatRect rx{{pos.x - halfSize.x, pos.y - halfSize.y}, {halfSize.x * 2.f, halfSize.y * 2.f}};
        if (blocked(rx)) {
            pos.x -= delta.x;
            hit = true;
        }

        pos.y += delta.y;
        sf::FloatRect ry{{pos.x - halfSize.x, pos.y - halfSize.y}, {halfSize.x * 2.f, halfSize.y * 2.f}};
        if (blocked(ry)) {
            pos.y -= delta.y;
            hit = true;
        }
        return hit;
    }

    bool hasLineOfSight(const sf::Vector2f& a, const sf::Vector2f& b) const {
        const sf::Vector2f d = b - a;
        const float dist = length(d);
        if (dist < 1.f) return true;
        const int steps = static_cast<int>(dist / 12.f);
        for (int i = 1; i < steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const sf::Vector2f p = a + d * t;
            const int tx = static_cast<int>(p.x) / TILE_SIZE;
            const int ty = static_cast<int>(p.y) / TILE_SIZE;
            if (isSolidTile(getTile(tx, ty))) return false;
        }
        return true;
    }

    // Raycast for enemy vision cones & laser sightline
    sf::Vector2f castRay(const sf::Vector2f& origin, float angle, float maxDist) const {
        const sf::Vector2f dir{std::cos(angle), std::sin(angle)};
        constexpr float step = 6.f;
        for (float d = step; d < maxDist; d += step) {
            const sf::Vector2f p = origin + dir * d;
            const int tx = static_cast<int>(p.x) / TILE_SIZE;
            const int ty = static_cast<int>(p.y) / TILE_SIZE;
            if (isSolidTile(getTile(tx, ty))) return origin + dir * std::max(0.f, d - step * 0.5f);
        }
        return origin + dir * maxDist;
    }

private:
    std::vector<TileType> tiles_;
    std::vector<std::uint8_t> explored_;

    void carveRoom(const Room& r, Rng& rng) {
        for (int y = r.y; y < r.y + r.h; ++y) {
            for (int x = r.x; x < r.x + r.w; ++x) {
                setTile(x, y, rng.chance(0.32f) ? TileType::FloorAlt : TileType::Floor);
            }
        }
    }

    void carveCorridor(int x0, int y0, int x1, int y1, Rng& rng) {
        auto carve2 = [&](int cx, int cy) {
            for (int oy = 0; oy <= 1; ++oy) {
                for (int ox = 0; ox <= 1; ++ox) {
                    const int tx = cx + ox;
                    const int ty = cy + oy;
                    if (tx > 1 && ty > 1 && tx < MAP_W - 2 && ty < MAP_H - 2) {
                        setTile(tx, ty, rng.chance(0.28f) ? TileType::FloorAlt : TileType::Floor);
                    }
                }
            }
        };

        int x = x0;
        int y = y0;
        if (rng.chance(0.5f)) {
            while (x != x1) { carve2(x, y); x += (x1 > x ? 1 : -1); }
            while (y != y1) { carve2(x, y); y += (y1 > y ? 1 : -1); }
        } else {
            while (y != y1) { carve2(x, y); y += (y1 > y ? 1 : -1); }
            while (x != x1) { carve2(x, y); x += (x1 > x ? 1 : -1); }
        }
        carve2(x1, y1);
    }

    void buildNormalFloor(Rng& rng) {
        const int targetRooms = std::min(12, 8 + floor / 2);
        for (int attempt = 0; attempt < 260 && static_cast<int>(rooms.size()) < targetRooms; ++attempt) {
            const int rw = rng.rangeInt(6, 10);
            const int rh = rng.rangeInt(5, 8);
            const int rx = rng.rangeInt(2, MAP_W - rw - 3);
            const int ry = rng.rangeInt(3, MAP_H - rh - 3);
            Room candidate{rx, ry, rw, rh};

            bool ok = true;
            for (const auto& existing : rooms) {
                if (candidate.overlaps(existing, 2)) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            carveRoom(candidate, rng);
            rooms.push_back(candidate);
        }

        // Connect rooms sequentially plus a couple extra loops
        for (std::size_t i = 1; i < rooms.size(); ++i) {
            carveCorridor(rooms[i - 1].cx(), rooms[i - 1].cy(), rooms[i].cx(), rooms[i].cy(), rng);
        }
        if (rooms.size() >= 4) {
            for (int e = 0; e < 2; ++e) {
                const auto a = static_cast<std::size_t>(rng.rangeInt(0, static_cast<int>(rooms.size()) - 1));
                const auto b = static_cast<std::size_t>(rng.rangeInt(0, static_cast<int>(rooms.size()) - 1));
                if (a != b) carveCorridor(rooms[a].cx(), rooms[a].cy(), rooms[b].cx(), rooms[b].cy(), rng);
            }
        }

        // Farthest room from room 0 holds the stairs
        std::size_t stairIdx = rooms.size() - 1;
        float bestDist = -1.f;
        for (std::size_t i = 1; i < rooms.size(); ++i) {
            const float d = distSq(rooms[0].centerWorld(), rooms[i].centerWorld());
            if (d > bestDist) {
                bestDist = d;
                stairIdx = i;
            }
        }
        stairsTile = {rooms[stairIdx].cx(), rooms[stairIdx].cy()};

        // Another distant room holds the Key Chest
        std::size_t keyIdx = (stairIdx == 1 && rooms.size() > 2) ? 2 : 1;
        float secondBest = -1.f;
        for (std::size_t i = 1; i < rooms.size(); ++i) {
            if (i == stairIdx) continue;
            const float d = distSq(rooms[0].centerWorld(), rooms[i].centerWorld());
            if (d > secondBest) {
                secondBest = d;
                keyIdx = i;
            }
        }
        chests.push_back({rooms[keyIdx].centerWorld(), false, true});

        // Bonus treasure chest + Healing shrine
        if (rooms.size() >= 5) {
            bool placedChest = false;
            bool placedShrine = false;
            for (std::size_t i = 1; i < rooms.size(); ++i) {
                if (i == stairIdx || i == keyIdx) continue;
                if (!placedChest && rng.chance(0.6f)) {
                    chests.push_back({rooms[i].centerWorld(), false, false});
                    placedChest = true;
                } else if (!placedShrine && rng.chance(0.75f)) {
                    shrines.push_back({rooms[i].centerWorld(), false});
                    placedShrine = true;
                }
            }
        }

        // Decorate & populate rooms
        for (std::size_t i = 0; i < rooms.size(); ++i) {
            const Room& r = rooms[i];
            // Pillars in big rooms
            if (i != 0 && i != stairIdx && i != keyIdx && r.w >= 8 && r.h >= 7 && rng.chance(0.55f)) {
                setTile(r.x + 2, r.y + 2, TileType::Pillar);
                setTile(r.x + r.w - 3, r.y + 2, TileType::Pillar);
                setTile(r.x + 2, r.y + r.h - 3, TileType::Pillar);
                setTile(r.x + r.w - 3, r.y + r.h - 3, TileType::Pillar);
            }

            // Shadow closets / wardrobes near room edges for hiding dead bodies!
            if (r.w >= 6 && r.h >= 5 && (i == 0 || rng.chance(0.55f))) {
                const sf::Vector2f cp = tileCenter(r.x + 1, r.y + 1);
                if (distSq(cp, rooms[0].centerWorld()) > 42.f * 42.f || i != 0) {
                    closets.push_back({cp, 0});
                }
            }

            // Crates along walls
            const int numCrates = (i == 0) ? 2 : rng.rangeInt(1, 3);
            for (int c = 0; c < numCrates; ++c) {
                const int cx = rng.rangeInt(r.x + 1, r.x + r.w - 2);
                const int cy = rng.rangeInt(r.y + 1, r.y + r.h - 2);
                if (getTile(cx, cy) == TileType::Floor || getTile(cx, cy) == TileType::FloorAlt) {
                    const sf::Vector2f p = tileCenter(cx, cy);
                    if (distSq(p, rooms[0].centerWorld()) > 64.f * 64.f &&
                        distSq(p, rooms[keyIdx].centerWorld()) > 48.f * 48.f &&
                        distSq(p, tileCenter(stairsTile.x, stairsTile.y)) > 48.f * 48.f) {
                        crates.push_back({p, false});
                    }
                }
            }

            // Enemies
            if (i == 0) continue;
            const int count = rng.rangeInt(2, 3 + std::min(3, floor / 2));
            for (int e = 0; e < count; ++e) {
                const int ex = rng.rangeInt(r.x + 1, r.x + r.w - 2);
                const int ey = rng.rangeInt(r.y + 1, r.y + r.h - 2);
                if (isSolidTile(getTile(ex, ey))) continue;
                EnemyKind k = EnemyKind::Slime;
                const float roll = rng.rangeFloat(0.f, 1.f);
                if (floor >= 2 && roll > 0.80f) k = EnemyKind::Brute;
                else if (roll > 0.56f) k = EnemyKind::Imp;
                else if (roll > 0.28f) k = EnemyKind::Skeleton;
                enemySpawns.push_back({k, tileCenter(ex, ey), false});
            }
        }
    }

    void buildBossFloor(Rng& rng) {
        Room start{4, MAP_H / 2 - 4, 8, 8};
        Room arena{18, MAP_H / 2 - 8, 22, 16};
        carveRoom(start, rng);
        carveRoom(arena, rng);
        carveCorridor(start.cx(), start.cy(), arena.x + 2, arena.cy(), rng);
        rooms.push_back(start);
        rooms.push_back(arena);

        // Four decorative arena pillars
        setTile(arena.x + 5, arena.y + 4, TileType::Pillar);
        setTile(arena.x + arena.w - 6, arena.y + 4, TileType::Pillar);
        setTile(arena.x + 5, arena.y + arena.h - 5, TileType::Pillar);
        setTile(arena.x + arena.w - 6, arena.y + arena.h - 5, TileType::Pillar);

        stairsTile = {arena.x + arena.w - 3, arena.cy()};
        // Supply chest, healing shrine & hiding closets in boss arena
        chests.push_back({tileCenter(start.x + 2, start.y + 2), false, false});
        shrines.push_back({tileCenter(start.x + 2, start.y + start.h - 3), false});
        closets.push_back({tileCenter(start.x + start.w - 2, start.y + 1), 0});
        closets.push_back({tileCenter(arena.x + 1, arena.y + 1), 0});
        // Crates with possible potions in arena corners
        crates.push_back({tileCenter(arena.x + 2, arena.y + 2), false});
        crates.push_back({tileCenter(arena.x + 2, arena.y + arena.h - 3), false});
        crates.push_back({tileCenter(arena.x + arena.w - 3, arena.y + 2), false});
        crates.push_back({tileCenter(arena.x + arena.w - 3, arena.y + arena.h - 3), false});

        // Boss spawns in arena center carrying the key
        enemySpawns.push_back({EnemyKind::Warden, arena.centerWorld(), true});
    }

    void buildWallsAndDecor(Rng& rng) {
        auto isWalkable = [&](int x, int y) {
            const TileType t = getTile(x, y);
            return t == TileType::Floor || t == TileType::FloorAlt ||
                   t == TileType::StairsLocked || t == TileType::StairsOpen;
        };

        // Place front walls directly adjacent to floors
        for (int y = 1; y < MAP_H - 1; ++y) {
            for (int x = 1; x < MAP_W - 1; ++x) {
                if (getTile(x, y) != TileType::Void) continue;
                bool touchesFloor = false;
                for (int dy = -1; dy <= 1 && !touchesFloor; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (isWalkable(x + dx, y + dy)) {
                            touchesFloor = true;
                            break;
                        }
                    }
                }
                if (touchesFloor) {
                    // South-facing wall gets Wall front; other edges get WallTop
                    setTile(x, y, isWalkable(x, y + 1) ? TileType::Wall : TileType::WallTop);
                }
            }
        }

        // Place flickering torches on south-facing walls
        for (int y = 1; y < MAP_H - 1; ++y) {
            for (int x = 2; x < MAP_W - 2; ++x) {
                if (getTile(x, y) == TileType::Wall && (x % 4 == 0) && rng.chance(0.75f)) {
                    const sf::Color c = (floor % 4 == 0) ? sf::Color{148, 132, 255}
                                      : (floor % 4 == 3) ? sf::Color{255, 118, 52}
                                                         : sf::Color{255, 178, 76};
                    torches.push_back({tileCenter(x, y) + sf::Vector2f{0.f, 4.f}, rng.rangeFloat(0.f, 6.28f), c, true});
                }
            }
        }

        // Subtle floor cracks / moss decals + skull & bone storytelling props + tile variants
        for (int y = 1; y < MAP_H - 1; ++y) {
            for (int x = 1; x < MAP_W - 1; ++x) {
                if (isWalkable(x, y)) {
                    const float rv = rng.rangeFloat(0.f, 1.f);
                    std::uint8_t var = 0;
                    if (rv > 0.80f) var = 3;
                    else if (rv > 0.58f) var = 2;
                    else if (rv > 0.34f) var = 1;
                    tileVariant_[static_cast<std::size_t>(y * MAP_W + x)] = var;

                    if (rng.chance(0.055f)) {
                        props.push_back({tileCenter(x, y) + sf::Vector2f{rng.rangeFloat(-6.f, 6.f), rng.rangeFloat(-5.f, 5.f)},
                                         static_cast<std::uint8_t>(rng.chance(0.45f) ? 0 : 1)});
                    }
                }
            }
        }
    }

    void buildFurnitureAndStory(Rng& rng) {
        const int theme = (floor - 1) % 4; // 0=Parlor, 1=Library, 2=Cellar, 3=Attic
        auto isNearCritical = [&](const sf::Vector2f& p) {
            if (distSq(p, playerSpawn) < 58.f * 58.f) return true;
            if (distSq(p, stairsWorld) < 58.f * 58.f) return true;
            for (const auto& ch : chests) if (distSq(p, ch.pos) < 42.f * 42.f) return true;
            for (const auto& al : alarms) if (distSq(p, al.pos) < 42.f * 42.f) return true;
            for (const auto& cl : closets) if (distSq(p, cl.pos) < 42.f * 42.f) return true;
            return false;
        };

        int awakenBudget = isBossFloor ? 2 : std::min(2, 1 + (floor >= 2 ? 1 : 0));
        for (std::size_t i = 0; i < rooms.size(); ++i) {
            const Room& r = rooms[i];
            if (r.w < 5 || r.h < 4) continue;

            // Theme-matched hero furniture near top/north wall of room
            const sf::Vector2f backLeft = tileCenter(r.x + 1, r.y);
            const sf::Vector2f backRight = tileCenter(r.x + r.w - 2, r.y);
            const sf::Vector2f midPos = tileCenter(r.cx(), r.y + r.h - 2);

            if (!isNearCritical(backLeft)) {
                const FurnitureKind fk = (theme == 1) ? FurnitureKind::Bookshelf
                                       : (theme == 2) ? FurnitureKind::Sarcophagus
                                       : (theme == 0) ? FurnitureKind::GrandClock
                                                      : FurnitureKind::Bookshelf;
                furniture.push_back({fk, backLeft, rng.rangeFloat(0.f, 6.28f), false, false, 0.f});
            }
            if (!isNearCritical(backRight)) {
                const bool makeKnight = (i > 0) && (rng.chance(0.65f) || furniture.empty());
                if (makeKnight) {
                    const bool canAwaken = (awakenBudget > 0 && i != 0 && rng.chance(0.65f));
                    if (canAwaken) --awakenBudget;
                    furniture.push_back({FurnitureKind::KnightStatue, backRight, rng.rangeFloat(0.f, 6.28f), false, canAwaken, 0.f});
                } else {
                    furniture.push_back({FurnitureKind::Banner, backRight, rng.rangeFloat(0.f, 6.28f), false, false, 0.f});
                }
            }
            if (i != 0 && r.w >= 6 && r.h >= 5 && !isNearCritical(midPos)) {
                if (theme == 0 || theme == 1) {
                    furniture.push_back({FurnitureKind::Table, midPos, rng.rangeFloat(0.f, 6.28f), false, false, 0.f});
                } else if (theme == 2) {
                    furniture.push_back({FurnitureKind::Sarcophagus, midPos, rng.rangeFloat(0.f, 6.28f), false, false, 0.f});
                }
            }
            // Extra wall banner along top edge
            if (r.w >= 7 && rng.chance(0.75f)) {
                const sf::Vector2f bp = tileCenter(r.cx(), r.y);
                if (!isNearCritical(bp)) {
                    furniture.push_back({FurnitureKind::Banner, bp, rng.rangeFloat(0.f, 6.28f), false, false, 0.f});
                }
            }
        }

        // Guarantee at least 1 unlit Knight Statue on every floor!
        bool hasKnight = false;
        for (const auto& f : furniture) if (f.kind == FurnitureKind::KnightStatue) hasKnight = true;
        if (!hasKnight && !rooms.empty()) {
            const Room& r = rooms.back();
            furniture.push_back({FurnitureKind::KnightStatue, tileCenter(r.x + 1, r.y + 1), 0.f, false, false, 0.f});
        }

        // 1 glowing Manor Chronicle Lore Note per floor in a side room
        const std::size_t loreRoom = (rooms.size() >= 3) ? 1 : 0;
        const Room& lr = rooms[loreRoom];
        loreNotes.push_back({tileCenter(std::clamp(lr.x + 2, lr.x, lr.x + lr.w - 1),
                                        std::clamp(lr.cy(), lr.y, lr.y + lr.h - 1)),
                             theme, false});

        // 1 Elemental/Magic Sword pedestal per floor in a side/treasure room!
        if (!rooms.empty()) {
            const std::size_t swRoom = (rooms.size() >= 4) ? 2 : (rooms.size() >= 2 ? 1 : 0);
            const Room& sr = rooms[swRoom];
            std::uint8_t sid = 1; // Emberbrand
            if (floor == 1) sid = rng.chance(0.55f) ? 1 : 2;
            else if (floor == 2) sid = rng.chance(0.5f) ? 2 : 3;
            else if (floor == 3) sid = rng.chance(0.5f) ? 3 : 4;
            else sid = static_cast<std::uint8_t>(1 + (rng.nextU32() % 4u));
            sf::Vector2f sp = tileCenter(std::clamp(sr.x + sr.w - 2, sr.x, sr.x + sr.w - 1),
                                         std::clamp(sr.cy(), sr.y, sr.y + sr.h - 1));
            if (distSq(sp, playerSpawn) < 36.f * 36.f) sp.x += TILE_SIZE * 1.5f;
            swordPickups.push_back({sp, sid, false});
        }
    }
};

} // namespace ec
