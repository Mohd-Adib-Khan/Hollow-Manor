#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>

namespace ec {

inline constexpr int TILE_SIZE = 32;
inline constexpr int MAP_W = 48;
inline constexpr int MAP_H = 36;
inline constexpr unsigned int VIEW_W = 960;
inline constexpr unsigned int VIEW_H = 540;
inline constexpr unsigned int WIN_W = 1280;
inline constexpr unsigned int WIN_H = 720;
inline constexpr float FIXED_DT = 1.f / 60.f;
inline constexpr float PI = 3.14159265359f;

enum class EntityState : std::uint8_t {
    Idle,
    Walk,
    Attack,
    Hurt
};

enum class TileType : std::uint8_t {
    Void,
    Floor,
    FloorAlt,
    Wall,
    WallTop,
    Pillar,
    StairsLocked,
    StairsOpen
};

enum class GameMode : std::uint8_t {
    Title,
    Playing,
    LevelUp,
    Shop,
    TouchLayout,
    Paused,
    GameOver
};

struct GunDef {
    std::string name;
    std::string desc;
    int price = 0;
    int maxMag = 6;
    float dmgMult = 1.f;
    float fireCd = 0.36f;
    float speed = 500.f;
    float optRange = 165.f;
    float maxRange = 280.f;
    float noiseRadius = 86.f;
    int pellets = 1;
    float spread = 0.f;
    sf::Color tracerColor{255, 224, 128};
    float reloadTime = 1.05f;
    int maxReserve = 18;
    std::string arrowName = "Whisper Arrow";
    std::uint8_t arrowClass = 0; // 0=Whisper, 1=Broadhead, 2=Split, 3=Blaze(ignite)
};

enum class SwordEffect : std::uint8_t {
    None,
    Fire,
    Frost,
    Lightning,
    Shadow
};

struct SwordDef {
    std::string name;
    std::string desc;
    int price = 0;
    float dmgMult = 1.f;
    float backstabMult = 4.5f;
    float bossBackstabMult = 2.2f;
    float reachBonus = 0.f;
    SwordEffect effect = SwordEffect::None;
    sf::Color arcColor{210, 228, 246};
};

// Persistent boss-stage checkpoint save (binary-safe text format, zero UB, RAII)
struct SaveData {
    static constexpr std::uint32_t MAGIC = 0x484D5356u; // "HMSV"
    static constexpr std::uint32_t VERSION = 1u;
    int savedFloor = 1;
    int bestFloor = 1;
    int gold = 0;
    int maxHp = 90;
    int attack = 22;
    int level = 1;
    int xp = 0;
    int xpNext = 55;
    int potions = 1;
    int bombs = 2;
    std::uint8_t bowMask = 1u;
    int currentBow = 0;
    std::uint8_t swordMask = 1u;
    int currentSword = 0;
    int arrowReserve[4]{12, 0, 0, 0};
};

enum class EnemyKind : std::uint8_t {
    Slime,
    Skeleton,
    Imp,
    Brute,
    Warden
};

enum class PickupKind : std::uint8_t {
    Gold,
    Xp,
    Potion,
    Key,
    Ammo
};

struct UpgradeOption {
    std::string title;
    std::string desc;
    sf::Color accent;
    int id = 0;
};

struct BiomePalette {
    std::string name;
    sf::Color bg;
    sf::Color floorA;
    sf::Color floorB;
    sf::Color floorCrack;
    sf::Color wallFront;
    sf::Color wallTop;
    sf::Color wallAccent;
    sf::Color ambientTint;
};

inline BiomePalette getBiome(int floor) {
    switch ((floor - 1) % 4) {
        case 0:
            // Aged Victorian Parlor (warm dark oak & faded crimson)
            return {"PARLOR WING", {10, 9, 14}, {58, 42, 32}, {50, 36, 28}, {30, 22, 18},
                    {62, 46, 52}, {30, 22, 26}, {116, 46, 54}, {255, 212, 162, 28}};
        case 1:
            // Haunted Library (mahogany, dusty slate, antique gold)
            return {"OLD LIBRARY", {11, 10, 16}, {52, 44, 40}, {45, 38, 34}, {28, 22, 22},
                    {58, 48, 46}, {28, 24, 24}, {132, 104, 62}, {255, 200, 146, 28}};
        case 2:
            // Cursed Cellar / Crypt (damp stone, verdigris, candle wax)
            return {"DAMP CELLAR", {8, 10, 14}, {40, 44, 48}, {34, 38, 42}, {22, 26, 30},
                    {52, 56, 62}, {24, 28, 32}, {68, 106, 98}, {214, 228, 202, 26}};
        default:
            // Grand Haunted Attic (midnight blue-violet, spectral moonlight)
            return {"GRAND ATTIC", {8, 8, 16}, {36, 34, 48}, {30, 28, 42}, {54, 44, 82},
                    {48, 44, 64}, {22, 20, 32}, {108, 92, 168}, {178, 184, 255, 28}};
    }
}

inline bool isSolidTile(TileType t) {
    return t == TileType::Void || t == TileType::Wall || t == TileType::WallTop || t == TileType::Pillar;
}

inline bool intersects(const sf::FloatRect& a, const sf::FloatRect& b) {
    return a.findIntersection(b).has_value();
}

inline float length(const sf::Vector2f& v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline sf::Vector2f normalize(const sf::Vector2f& v) {
    const float len = length(v);
    if (len < 1e-5f) return {0.f, 0.f};
    return {v.x / len, v.y / len};
}

inline float distSq(const sf::Vector2f& a, const sf::Vector2f& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

inline float clampAngleDiff(float a, float b) {
    float d = b - a;
    while (d > PI) d -= 2.f * PI;
    while (d < -PI) d += 2.f * PI;
    return d;
}

// Deterministic cross-platform PRNG (identical on Linux libstdc++ AND Android libc++!)
struct Rng {
    std::uint32_t state = 0x12345678u;

    explicit Rng(std::uint32_t seed = 0x9e3779b9u) {
        state = (seed == 0u) ? 0x6d2b79f5u : seed;
    }

    std::uint32_t nextU32() {
        // Mulberry32 / XorShift32 hybrid — 100% identical across all compilers/OSes
        std::uint32_t x = state;
        x ^= x << 13u;
        x ^= x >> 17u;
        x ^= x << 5u;
        state = x;
        return x;
    }

    int rangeInt(int lo, int hi) {
        if (lo > hi) std::swap(lo, hi);
        const std::uint32_t span = static_cast<std::uint32_t>(hi - lo + 1);
        return lo + static_cast<int>(nextU32() % span);
    }

    float rangeFloat(float lo, float hi) {
        const float u = static_cast<float>(nextU32() & 0x00ffffffu) / 16777216.f;
        return lo + u * (hi - lo);
    }

    bool chance(float p) {
        return rangeFloat(0.f, 1.f) < p;
    }
};

} // namespace ec
