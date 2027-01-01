#pragma once

#include "Assets.hpp"
#include "Audio.hpp"
#include "Dungeon.hpp"
#include "Network.hpp"
#include "Platform.hpp"
#include "Types.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace ec {

struct Player {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    sf::Vector2f halfSize{10.f, 10.f};
    sf::Vector2f aimDir{1.f, 0.f};
    EntityState state = EntityState::Idle;

    int maxHp = 90;
    int hp = 90;
    float displayHp = 90.f;
    int attack = 22;
    float moveSpeed = 162.f;
    float critChance = 0.12f;
    float knifeReach = 48.f;
    float fury = 60.f; // 0..100 for [F] Soul Nova
    float lightExposure = 0.5f; // 0=deep shadow, 1=brightly lit
    bool sneaking = false;
    int ammo = 4;       // current magazine bullets
    int maxAmmo = 6;
    int reserveAmmo = 12; // spare bullets for reloading!
    float reloadTimer = 0.f;
    float reloadDuration = 1.05f;
    bool downed = false; // Co-Op: downed player spectates alive partner until both die or floor clears!
    float gunCooldown = 0.f;
    float knifeCooldown = 0.f;
    float muzzleFlash = 0.f;
    float recoilKick = 0.f;
    int stealthKills = 0;
    int bodiesHidden = 0;
    int bombs = 2;
    int maxBombs = 4;
    float bombCooldown = 0.f;

    // Body carry state
    bool carryingBody = false;
    EnemyKind carriedKind = EnemyKind::Skeleton;
    bool carriedFacingLeft = false;

    // Bow & Arrow Armory (4 unlockable bows with distinct arrow classes!)
    int currentGun = 0;
    std::array<bool, 4> gunUnlocked{true, false, false, false};
    std::array<int, 4> gunAmmo{6, 0, 0, 0};
    std::array<int, 4> gunReserve{18, 0, 0, 0};

    // Collectible & Purchasable Elemental/Magic Swords (5 blades!)
    int currentSword = 0;
    std::array<bool, 5> swordUnlocked{true, false, false, false, false};
    bool holdingSword = false; // Toggle between Bow & Sword via Mouse Scroll Wheel or [V]

    int level = 1;
    int xp = 0;
    int xpNext = 55;
    int gold = 0;
    int potions = 1;
    int kills = 0;
    bool hasKey = false;

    int comboStep = 0;
    float comboWindow = 0.f;
    int comboHits = 0;
    float comboHitTimer = 0.f;

    float attackTimer = 0.f;
    float attackCooldown = 0.f;
    float attackAngle = 0.f;
    bool swingHitDone = false;

    float dashTimer = 0.f;
    float dashCooldown = 0.f;
    float dashMaxCooldown = 1.05f;
    sf::Vector2f dashDir{1.f, 0.f};

    float invulnTimer = 0.f;
    float hurtTimer = 0.f;
    float animTime = 0.f;
    bool facingLeft = false;

    sf::FloatRect bounds() const {
        return {{pos.x - halfSize.x, pos.y - halfSize.y}, {halfSize.x * 2.f, halfSize.y * 2.f}};
    }
};

struct Enemy {
    EnemyKind kind = EnemyKind::Slime;
    EntityState state = EntityState::Idle;
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    sf::Vector2f halfSize{10.f, 10.f};
    sf::Vector2f wanderDir{1.f, 0.f};
    sf::Vector2f attackDir{1.f, 0.f};

    int hp = 30;
    int maxHp = 30;
    int damage = 8;
    float speed = 65.f;
    int xpReward = 14;
    bool dropsKey = false;
    bool alerted = false;
    bool enraged = false;
    bool investigating = false;
    bool runningToAlarm = false;
    bool searchingAlarm = false;
    int targetAlarmIdx = -1;
    float searchTimer = 0.f;
    float searchStepTimer = 0.f;
    sf::Vector2f alarmSitePos{};
    float facingAngle = 0.f;
    float suspicion = 0.f; // 0..1
    float visionRange = 175.f;
    float visionHalfAngle = 0.56f;
    sf::Vector2f investigatePos{};
    float investigateTimer = 0.f;

    float stateTimer = 0.f;
    float attackCooldown = 0.f;
    float hurtTimer = 0.f;
    float flashTimer = 0.f;
    float animTime = 0.f;
    bool didAttackEffect = false;
    bool facingLeft = false;
    int bossPhase = 0;
    float bossSummonCd = 8.f;
    float burnTimer = 0.f;
    float burnTick = 0.f;
    float chillTimer = 0.f;

    sf::FloatRect bounds() const {
        return {{pos.x - halfSize.x, pos.y - halfSize.y}, {halfSize.x * 2.f, halfSize.y * 2.f}};
    }
};

struct Projectile {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    float radius = 6.f;
    int damage = 10;
    float life = 3.f;
    sf::Color color{255, 118, 42};
    bool fromPlayer = false;
    sf::Vector2f origin{};
    float optRange = 165.f;
    float maxRange = 280.f;
    std::uint8_t arrowClass = 0; // 0=Whisper(3x stealth), 1=Broadhead(pierce 2), 2=Voidfang(chill volley), 3=Blaze(AOE+burn)
    int pierceLeft = 0;
};

struct LightningBolt {
    sf::Vector2f a{};
    sf::Vector2f b{};
    float life = 0.16f;
    float maxLife = 0.16f;
    sf::Color color{158, 224, 255};
};

struct SoundRipple {
    sf::Vector2f pos{};
    float radius = 4.f;
    float maxRadius = 110.f;
    float life = 0.45f;
    float maxLife = 0.45f;
    sf::Color color{150, 224, 255};
};

struct ThrownBomb {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    float fuse = 1.65f;
    float maxFuse = 1.65f;
    float tickTimer = 0.4f;
};

struct Pickup {
    PickupKind kind = PickupKind::Gold;
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    int value = 1;
    float life = 0.f;
};

struct Particle {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    float size = 3.f;
    float life = 0.3f;
    float maxLife = 0.3f;
    sf::Color color{255, 255, 255};
    bool additive = false;
};

struct ShellCasing {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    float angle = 0.f;
    float spin = 0.f;
    float life = 5.f;
};

struct AmbientMote {
    sf::Vector2f pos{};
    sf::Vector2f vel{};
    float size = 2.f;
    float phase = 0.f;
};

struct SlashArc {
    sf::Vector2f origin{};
    float angle = 0.f;
    float spread = 1.9f;
    float radius = 48.f;
    float life = 0.14f;
    float maxLife = 0.14f;
    sf::Color color{255, 240, 200};
    bool heavy = false;
};

struct AfterImage {
    sf::Vector2f pos{};
    bool facingLeft = false;
    float life = 0.18f;
    float maxLife = 0.18f;
};

struct FloatingText {
    std::string text;
    sf::Vector2f pos{};
    sf::Vector2f vel{0.f, -38.f};
    float life = 0.7f;
    float maxLife = 0.7f;
    sf::Color color{255, 255, 255};
    unsigned int size = 14;
};

struct Shockwave {
    sf::Vector2f pos{};
    float radius = 6.f;
    float maxRadius = 68.f;
    float life = 0.28f;
    float maxLife = 0.28f;
    sf::Color color{255, 110, 56};
};

class Game {
public:
    Game()
#if defined(__ANDROID__)
        : window_(sf::VideoMode::getDesktopMode(), "HOLLOW MANOR", sf::State::Fullscreen),
#else
        : window_(sf::VideoMode({WIN_W, WIN_H}), "HOLLOW MANOR", sf::State::Windowed),
#endif
          worldView_(sf::FloatRect({0.f, 0.f}, {static_cast<float>(VIEW_W), static_cast<float>(VIEW_H)})),
          uiView_(sf::FloatRect({0.f, 0.f}, {static_cast<float>(WIN_W), static_cast<float>(WIN_H)})),
          lightMap_({VIEW_W / 2, VIEW_H / 2}) {
        window_.setVerticalSyncEnabled(true);
#if !defined(__ANDROID__)
        window_.setFramerateLimit(120);
#endif
        window_.setMouseCursorVisible(false);
#if !defined(__ANDROID__)
        window_.setIcon(assets_.windowIcon);
#endif
        lightMap_.setSmooth(true);
        rng_.state = static_cast<std::uint32_t>(std::random_device{}());
        if (rng_.state == 0u) rng_.state = 0x9e3779b9u;
        loadCheckpoint();
        startNewRun(true, false);
    }

    void run() {
        sf::Clock clock;
        float accumulator = 0.f;

        while (window_.isOpen()) {
            const float rawDt = clock.restart().asSeconds();
            const float frameDt = std::min(rawDt, 0.05f);
            globalTime_ += frameDt;

            handleEvents();

            if (mode_ == GameMode::Playing) {
                runTimer_ += frameDt;
                if (net_.role == NetRole::Client) {
                    updateClientNet(frameDt);
                    updateVisualsOnly(frameDt);
                    const Player& me = localOp();
                    sf::Vector2f specTarget = me.pos;
                    if (me.downed) {
                        if (!player_.downed && player_.hp > 0) specTarget = player_.pos;
                        else {
                            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                                if ((activeMask_ & (1u << s)) && !remoteAt(s).downed) {
                                    specTarget = remoteAt(s).pos;
                                    break;
                                }
                            }
                        }
                    }
                    camPos_ += (specTarget - camPos_) * std::min(1.f, frameDt * 10.f);
                } else if (hitstopTimer_ > 0.f) {
                    hitstopTimer_ -= frameDt;
                    updateVisualsOnly(frameDt * 0.2f);
                } else {
                    accumulator += frameDt;
                    while (accumulator >= FIXED_DT) {
                        fixedUpdate(FIXED_DT);
                        accumulator -= FIXED_DT;
                    }
                    if (net_.role == NetRole::Host) updateHostNet(frameDt);
                }
            } else if (mode_ == GameMode::Title) {
                pollLobbyNet(frameDt);
                updateVisualsOnly(frameDt);
            } else if (net_.role != NetRole::Solo) {
                // Keep syncing in GameOver, Paused, Shop, and LevelUp so maps NEVER diverge!
                if (net_.role == NetRole::Host) updateHostNet(frameDt);
                else updateClientNet(frameDt);
                updateVisualsOnly(frameDt);
            }

            render();
        }
    }

private:
    sf::RenderWindow window_;
    sf::View worldView_;
    sf::View uiView_;
    sf::RenderTexture lightMap_;
    Assets assets_;
    Audio audio_;
    TouchControls touch_;
    InputState pendingTouch_;
    NetSession net_;
    std::array<Player, MAX_REMOTE_PLAYERS> remotes_{};
    std::array<RemoteInput, MAX_REMOTE_PLAYERS> remoteIns_{};
    std::array<std::uint16_t, MAX_REMOTE_PLAYERS> remoteLatches_{};
    std::array<float, MAX_REMOTE_PLAYERS> remoteInteractCds_{};
    std::array<bool, MAX_REMOTE_PLAYERS> hasSavedRemote_{};
    std::array<std::uint32_t, MAX_REMOTE_PLAYERS> savedRemoteTokens_{};
    std::uint8_t activeMask_ = 1;   // bit0..3 = P1..P4 active
    std::uint8_t readyMask_ = 0;    // bit0..3 = P1..P4 ready (pre-match lobby OR GameOver OK)
    bool lobbyStarted_ = false;
    float lobbySnapTimer_ = 0.f;
    float netSendTimer_ = 0.f;
    float pingTimer_ = 0.f;
    float joinRetryTimer_ = 0.f;
    std::uint32_t runId_ = 1;
    std::uint32_t lastRxRunId_ = 0;
    std::uint32_t txSnapSeq_ = 0;
    std::uint32_t lastRxSnapSeq_ = 0;
    bool forceFullSync_ = false;
    bool snapNextPartnerPos_ = false;
    bool snapNextPlayerPos_ = false;
    bool hostLeftGame_ = false;
    sf::FloatRect gameOverOkRect_{{WIN_W * 0.5f - 160.f, WIN_H * 0.62f}, {320.f, 54.f}};

    Player& remoteAt(int slot) {
        return remotes_[static_cast<std::size_t>(std::clamp(slot, 1, MAX_REMOTE_PLAYERS) - 1)];
    }
    const Player& remoteAt(int slot) const {
        return remotes_[static_cast<std::size_t>(std::clamp(slot, 1, MAX_REMOTE_PLAYERS) - 1)];
    }
    int mySlot() const {
        return (net_.role == NetRole::Client) ? std::clamp<int>(net_.mySlot, 1, MAX_REMOTE_PLAYERS) : 0;
    }
    Player& localOp() {
        return (net_.role == NetRole::Client) ? remoteAt(mySlot()) : player_;
    }
    const Player& localOp() const {
        return (net_.role == NetRole::Client) ? remoteAt(mySlot()) : player_;
    }
    static sf::Color slotColor(int slot) {
        static constexpr sf::Color COLS[4] = {
            {238, 196, 112}, {118, 214, 255}, {118, 255, 178}, {214, 152, 255}
        };
        return COLS[static_cast<std::size_t>(std::clamp(slot, 0, 3))];
    }
    static sf::Vector2f slotSpawnOffset(int slot) {
        static constexpr sf::Vector2f OFFS[4] = {
            {0.f, 0.f}, {26.f, 0.f}, {-26.f, 0.f}, {0.f, 26.f}
        };
        return OFFS[static_cast<std::size_t>(std::clamp(slot, 0, 3))];
    }
    std::uint8_t computeActiveMask() const {
        std::uint8_t m = 1u;
        if (net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s)) m |= static_cast<std::uint8_t>(1u << s);
            }
        } else if (net_.role == NetRole::Client) {
            m = static_cast<std::uint8_t>(activeMask_ | (1u << mySlot()));
        }
        return m;
    }
    bool allConnectedPlayersReady() const {
        const std::uint8_t mask = computeActiveMask();
        return (mask & readyMask_) == mask;
    }
    bool anyRemoteSaved() const {
        for (bool b : hasSavedRemote_) if (b) return true;
        return false;
    }
    bool anyPlayerAlive() const {
        if (!player_.downed && player_.hp > 0) return true;
        if (net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s) && !remoteAt(s).downed && remoteAt(s).hp > 0) return true;
            }
        }
        return false;
    }
    float reconnectToastTimer_ = 0.f;
    std::string reconnectToast_;
    sf::Clock pingClock_;
    std::string joinIp_ = "192.168.";
    std::string joinCode_ = "";
    bool joinCodeMode_ = true; // default to 4-char Online Room Code for instant internet Co-Op!
    std::vector<sf::FloatRect> keypadRects_;
    Rng rng_;
    Dungeon dungeon_;
    Player player_;

    GameMode mode_ = GameMode::Title;
    int floor_ = 1;
    int bestFloor_ = 1;
    int hauntAlert_ = 0; // Manor Alarm: 0=CALM, 1-2=HUNTED, 3+=LOCKDOWN
    float globalTime_ = 0.f;
    float runTimer_ = 0.f;
    float hitstopTimer_ = 0.f;
    float shakePower_ = 0.f;
    float floorBannerTimer_ = 0.f;
    float damageVignette_ = 0.f;
    float reticlePulse_ = 0.f;
    sf::Vector2f camPos_{};

    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<Projectile> projectiles_;
    std::vector<Pickup> pickups_;
    std::vector<Particle> particles_;
    std::vector<ShellCasing> shells_;
    std::vector<AmbientMote> motes_;
    std::vector<SlashArc> slashes_;
    std::vector<LightningBolt> bolts_;
    std::vector<AfterImage> afterImages_;
    std::vector<FloatingText> floats_;
    std::vector<Shockwave> shockwaves_;
    SaveData saveData_{};
    bool hasCheckpoint_ = false;

    static std::string saveFilePath() {
        return TouchControls::storagePath("hollow_manor_save.dat");
    }

    static bool writeSaveFile(const SaveData& sd, const std::string& path = saveFilePath()) {
        const auto parent = std::filesystem::path(path).parent_path();
        if (!parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
        }
        std::ofstream f(path, std::ios::trunc);
        if (!f) return false;
        f << SaveData::MAGIC << " " << SaveData::VERSION << "\n"
          << sd.savedFloor << " " << sd.bestFloor << " " << sd.gold << " "
          << sd.maxHp << " " << sd.attack << " " << sd.level << " "
          << sd.xp << " " << sd.xpNext << " " << sd.potions << " " << sd.bombs << "\n"
          << static_cast<unsigned>(sd.bowMask) << " " << sd.currentBow << " "
          << static_cast<unsigned>(sd.swordMask) << " " << sd.currentSword << "\n"
          << sd.arrowReserve[0] << " " << sd.arrowReserve[1] << " "
          << sd.arrowReserve[2] << " " << sd.arrowReserve[3] << "\n";
        f.flush();
        return f.good();
    }

    static bool readSaveFile(SaveData& out, const std::string& path = saveFilePath()) {
        std::ifstream f(path);
        if (!f) return false;
        std::uint32_t magic = 0, ver = 0;
        if (!(f >> magic >> ver) || magic != SaveData::MAGIC || ver != SaveData::VERSION) return false;
        SaveData sd;
        unsigned bMask = 1u, sMask = 1u;
        if (!(f >> sd.savedFloor >> sd.bestFloor >> sd.gold >> sd.maxHp >> sd.attack >> sd.level
                >> sd.xp >> sd.xpNext >> sd.potions >> sd.bombs
                >> bMask >> sd.currentBow >> sMask >> sd.currentSword
                >> sd.arrowReserve[0] >> sd.arrowReserve[1] >> sd.arrowReserve[2] >> sd.arrowReserve[3])) {
            return false;
        }
        sd.savedFloor = std::max(1, sd.savedFloor);
        sd.bestFloor = std::max(sd.savedFloor, sd.bestFloor);
        sd.maxHp = std::max(60, sd.maxHp);
        sd.attack = std::max(10, sd.attack);
        sd.level = std::max(1, sd.level);
        sd.xpNext = std::max(25, sd.xpNext);
        sd.bowMask = static_cast<std::uint8_t>((bMask | 1u) & 0x0Fu);
        sd.swordMask = static_cast<std::uint8_t>((sMask | 1u) & 0x1Fu);
        sd.currentBow = std::clamp(sd.currentBow, 0, 3);
        sd.currentSword = std::clamp(sd.currentSword, 0, 4);
        out = sd;
        return true;
    }

    void loadCheckpoint() {
        SaveData sd;
        if (readSaveFile(sd)) {
            saveData_ = sd;
            bestFloor_ = std::max(bestFloor_, sd.bestFloor);
            hasCheckpoint_ = (sd.savedFloor > 1);
        }
    }

    void saveCheckpoint(int nextStageFloor) {
        saveData_.savedFloor = std::max(saveData_.savedFloor, nextStageFloor);
        saveData_.bestFloor = std::max(bestFloor_, nextStageFloor);
        bestFloor_ = saveData_.bestFloor;
        saveData_.gold = player_.gold;
        saveData_.maxHp = player_.maxHp;
        saveData_.attack = player_.attack;
        saveData_.level = player_.level;
        saveData_.xp = player_.xp;
        saveData_.xpNext = player_.xpNext;
        saveData_.potions = std::max(1, player_.potions);
        saveData_.bombs = std::max(1, player_.bombs);
        saveData_.bowMask = static_cast<std::uint8_t>(
            (player_.gunUnlocked[0] ? 1u : 0u) | (player_.gunUnlocked[1] ? 2u : 0u) |
            (player_.gunUnlocked[2] ? 4u : 0u) | (player_.gunUnlocked[3] ? 8u : 0u));
        saveData_.currentBow = std::clamp(player_.currentGun, 0, 3);
        saveData_.swordMask = static_cast<std::uint8_t>(
            (player_.swordUnlocked[0] ? 1u : 0u) | (player_.swordUnlocked[1] ? 2u : 0u) |
            (player_.swordUnlocked[2] ? 4u : 0u) | (player_.swordUnlocked[3] ? 8u : 0u) |
            (player_.swordUnlocked[4] ? 16u : 0u));
        saveData_.currentSword = std::clamp(player_.currentSword, 0, 4);
        for (int i = 0; i < 4; ++i) saveData_.arrowReserve[i] = player_.gunReserve[static_cast<std::size_t>(i)];
        if (writeSaveFile(saveData_)) {
            hasCheckpoint_ = (saveData_.savedFloor > 1);
        }
    }

    void applyCheckpointToPlayer(Player& p) {
        const auto guns = getGuns();
        p.gold = saveData_.gold;
        p.maxHp = saveData_.maxHp;
        p.hp = saveData_.maxHp;
        p.displayHp = static_cast<float>(saveData_.maxHp);
        p.attack = saveData_.attack;
        p.level = saveData_.level;
        p.xp = saveData_.xp;
        p.xpNext = saveData_.xpNext;
        p.potions = std::max(1, saveData_.potions);
        p.bombs = std::max(1, saveData_.bombs);
        for (std::size_t i = 0; i < 4; ++i) {
            p.gunUnlocked[i] = ((saveData_.bowMask & (1u << i)) != 0u) || (i == 0);
            p.gunAmmo[i] = p.gunUnlocked[i] ? guns[i].maxMag : 0;
            p.gunReserve[i] = p.gunUnlocked[i] ? std::max(guns[i].maxMag * 2, saveData_.arrowReserve[i]) : 0;
        }
        p.currentGun = p.gunUnlocked[static_cast<std::size_t>(saveData_.currentBow)] ? saveData_.currentBow : 0;
        p.ammo = p.gunAmmo[static_cast<std::size_t>(p.currentGun)];
        p.maxAmmo = guns[static_cast<std::size_t>(p.currentGun)].maxMag;
        p.reserveAmmo = p.gunReserve[static_cast<std::size_t>(p.currentGun)];
        for (std::size_t i = 0; i < 5; ++i) {
            p.swordUnlocked[i] = ((saveData_.swordMask & (1u << i)) != 0u) || (i == 0);
        }
        p.currentSword = p.swordUnlocked[static_cast<std::size_t>(saveData_.currentSword)] ? saveData_.currentSword : 0;
    }
    std::vector<SoundRipple> soundRipples_;
    std::vector<ThrownBomb> bombs_;
    static int shopCardToAction(std::size_t cardIdx) {
        if (cardIdx < 4) return static_cast<int>(cardIdx);          // Bows 0..3
        if (cardIdx < 8) return 21 + static_cast<int>(cardIdx - 4); // Swords 1..4 (action 21..24)
        return 4 + static_cast<int>(cardIdx - 8);                   // 4=Arrows, 5=Tonic, 6=Bomb
    }

    std::vector<UpgradeOption> currentUpgrades_;
    std::vector<sf::FloatRect> upgradeCardRects_;
    std::vector<sf::FloatRect> shopCardRects_;
    std::vector<sf::FloatRect> menuBtnRects_;
    std::vector<sf::FloatRect> pauseBtnRects_;
    std::vector<sf::FloatRect> layoutBtnRects_;
    bool mouseLayoutDrag_ = false;
    sf::FloatRect hudPauseRect_{{WIN_W - 238.f, 16.f}, {44.f, 44.f}};
    int menuIndex_ = 0;
    int menuSubPage_ = 0; // 0=Main, 1=Controls, 2=ArmoryInfo, 3=HostLobby, 4=JoinLobby

    static std::array<GunDef, 4> getGuns() {
        return {{
            {"SHORTBOW", "Whisper · 3x Stealth\nQuiet · No Reload", 0, 24, 1.05f, 0.30f, 540.f, 200.f, 330.f, 56.f, 1, 0.f, {255, 224, 128}, 0.f, 24, "Whisper Arrow", 0},
            {"LONGBOW", "Broadhead · Pierce x2\nNo Falloff · Silent", 65, 18, 1.38f, 0.42f, 680.f, 360.f, 500.f, 44.f, 1, 0.f, {92, 248, 224}, 0.f, 18, "Broadhead Arrow", 1},
            {"RECURVE", "Voidfang · 3x Volley\nCHILLS & Slows Foes", 95, 16, 0.86f, 0.50f, 530.f, 180.f, 310.f, 155.f, 3, 0.24f, {196, 124, 255}, 0.f, 16, "Voidfang Arrow", 2},
            {"SUNFIRE BOW", "Blaze · BLAST + BURN\n54px Fire Splash", 135, 14, 1.50f, 0.48f, 580.f, 280.f, 420.f, 118.f, 1, 0.f, {255, 138, 52}, 0.f, 14, "Blaze Arrow", 3}
        }};
    }

    static std::array<SwordDef, 5> getSwords() {
        return {{
            {"IRON BLADE", "Starter Steel · 4.5x Backstab", 0, 1.00f, 4.5f, 2.2f, 0.f, SwordEffect::None, {210, 228, 246}},
            {"EMBERBRAND", "Fire Sword · Burns over time", 85, 1.25f, 4.6f, 2.4f, 6.f, SwordEffect::Fire, {255, 128, 42}},
            {"FROSTFANG", "Ice Sword · Chills & slows 55%", 95, 1.15f, 4.6f, 2.4f, 6.f, SwordEffect::Frost, {112, 228, 255}},
            {"STORMREAVER", "Magic · Chain Lightning x2", 120, 1.30f, 4.8f, 2.6f, 10.f, SwordEffect::Lightning, {196, 152, 255}},
            {"VOIDBANE", "Shadow · Lifesteal + 5x Stab", 150, 1.45f, 5.2f, 3.0f, 12.f, SwordEffect::Shadow, {246, 82, 178}}
        }};
    }

    void startNewRun(bool toTitle = false, bool fromCheckpoint = true) {
        const bool useCp = fromCheckpoint && hasCheckpoint_ && saveData_.savedFloor > 1 && net_.role != NetRole::Client;
        floor_ = useCp ? saveData_.savedFloor : 1;
        runTimer_ = 0.f;
        hauntAlert_ = 0;
        player_ = Player{};
        for (auto& r : remotes_) r = Player{};
        if (useCp) {
            applyCheckpointToPlayer(player_);
            for (auto& r : remotes_) applyCheckpointToPlayer(r);
        }
        readyMask_ = 0;
        if (toTitle) {
            hasSavedRemote_ = {};
            savedRemoteTokens_ = {};
            activeMask_ = 1u;
            lobbyStarted_ = false;
            forceFullSync_ = false;
            snapNextPartnerPos_ = false;
            snapNextPlayerPos_ = false;
            hostLeftGame_ = false;
            reconnectToastTimer_ = 0.f;
        }
        mode_ = toTitle ? GameMode::Title : GameMode::Playing;
        loadFloor(floor_, false);
        if (useCp && !toTitle) {
            reconnectToast_ = "RESUMED AT CHECKPOINT FLOOR " + std::to_string(floor_);
            reconnectToastTimer_ = 2.8f;
        }
    }

    void initMotes() {
        motes_.clear();
        motes_.reserve(42);
        for (int i = 0; i < 42; ++i) {
            motes_.push_back({
                {player_.pos.x + rng_.rangeFloat(-static_cast<float>(VIEW_W) * 0.5f, static_cast<float>(VIEW_W) * 0.5f),
                 player_.pos.y + rng_.rangeFloat(-static_cast<float>(VIEW_H) * 0.5f, static_cast<float>(VIEW_H) * 0.5f)},
                {rng_.rangeFloat(-10.f, 10.f), rng_.rangeFloat(-22.f, -8.f)},
                rng_.rangeFloat(1.5f, 3.2f),
                rng_.rangeFloat(0.f, 6.28f)
            });
        }
    }

    void loadFloor(int floorNum, bool playSfx, std::uint32_t forcedSeed = 0) {
        floor_ = floorNum;
        bestFloor_ = std::max(bestFloor_, floor_);
        // Save progress after clearing EVERY level (persists on Android APK & Desktop!)
        if (net_.role != NetRole::Client && floorNum > 1 && mode_ != GameMode::Title) {
            saveCheckpoint(floorNum);
            const bool clearedBoss = ((floorNum - 1) % 3 == 0);
            reconnectToast_ = clearedBoss
                ? ("BOSS STAGE CLEARED! SAVED FLOOR " + std::to_string(floorNum))
                : ("LEVEL CLEARED! SAVED FLOOR " + std::to_string(floorNum));
            reconnectToastTimer_ = 3.2f;
        }
        if (forcedSeed != 0) {
            net_.floorSeed = forcedSeed;
        } else if (net_.role != NetRole::Client) {
            net_.floorSeed = rng_.rangeInt(1000, 99999999);
        }
        Rng mapRng(net_.floorSeed);
        dungeon_.generate(floorNum, mapRng);

        player_.pos = dungeon_.playerSpawn;
        player_.vel = {0.f, 0.f};
        player_.hasKey = false;
        player_.carryingBody = false;
        player_.reloadTimer = 0.f;
        player_.invulnTimer = 0.6f;
        if (player_.downed || player_.hp <= 0) {
            player_.downed = false;
            player_.hp = std::max(30, player_.maxHp / 2);
            player_.displayHp = static_cast<float>(player_.hp);
        }

        for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
            Player& rp = remoteAt(s);
            rp.pos = dungeon_.findSafeSpawnNear(player_.pos, rp.halfSize, slotSpawnOffset(s));
            rp.vel = {0.f, 0.f};
            rp.downed = false;
            rp.reloadTimer = 0.f;
            rp.hp = (floorNum == 1) ? rp.maxHp : std::max(rp.hp, rp.maxHp / 2);
            rp.displayHp = static_cast<float>(rp.hp);
            rp.carryingBody = false;
            rp.invulnTimer = 0.6f;
        }

        hauntAlert_ = std::max(0, hauntAlert_ - 1);
        camPos_ = localOp().pos;

        if (net_.role == NetRole::Host && net_.peerConnected) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s)) {
                    const Player& rp = remoteAt(s);
                    net_.sendWelcome(s, runId_, net_.floorSeed, floorNum, false, true,
                                     player_.pos.x, player_.pos.y, rp.pos.x, rp.pos.y);
                }
            }
        }

        enemies_.clear();
        projectiles_.clear();
        pickups_.clear();
        particles_.clear();
        shells_.clear();
        slashes_.clear();
        bolts_.clear();
        afterImages_.clear();
        floats_.clear();
        shockwaves_.clear();
        soundRipples_.clear();
        bombs_.clear();
        initMotes();

        for (const auto& sp : dungeon_.enemySpawns) {
            enemies_.push_back(createEnemy(sp.kind, sp.pos, sp.dropsKey));
        }

        floorBannerTimer_ = 2.6f;
        if (playSfx) audio_.play(Sfx::Stairs, 65.f);
        if (dungeon_.isBossFloor) audio_.play(Sfx::BossRoar, playSfx ? 65.f : 50.f);
    }

    std::unique_ptr<Enemy> createEnemy(EnemyKind kind, const sf::Vector2f& pos, bool dropsKey) {
        auto e = std::make_unique<Enemy>();
        e->kind = kind;
        e->pos = pos;
        e->dropsKey = dropsKey;
        e->animTime = rng_.rangeFloat(0.f, 6.28f);
        e->wanderDir = normalize({rng_.rangeFloat(-1.f, 1.f), rng_.rangeFloat(-1.f, 1.f)});
        if (length(e->wanderDir) < 0.1f) e->wanderDir = {1.f, 0.f};
        e->facingAngle = std::atan2(e->wanderDir.y, e->wanderDir.x);
        const float scale = 1.f + static_cast<float>(floor_ - 1) * 0.22f;

        switch (kind) {
            case EnemyKind::Slime:
                e->halfSize = {9.f, 8.f};
                e->maxHp = static_cast<int>(34.f * scale);
                e->damage = static_cast<int>(13.f * scale);
                e->speed = 76.f;
                e->xpReward = 15;
                e->visionRange = 160.f;
                e->visionHalfAngle = 0.64f;
                break;
            case EnemyKind::Skeleton:
                e->halfSize = {9.f, 10.f};
                e->maxHp = static_cast<int>(52.f * scale);
                e->damage = static_cast<int>(17.f * scale);
                e->speed = 98.f;
                e->xpReward = 22;
                e->visionRange = 205.f;
                e->visionHalfAngle = 0.58f;
                break;
            case EnemyKind::Imp:
                e->halfSize = {9.f, 9.f};
                e->maxHp = static_cast<int>(38.f * scale);
                e->damage = static_cast<int>(15.f * scale);
                e->speed = 82.f;
                e->xpReward = 24;
                e->visionRange = 230.f;
                e->visionHalfAngle = 0.55f;
                break;
            case EnemyKind::Brute:
                e->halfSize = {13.f, 13.f};
                e->maxHp = static_cast<int>(115.f * scale);
                e->damage = static_cast<int>(26.f * scale);
                e->speed = 64.f;
                e->xpReward = 45;
                e->visionRange = 180.f;
                e->visionHalfAngle = 0.52f;
                break;
            case EnemyKind::Warden:
                e->halfSize = {18.f, 18.f};
                e->maxHp = static_cast<int>(410.f * (1.f + static_cast<float>(floor_ / 3 - 1) * 0.5f));
                e->damage = static_cast<int>(28.f * scale);
                e->speed = 84.f;
                e->xpReward = 160;
                e->visionRange = 430.f;
                e->visionHalfAngle = PI;
                e->alerted = true;
                break;
        }
        e->hp = e->maxHp;
        return e;
    }

    void handleEvents() {
        while (const std::optional event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window_.close();
                return;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::M) {
                    audio_.toggleMute();
                } else if (mode_ == GameMode::Title) {
                    if (menuSubPage_ == 4) {
                        if (key->code == sf::Keyboard::Key::Escape) {
                            net_.close();
                            menuSubPage_ = 0;
                        } else if (key->code == sf::Keyboard::Key::Tab) {
                            joinCodeMode_ = !joinCodeMode_;
                        } else if (key->code == sf::Keyboard::Key::Backspace) {
                            if (joinCodeMode_) { if (!joinCode_.empty()) joinCode_.pop_back(); }
                            else { if (!joinIp_.empty()) joinIp_.pop_back(); }
                        } else if (key->code == sf::Keyboard::Key::Enter) {
                            if (joinCodeMode_) net_.startRelayClient(joinCode_);
                            else net_.startClient(joinIp_);
                        } else if (!joinCodeMode_ && key->code == sf::Keyboard::Key::Period && joinIp_.size() < 20) {
                            joinIp_.push_back('.');
                        } else if (key->code >= sf::Keyboard::Key::Num0 && key->code <= sf::Keyboard::Key::Num9) {
                            const char ch = static_cast<char>('0' + (static_cast<int>(key->code) - static_cast<int>(sf::Keyboard::Key::Num0)));
                            if (joinCodeMode_) { if (joinCode_.size() < 4) joinCode_.push_back(ch); }
                            else if (joinIp_.size() < 20) joinIp_.push_back(ch);
                        } else if (joinCodeMode_ && key->code >= sf::Keyboard::Key::A && key->code <= sf::Keyboard::Key::Z && joinCode_.size() < 4) {
                            joinCode_.push_back(static_cast<char>('A' + (static_cast<int>(key->code) - static_cast<int>(sf::Keyboard::Key::A))));
                        }
                    } else if (menuSubPage_ == 3) {
                        if (key->code == sf::Keyboard::Key::Escape) {
                            net_.close();
                            menuSubPage_ = 0;
                        } else if (key->code == sf::Keyboard::Key::Space) {
                            readyMask_ ^= 1u;
                            audio_.play(Sfx::Swap, 46.f);
                        } else if (key->code == sf::Keyboard::Key::Enter) {
                            tryStartLobbyMatch();
                        }
                    } else if (menuSubPage_ == 5) {
                        if (key->code == sf::Keyboard::Key::Escape) {
                            net_.close();
                            menuSubPage_ = 0;
                        } else if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
                            const bool next = ((readyMask_ & (1u << mySlot())) == 0u);
                            if (next) readyMask_ |= static_cast<std::uint8_t>(1u << mySlot());
                            else readyMask_ &= static_cast<std::uint8_t>(~(1u << mySlot()));
                            net_.sendReady(next);
                            audio_.play(Sfx::Swap, 46.f);
                        }
                    } else if (menuSubPage_ != 0) {
                        if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Enter ||
                            key->code == sf::Keyboard::Key::Space) {
                            menuSubPage_ = 0;
                            audio_.play(Sfx::Swap, 44.f);
                        }
                    } else if (key->code == sf::Keyboard::Key::W || key->code == sf::Keyboard::Key::Up) {
                        menuIndex_ = (menuIndex_ + 5) % 6;
                        audio_.play(Sfx::Swap, 34.f);
                    } else if (key->code == sf::Keyboard::Key::S || key->code == sf::Keyboard::Key::Down) {
                        menuIndex_ = (menuIndex_ + 1) % 6;
                        audio_.play(Sfx::Swap, 34.f);
                    } else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                        activateMenuItem(menuIndex_);
                    } else if (key->code == sf::Keyboard::Key::N && hasCheckpoint_) {
                        saveData_ = SaveData{};
                        hasCheckpoint_ = false;
                        writeSaveFile(saveData_);
                        startNewRun(false, false);
                        audio_.play(Sfx::Stairs, 60.f, 1.0f);
                    }
                } else if (mode_ == GameMode::Playing) {
                    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::P) {
                        mode_ = GameMode::Paused;
                    } else if (key->code == sf::Keyboard::Key::B) {
                        mode_ = GameMode::Shop;
                        audio_.play(Sfx::Swap, 46.f);
                    } else if (key->code == sf::Keyboard::Key::Tab) {
                        cycleGun();
                    } else if (key->code == sf::Keyboard::Key::Num1) {
                        equipGun(0);
                    } else if (key->code == sf::Keyboard::Key::Num2) {
                        equipGun(1);
                    } else if (key->code == sf::Keyboard::Key::Num3) {
                        equipGun(2);
                    } else if (key->code == sf::Keyboard::Key::Num4) {
                        equipGun(3);
                    } else if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::J) {
                        if (net_.role == NetRole::Client) pendingTouch_.fire = true;
                        else tryGunShot();
                    } else if (key->code == sf::Keyboard::Key::K || key->code == sf::Keyboard::Key::X) {
                        if (net_.role == NetRole::Client) pendingTouch_.knife = true;
                        else tryKnifeStab();
                    } else if (key->code == sf::Keyboard::Key::LShift || key->code == sf::Keyboard::Key::RShift) {
                        if (net_.role == NetRole::Client) pendingTouch_.dash = true;
                        else tryDash();
                    } else if (key->code == sf::Keyboard::Key::Q) {
                        if (net_.role == NetRole::Client) pendingTouch_.potion = true;
                        else usePotion();
                    } else if (key->code == sf::Keyboard::Key::E) {
                        if (net_.role == NetRole::Client) pendingTouch_.interact = true;
                        else tryInteract();
                    } else if (key->code == sf::Keyboard::Key::F) {
                        tryEmberNova();
                    } else if (key->code == sf::Keyboard::Key::G) {
                        if (net_.role == NetRole::Client) pendingTouch_.bomb = true;
                        else tryThrowBomb();
                    } else if (key->code == sf::Keyboard::Key::R) {
                        if (net_.role == NetRole::Client) pendingTouch_.reload = true;
                        else tryReload();
                    } else if (key->code == sf::Keyboard::Key::V) {
                        toggleWeaponMode();
                    }
                } else if (mode_ == GameMode::Shop) {
                    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::B) {
                        mode_ = GameMode::Playing;
                    } else if (key->code == sf::Keyboard::Key::Num1) handleShopBuy(0);
                    else if (key->code == sf::Keyboard::Key::Num2) handleShopBuy(1);
                    else if (key->code == sf::Keyboard::Key::Num3) handleShopBuy(2);
                    else if (key->code == sf::Keyboard::Key::Num4) handleShopBuy(3);
                    else if (key->code == sf::Keyboard::Key::Num5) handleShopBuy(21);
                    else if (key->code == sf::Keyboard::Key::Num6) handleShopBuy(22);
                    else if (key->code == sf::Keyboard::Key::Num7) handleShopBuy(23);
                    else if (key->code == sf::Keyboard::Key::Num8) handleShopBuy(24);
                    else if (key->code == sf::Keyboard::Key::Num9) handleShopBuy(4);
                    else if (key->code == sf::Keyboard::Key::Num0) handleShopBuy(5);
                    else if (key->code == sf::Keyboard::Key::Hyphen) handleShopBuy(6);
                } else if (mode_ == GameMode::Paused) {
                    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::P) {
                        mode_ = GameMode::Playing;
                    } else if (key->code == sf::Keyboard::Key::R) {
                        requestCoopRestart();
                    } else if (key->code == sf::Keyboard::Key::Backspace || key->code == sf::Keyboard::Key::Q) {
                        goToMainMenu();
                    }
                } else if (mode_ == GameMode::LevelUp) {
                    if (key->code == sf::Keyboard::Key::Num1) pickUpgrade(0);
                    else if (key->code == sf::Keyboard::Key::Num2) pickUpgrade(1);
                    else if (key->code == sf::Keyboard::Key::Num3) pickUpgrade(2);
                } else if (mode_ == GameMode::GameOver) {
                    if (key->code == sf::Keyboard::Key::R || key->code == sf::Keyboard::Key::Enter ||
                        key->code == sf::Keyboard::Key::Space) {
                        requestCoopRestart();
                    } else if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Backspace) {
                        goToMainMenu();
                    }
                }
            } else if (const auto* tb = event->getIf<sf::Event::TouchBegan>()) {
                const sf::Vector2f mp = window_.mapPixelToCoords(tb->position, uiView_);
                if (mode_ == GameMode::Title) {
                    handleTitleClick(mp);
                } else if (mode_ == GameMode::Playing) {
                    if (hudPauseRect_.contains(mp)) {
                        mode_ = GameMode::Paused;
                        audio_.play(Sfx::Swap, 48.f);
                    } else {
                        touch_.handleTouchBegin(tb->finger, mp, pendingTouch_);
                    }
                } else if (mode_ == GameMode::TouchLayout) {
                    if (!handleLayoutClick(mp)) touch_.beginEditDrag(mp);
                } else if (mode_ == GameMode::Paused) {
                    for (std::size_t i = 0; i < pauseBtnRects_.size(); ++i) {
                        if (pauseBtnRects_[i].contains(mp)) { activatePauseItem(static_cast<int>(i)); break; }
                    }
                } else if (mode_ == GameMode::LevelUp) {
                    for (std::size_t i = 0; i < upgradeCardRects_.size(); ++i) {
                        if (upgradeCardRects_[i].contains(mp)) { pickUpgrade(static_cast<int>(i)); break; }
                    }
                } else if (mode_ == GameMode::Shop) {
                    bool hit = false;
                    for (std::size_t i = 0; i < shopCardRects_.size(); ++i) {
                        if (shopCardRects_[i].contains(mp)) { handleShopBuy(shopCardToAction(i)); hit = true; break; }
                    }
                    if (!hit) mode_ = GameMode::Playing;
                } else if (mode_ == GameMode::GameOver) {
                    requestCoopRestart();
                }
            } else if (const auto* tm = event->getIf<sf::Event::TouchMoved>()) {
                const sf::Vector2f mp = window_.mapPixelToCoords(tm->position, uiView_);
                if (mode_ == GameMode::TouchLayout) touch_.moveEditDrag(mp);
                else touch_.handleTouchMove(tm->finger, mp);
            } else if (const auto* te = event->getIf<sf::Event::TouchEnded>()) {
                if (mode_ == GameMode::TouchLayout) touch_.endEditDrag();
                else touch_.handleTouchEnd(te->finger);
            } else if (const auto* mm = event->getIf<sf::Event::MouseMoved>()) {
                if (mode_ == GameMode::TouchLayout && mouseLayoutDrag_) {
                    touch_.moveEditDrag(window_.mapPixelToCoords(mm->position, uiView_));
                }
            } else if (const auto* mr = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mr->button == sf::Mouse::Button::Left && mouseLayoutDrag_) {
                    mouseLayoutDrag_ = false;
                    touch_.endEditDrag();
                }
            } else if (const auto* mw = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (mode_ == GameMode::Playing && std::abs(mw->delta) > 0.01f) {
                    toggleWeaponMode();
                }
            } else if (const auto* mb = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mode_ == GameMode::TouchLayout && mb->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f mp = window_.mapPixelToCoords(mb->position, uiView_);
                    if (!handleLayoutClick(mp)) {
                        mouseLayoutDrag_ = touch_.beginEditDrag(mp);
                    }
                } else if (mode_ == GameMode::Title && mb->button == sf::Mouse::Button::Left) {
                    handleTitleClick(window_.mapPixelToCoords(mb->position, uiView_));
                } else if (mode_ == GameMode::Playing && mb->button == sf::Mouse::Button::Left &&
                           hudPauseRect_.contains(window_.mapPixelToCoords(mb->position, uiView_))) {
                    mode_ = GameMode::Paused;
                    audio_.play(Sfx::Swap, 48.f);
                } else if (mode_ == GameMode::Playing) {
                    if (mb->button == sf::Mouse::Button::Left) {
                        if (localOp().holdingSword) {
                            if (net_.role == NetRole::Client) pendingTouch_.knife = true;
                            else tryKnifeStab();
                        } else {
                            if (net_.role == NetRole::Client) pendingTouch_.fire = true;
                            else tryGunShot();
                        }
                    } else if (mb->button == sf::Mouse::Button::Right) {
                        if (net_.role == NetRole::Client) pendingTouch_.knife = true;
                        else tryKnifeStab();
                    }
                } else if (mode_ == GameMode::Paused && mb->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f mp = window_.mapPixelToCoords(mb->position, uiView_);
                    for (std::size_t i = 0; i < pauseBtnRects_.size(); ++i) {
                        if (pauseBtnRects_[i].contains(mp)) { activatePauseItem(static_cast<int>(i)); break; }
                    }
                } else if (mode_ == GameMode::LevelUp && mb->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f mp = window_.mapPixelToCoords(mb->position, uiView_);
                    for (std::size_t i = 0; i < upgradeCardRects_.size(); ++i) {
                        if (upgradeCardRects_[i].contains(mp)) {
                            pickUpgrade(static_cast<int>(i));
                            break;
                        }
                    }
                } else if (mode_ == GameMode::Shop && mb->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f mp = window_.mapPixelToCoords(mb->position, uiView_);
                    for (std::size_t i = 0; i < shopCardRects_.size(); ++i) {
                        if (shopCardRects_[i].contains(mp)) {
                            handleShopBuy(shopCardToAction(i));
                            break;
                        }
                    }
                } else if (mode_ == GameMode::GameOver && mb->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f mp = window_.mapPixelToCoords(mb->position, uiView_);
                    if (gameOverOkRect_.contains(mp)) requestCoopRestart();
                }
            }
        }
    }

    void fixedUpdate(float dt) {
        if (floorBannerTimer_ > 0.f) floorBannerTimer_ -= dt;
        if (damageVignette_ > 0.f) damageVignette_ = std::max(0.f, damageVignette_ - dt * 2.4f);
        player_.fury = std::min(100.f, player_.fury + dt * 2.2f);

        updatePlayer(dt);
        bool stairsHit = false;
        if (net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s) && !remoteAt(s).downed) {
                    applyRemoteInputToSlot(s, dt);
                    if (dungeon_.stairsUnlocked && distSq(remoteAt(s).pos, dungeon_.stairsWorld) < 22.f * 22.f) {
                        stairsHit = true;
                    }
                }
            }
        }
        if (stairsHit) loadFloor(floor_ + 1, true);
        updateEnemies(dt);
        updateProjectiles(dt);
        updateBombs(dt);
        updatePickups(dt);
        updateVisualsOnly(dt);

        if (player_.downed && net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s) && !remoteAt(s).downed) {
                    camPos_ += (remoteAt(s).pos - camPos_) * std::min(1.f, dt * 8.5f);
                    break;
                }
            }
        } else {
            const sf::Vector2f lookAhead = player_.aimDir * 20.f;
            camPos_ += (player_.pos + lookAhead - camPos_) * std::min(1.f, dt * 8.5f);
        }
    }

    void updateVisualsOnly(float dt) {
        shakePower_ = std::max(0.f, shakePower_ - dt * 28.f);
        reticlePulse_ = std::max(0.f, reticlePulse_ - dt * 6.f);
        if (reconnectToastTimer_ > 0.f) reconnectToastTimer_ = std::max(0.f, reconnectToastTimer_ - dt);
        if (net_.role == NetRole::Client) {
            if (player_.reloadTimer > 0.f) player_.reloadTimer = std::max(0.f, player_.reloadTimer - dt);
            for (auto& rp : remotes_) {
                if (rp.reloadTimer > 0.f) rp.reloadTimer = std::max(0.f, rp.reloadTimer - dt);
            }
        }

        // Ambient floating dust / embers
        const sf::Vector2f vc = camPos_;
        for (auto& m : motes_) {
            m.pos += (m.vel + sf::Vector2f{std::sin(globalTime_ * 1.4f + m.phase) * 8.f, 0.f}) * dt;
            if (m.pos.x < vc.x - VIEW_W * 0.55f) m.pos.x = vc.x + VIEW_W * 0.55f;
            if (m.pos.x > vc.x + VIEW_W * 0.55f) m.pos.x = vc.x - VIEW_W * 0.55f;
            if (m.pos.y < vc.y - VIEW_H * 0.55f) m.pos.y = vc.y + VIEW_H * 0.55f;
            if (m.pos.y > vc.y + VIEW_H * 0.55f) m.pos.y = vc.y - VIEW_H * 0.55f;
        }

        // Torch sparks (lit torches only)
        for (const auto& t : dungeon_.torches) {
            if (t.lit && distSq(t.pos, vc) < 520.f * 520.f && rng_.chance(dt * 3.8f)) {
                spawnParticle(t.pos + sf::Vector2f{rng_.rangeFloat(-3.f, 3.f), -6.f},
                              {rng_.rangeFloat(-12.f, 12.f), rng_.rangeFloat(-36.f, -18.f)},
                              rng_.rangeFloat(1.8f, 2.8f), rng_.rangeFloat(0.45f, 0.85f), t.color, true);
            }
        }

        for (auto it = soundRipples_.begin(); it != soundRipples_.end();) {
            it->life -= dt;
            const float u = 1.f - (it->life / it->maxLife);
            it->radius = it->maxRadius * u;
            if (it->life <= 0.f) it = soundRipples_.erase(it);
            else ++it;
        }

        for (auto it = particles_.begin(); it != particles_.end();) {
            it->life -= dt;
            it->pos += it->vel * dt;
            it->vel *= std::pow(0.08f, dt);
            if (it->life <= 0.f) it = particles_.erase(it);
            else ++it;
        }
        // Spinning ejected brass shell casings on floorboards
        for (auto it = shells_.begin(); it != shells_.end();) {
            it->life -= dt;
            it->pos += it->vel * dt;
            it->vel *= std::pow(0.02f, dt);
            it->angle += it->spin * dt;
            it->spin *= std::pow(0.04f, dt);
            if (it->life <= 0.f) it = shells_.erase(it);
            else ++it;
        }
        // Keep remote projectiles gliding smoothly at full 60/120 FPS between snapshots!
        if (net_.role == NetRole::Client) {
            for (auto& pr : projectiles_) {
                pr.pos += pr.vel * dt;
            }
        }
        for (auto it = slashes_.begin(); it != slashes_.end();) {
            it->life -= dt;
            if (it->life <= 0.f) it = slashes_.erase(it);
            else ++it;
        }
        for (auto it = bolts_.begin(); it != bolts_.end();) {
            it->life -= dt;
            if (it->life <= 0.f) it = bolts_.erase(it);
            else ++it;
        }
        for (auto it = afterImages_.begin(); it != afterImages_.end();) {
            it->life -= dt;
            if (it->life <= 0.f) it = afterImages_.erase(it);
            else ++it;
        }
        for (auto it = floats_.begin(); it != floats_.end();) {
            it->life -= dt;
            it->pos += it->vel * dt;
            it->vel.y += 45.f * dt;
            if (it->life <= 0.f) it = floats_.erase(it);
            else ++it;
        }
        for (auto it = shockwaves_.begin(); it != shockwaves_.end();) {
            it->life -= dt;
            const float u = 1.f - (it->life / it->maxLife);
            it->radius = it->maxRadius * u;
            if (it->life <= 0.f) it = shockwaves_.erase(it);
            else ++it;
        }
    }

    void updatePlayer(float dt) {
        player_.animTime += dt;
        player_.displayHp += (static_cast<float>(player_.hp) - player_.displayHp) * std::min(1.f, dt * 6.f);

        if (player_.attackCooldown > 0.f) player_.attackCooldown -= dt;
        if (player_.gunCooldown > 0.f) player_.gunCooldown -= dt;
        if (player_.bombCooldown > 0.f) player_.bombCooldown -= dt;
        if (player_.knifeCooldown > 0.f) player_.knifeCooldown -= dt;
        if (player_.muzzleFlash > 0.f) player_.muzzleFlash = std::max(0.f, player_.muzzleFlash - dt * 10.f);
        if (player_.recoilKick > 0.f) player_.recoilKick = std::max(0.f, player_.recoilKick - dt * 28.f);
        if (player_.dashCooldown > 0.f) player_.dashCooldown -= dt;
        if (player_.invulnTimer > 0.f) player_.invulnTimer -= dt;
        if (player_.reloadTimer > 0.f) {
            player_.reloadTimer -= dt;
            if (player_.reloadTimer <= 0.f) {
                player_.reloadTimer = 0.f;
                const auto gi = static_cast<std::size_t>(player_.currentGun);
                const GunDef gun = getGuns()[gi];
                const int need = gun.maxMag - player_.gunAmmo[gi];
                const int take = std::min(need, player_.gunReserve[gi]);
                if (take > 0) {
                    player_.gunAmmo[gi] += take;
                    player_.gunReserve[gi] -= take;
                    player_.ammo = player_.gunAmmo[gi];
                    player_.reserveAmmo = player_.gunReserve[gi];
                    audio_.play(Sfx::Ammo, 62.f, 1.24f);
                    addFloat("QUIVER READY!", player_.pos + sf::Vector2f{0.f, -24.f}, {118, 255, 214}, 13);
                }
            }
        }
        if (player_.downed) {
            pendingTouch_ = InputState{};
            return;
        }

        // Dispatch any queued touch actions through the exact same handlers as desktop
        if (pendingTouch_.fire) { tryGunShot(); pendingTouch_.fire = false; }
        if (pendingTouch_.knife) { tryKnifeStab(); pendingTouch_.knife = false; }
        if (pendingTouch_.bomb) { tryThrowBomb(); pendingTouch_.bomb = false; }
        if (pendingTouch_.dash) { tryDash(); pendingTouch_.dash = false; }
        if (pendingTouch_.interact) { tryInteract(); pendingTouch_.interact = false; }
        if (pendingTouch_.potion) { usePotion(); pendingTouch_.potion = false; }
        if (pendingTouch_.swapGun) { cycleGun(); pendingTouch_.swapGun = false; }
        if (pendingTouch_.reload) { tryReload(); pendingTouch_.reload = false; }
        if (pendingTouch_.shop) { mode_ = GameMode::Shop; pendingTouch_.shop = false; }

        player_.sneaking = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C) ||
                           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                           touch_.isSneaking();

        // Compute shadow/light exposure from nearby lit torches
        float expVal = player_.sneaking ? 0.14f : 0.30f;
        for (const auto& t : dungeon_.torches) {
            if (!t.lit) continue;
            const float d = length(player_.pos - t.pos);
            if (d < 135.f) {
                const float contrib = (1.f - d / 135.f) * (player_.sneaking ? 0.65f : 0.88f);
                expVal = std::max(expVal, contrib);
            }
        }
        player_.lightExposure += (std::clamp(expVal, 0.f, 1.f) - player_.lightExposure) * std::min(1.f, dt * 8.f);
        if (player_.comboWindow > 0.f) {
            player_.comboWindow -= dt;
            if (player_.comboWindow <= 0.f) player_.comboStep = 0;
        }
        if (player_.comboHitTimer > 0.f) {
            player_.comboHitTimer -= dt;
            if (player_.comboHitTimer <= 0.f) player_.comboHits = 0;
        }

        const sf::Vector2i mousePx = sf::Mouse::getPosition(window_);
        if (mousePx.x >= 0 && mousePx.y >= 0 &&
            mousePx.x < static_cast<int>(window_.getSize().x) &&
            mousePx.y < static_cast<int>(window_.getSize().y)) {
            const sf::Vector2f mouseWorld = window_.mapPixelToCoords(mousePx, worldView_);
            const sf::Vector2f d = mouseWorld - player_.pos;
            if (length(d) > 8.f) {
                player_.aimDir = normalize(d);
                player_.facingLeft = player_.aimDir.x < -0.1f;
            }
        }

        // Semi-auto gun: no auto-waste while holding LMB!
        sf::Vector2f move{0.f, 0.f};
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) move.y -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) move.y += 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) move.x -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) move.x += 1.f;
        const sf::Vector2f touchMove = touch_.moveVector();
        if (length(touchMove) > 0.1f) move += touchMove;
        move = normalize(move);
        if (TouchControls::enabled() && touch_.hasAim()) {
            player_.aimDir = touch_.aimVector();
            player_.facingLeft = player_.aimDir.x < -0.1f;
            if (touch_.wantsFire()) tryGunShot();
        } else if (TouchControls::enabled() && length(touchMove) > 0.15f) {
            player_.aimDir = normalize(touchMove);
            player_.facingLeft = player_.aimDir.x < -0.1f;
        }

        if (player_.hurtTimer > 0.f) {
            player_.hurtTimer -= dt;
            player_.state = EntityState::Hurt;
            dungeon_.moveAndCollide(player_.pos, player_.halfSize, player_.vel * dt);
            player_.vel *= std::pow(0.01f, dt);
        } else if (player_.dashTimer > 0.f) {
            player_.dashTimer -= dt;
            player_.state = EntityState::Walk;
            dungeon_.moveAndCollide(player_.pos, player_.halfSize, player_.dashDir * (player_.moveSpeed * 2.85f) * dt);
            afterImages_.push_back({player_.pos, player_.facingLeft, 0.18f, 0.18f});
        } else if (player_.attackTimer > 0.f) {
            player_.attackTimer -= dt;
            player_.state = EntityState::Attack;
            dungeon_.moveAndCollide(player_.pos, player_.halfSize, move * (player_.moveSpeed * 0.45f) * dt);
        } else {
            float spd = player_.sneaking ? player_.moveSpeed * 0.56f : player_.moveSpeed;
            if (player_.carryingBody) spd *= 0.72f;
            player_.vel = move * spd;
            dungeon_.moveAndCollide(player_.pos, player_.halfSize, player_.vel * dt);
            player_.state = (length(move) > 0.1f) ? EntityState::Walk : EntityState::Idle;
            if (!player_.sneaking && length(move) > 0.1f && rng_.chance(dt * 9.f)) {
                spawnParticle(player_.pos + sf::Vector2f{0.f, 9.f},
                              -move * 18.f + sf::Vector2f{rng_.rangeFloat(-10.f, 10.f), -8.f},
                              3.f, 0.28f, {160, 152, 138, 150}, false);
            }
            // Subtle footstep noise when running near unaware enemies
            if (!player_.sneaking && length(move) > 0.1f && rng_.chance(dt * 2.1f)) {
                emitSound(player_.pos, 96.f, false, {178, 198, 224});
            }
        }

        dungeon_.updateExplored(player_.pos, 6);
        if (net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s)) dungeon_.updateExplored(remoteAt(s).pos, 6);
            }
        }

        if (player_.hasKey && !dungeon_.stairsUnlocked) {
            dungeon_.unlockStairs();
            addFloat("STAIRS UNLOCKED!", player_.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 96}, 16);
        }
        if (dungeon_.stairsUnlocked && distSq(player_.pos, dungeon_.stairsWorld) < 20.f * 20.f) {
            loadFloor(floor_ + 1, true);
        }
    }

    void raiseManorAlarm(const sf::Vector2f& pos, const std::string& reason) {
        hauntAlert_ = std::min(5, hauntAlert_ + 1);
        if (hauntAlert_ == 3) {
            audio_.play(Sfx::AlarmBell, 82.f, 0.92f);
            addFloat("MANOR LOCKDOWN!", player_.pos + sf::Vector2f{0.f, -34.f}, {255, 62, 62}, 20);
            shakePower_ = std::max(shakePower_, 9.f);
        } else {
            audio_.play(Sfx::Alert, 52.f, rng_.rangeFloat(0.9f, 1.05f));
            addFloat(reason, pos + sf::Vector2f{0.f, -24.f}, {255, 92, 68}, 15);
        }
    }

    static bool isBehindEnemy(const sf::Vector2f& attackerPos, const Enemy& e) {
        const sf::Vector2f eFwd{std::cos(e.facingAngle), std::sin(e.facingAngle)};
        const sf::Vector2f eToAtk = normalize(attackerPos - e.pos);
        // Dot < -0.18 means attacker is behind the enemy's back!
        return (eFwd.x * eToAtk.x + eFwd.y * eToAtk.y) < -0.18f;
    }

    void equipGunFor(Player& target, int idx, bool isPartner) {
        if (idx < 0 || idx >= 4) return;
        const auto ui = static_cast<std::size_t>(idx);
        if (!target.gunUnlocked[ui]) return;
        if (target.currentGun == idx) return;
        if (isPartner) {
            const auto oldGi = static_cast<std::size_t>(std::clamp(target.currentGun, 0, 3));
            target.gunAmmo[oldGi] = target.ammo;
            target.gunReserve[oldGi] = target.reserveAmmo;
        }
        target.currentGun = idx;
        target.reloadTimer = 0.f;
        target.ammo = target.gunAmmo[ui];
        target.reserveAmmo = target.gunReserve[ui];
        target.maxAmmo = getGuns()[ui].maxMag;
        audio_.play(Sfx::Swap, 48.f);
        addFloat(getGuns()[ui].name, target.pos + sf::Vector2f{0.f, -24.f}, {168, 224, 255}, 13);
    }

    void equipGun(int idx) {
        if (net_.role == NetRole::Client) {
            net_.sendShopAction(static_cast<std::uint8_t>(10 + std::clamp(idx, 0, 3)));
            audio_.play(Sfx::Swap, 48.f, 1.f, false);
            return;
        }
        equipGunFor(player_, idx, false);
    }

    void cycleSwordFor(Player& target, bool isPartner) {
        for (int off = 1; off <= 5; ++off) {
            const int idx = (target.currentSword + off) % 5;
            if (target.swordUnlocked[static_cast<std::size_t>(idx)]) {
                target.currentSword = idx;
                target.holdingSword = true; // Draw the newly selected elemental sword visibly!
                const auto sw = getSwords()[static_cast<std::size_t>(idx)];
                audio_.play(Sfx::Swap, 52.f, 1.18f);
                addFloat((isPartner ? "P2 " : "") + sw.name,
                         target.pos + sf::Vector2f{0.f, -28.f}, sw.arcColor, 14);
                return;
            }
        }
    }

    void cycleSword() {
        if (net_.role == NetRole::Client) {
            Player& me = localOp();
            for (int off = 1; off <= 5; ++off) {
                const int idx = (me.currentSword + off) % 5;
                if (me.swordUnlocked[static_cast<std::size_t>(idx)]) {
                    me.currentSword = idx;
                    me.holdingSword = true;
                    const auto sw = getSwords()[static_cast<std::size_t>(idx)];
                    addFloat(sw.name, me.pos + sf::Vector2f{0.f, -28.f}, sw.arcColor, 14);
                    break;
                }
            }
            net_.sendShopAction(25);
            audio_.play(Sfx::Swap, 52.f, 1.18f, false);
            return;
        }
        cycleSwordFor(player_, false);
    }

    void tryReload() {
        // Arrows require NO reloading — [R] / SWD+ cycles unlocked Elemental/Magic Swords!
        cycleSword();
    }

    void cycleGunFor(Player& target, bool isPartner) {
        for (int off = 1; off <= 4; ++off) {
            const int idx = (target.currentGun + off) % 4;
            if (target.gunUnlocked[static_cast<std::size_t>(idx)]) {
                target.holdingSword = false; // Show newly equipped bow in hero's hands!
                equipGunFor(target, idx, isPartner);
                return;
            }
        }
    }

    void cycleGun() {
        if (net_.role == NetRole::Client) {
            net_.sendShopAction(14);
            audio_.play(Sfx::Swap, 48.f, 1.f, false);
            return;
        }
        cycleGunFor(player_, false);
    }

    void applyShopAction(Player& buyer, int idx, bool isPartner) {
        const auto guns = getGuns();
        if (idx >= 10 && idx < 14) {
            equipGunFor(buyer, idx - 10, isPartner);
            return;
        }
        if (idx == 14) {
            cycleGunFor(buyer, isPartner);
            return;
        }
        if (idx == 25) {
            cycleSwordFor(buyer, isPartner);
            return;
        }
        if (idx >= 20 && idx < 25) {
            const int sid = idx - 20;
            const auto ui = static_cast<std::size_t>(sid);
            const auto swords = getSwords();
            if (buyer.swordUnlocked[ui]) {
                buyer.currentSword = sid;
                audio_.play(Sfx::Swap, 52.f, 1.18f);
                addFloat((isPartner ? "P2 EQUIPPED " : "EQUIPPED ") + swords[ui].name,
                         buyer.pos + sf::Vector2f{0.f, -26.f}, swords[ui].arcColor, 14);
                return;
            }
            if (buyer.gold >= swords[ui].price) {
                buyer.gold -= swords[ui].price;
                buyer.swordUnlocked[ui] = true;
                buyer.currentSword = sid;
                audio_.play(Sfx::Buy, 70.f, 1.08f);
                spawnBurst(buyer.pos, swords[ui].arcColor, 18, 120.f, true);
                addFloat((isPartner ? "P2 FORGED " : "FORGED ") + swords[ui].name + "!",
                         buyer.pos + sf::Vector2f{0.f, -28.f}, swords[ui].arcColor, 15);
            } else {
                audio_.play(Sfx::EmptyClick, 56.f);
            }
            return;
        }
        if (idx >= 0 && idx < 4) {
            const auto ui = static_cast<std::size_t>(idx);
            if (buyer.gunUnlocked[ui]) {
                equipGunFor(buyer, idx, isPartner);
                return;
            }
            if (buyer.gold >= guns[ui].price) {
                buyer.gold -= guns[ui].price;
                buyer.gunUnlocked[ui] = true;
                buyer.gunAmmo[ui] = guns[ui].maxMag;
                buyer.gunReserve[ui] = std::max(buyer.gunReserve[ui], guns[ui].maxMag * 2);
                equipGunFor(buyer, idx, isPartner);
                audio_.play(Sfx::Buy, 68.f);
                addFloat((isPartner ? "P2 UNLOCKED " : "UNLOCKED ") + guns[ui].name + "!",
                         buyer.pos + sf::Vector2f{0.f, -28.f}, {255, 224, 96}, 15);
            } else {
                audio_.play(Sfx::EmptyClick, 56.f);
            }
        } else if (idx == 4) {
            if (buyer.gold >= 20) {
                buyer.gold -= 20;
                const auto gi = static_cast<std::size_t>(std::clamp(buyer.currentGun, 0, 3));
                buyer.gunAmmo[gi] = guns[gi].maxMag;
                buyer.gunReserve[gi] = std::min(guns[gi].maxReserve, buyer.gunReserve[gi] + guns[gi].maxMag * 2);
                buyer.ammo = guns[gi].maxMag;
                buyer.reserveAmmo = buyer.gunReserve[gi];
                buyer.reloadTimer = 0.f;
                audio_.play(Sfx::Buy, 64.f);
                addFloat(isPartner ? "P2 QUIVER REFILLED" : "QUIVER REFILLED",
                         buyer.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 128}, 14);
            } else {
                audio_.play(Sfx::EmptyClick, 56.f);
            }
        } else if (idx == 5) {
            if (buyer.gold >= 30) {
                buyer.gold -= 30;
                buyer.potions += 1;
                audio_.play(Sfx::Buy, 64.f);
                addFloat(isPartner ? "P2 +1 TONIC" : "+1 TONIC",
                         buyer.pos + sf::Vector2f{0.f, -24.f}, {126, 255, 198}, 14);
            } else {
                audio_.play(Sfx::EmptyClick, 56.f);
            }
        } else if (idx == 6) {
            if (buyer.gold >= 35 && buyer.bombs < buyer.maxBombs) {
                buyer.gold -= 35;
                buyer.bombs += 1;
                audio_.play(Sfx::Buy, 64.f);
                addFloat(isPartner ? "P2 +1 FRAG BOMB" : "+1 FRAG BOMB",
                         buyer.pos + sf::Vector2f{0.f, -24.f}, {255, 148, 72}, 14);
            } else {
                audio_.play(Sfx::EmptyClick, 56.f);
            }
        }
    }

    void handleShopBuy(int idx) {
        if (net_.role == NetRole::Client) {
            net_.sendShopAction(static_cast<std::uint8_t>(std::clamp(idx, 0, 25)));
            return;
        }
        applyShopAction(player_, idx, false);
    }

    void tryThrowBomb() {
        if (player_.carryingBody || player_.bombCooldown > 0.f) return;
        if (player_.bombs <= 0) {
            audio_.play(Sfx::EmptyClick, 52.f);
            addFloat("NO BOMBS [B]", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 168, 128}, 13);
            return;
        }
        player_.bombs -= 1;
        player_.bombCooldown = 0.55f;
        bombs_.push_back({player_.pos + player_.aimDir * 12.f, player_.aimDir * 245.f, 1.65f, 1.65f, 0.36f});
        audio_.play(Sfx::BombThrow, 62.f, rng_.rangeFloat(0.92f, 1.08f));
        addFloat("BOMB ARMED!", player_.pos + sf::Vector2f{0.f, -24.f}, {255, 148, 68}, 13);
    }

    void detonateBomb(const sf::Vector2f& pos) {
        constexpr float blastR = 122.f;
        audio_.play(Sfx::BombBlast, 90.f, rng_.rangeFloat(0.94f, 1.06f));
        shakePower_ = std::max(shakePower_, 16.f);
        hitstopTimer_ = std::max(hitstopTimer_, 0.06f);
        shockwaves_.push_back({pos, 8.f, blastR, 0.42f, 0.42f, {255, 142, 42}});
        shockwaves_.push_back({pos, 4.f, blastR * 0.65f, 0.28f, 0.28f, {255, 240, 148}});
        dungeon_.addDecal(pos, 46.f, {12, 10, 12, 155}, 1, 0.f);
        spawnBurst(pos, {255, 158, 48}, 38, 250.f, true);
        spawnBurst(pos, {96, 92, 102, 190}, 18, 125.f, false);
        emitSound(pos, 290.f, true, {255, 118, 52});

        // Extinguish ALL nearby lamps from the shockwave!
        for (auto& t : dungeon_.torches) {
            if (t.lit && distSq(t.pos, pos) <= (blastR + 30.f) * (blastR + 30.f)) {
                t.lit = false;
            }
        }

        // Shatter nearby crates
        for (auto& c : dungeon_.crates) {
            if (!c.broken && distSq(c.pos, pos) <= blastR * blastR) {
                breakCrate(c);
            }
        }

        // Blast enemies (huge damage, massive knockback!)
        const int blastDmg = static_cast<int>(player_.attack * 4.2f);
        for (auto it = enemies_.begin(); it != enemies_.end();) {
            Enemy& e = **it;
            const sf::Vector2f toE = e.pos - pos;
            const float d = length(toE);
            if (d <= blastR + e.halfSize.x) {
                const float fall = 1.f - 0.45f * (d / blastR);
                const int dmg = std::max(1, static_cast<int>(blastDmg * fall));
                e.hp -= dmg;
                e.flashTimer = 0.20f;
                e.hurtTimer = e.kind == EnemyKind::Warden ? 0.14f : 0.34f;
                e.state = EntityState::Hurt;
                e.vel = normalize(toE) * (e.kind == EnemyKind::Warden ? 180.f : 320.f);
                addFloat("BOOM " + std::to_string(dmg), e.pos + sf::Vector2f{0.f, -20.f}, {255, 196, 68}, 18);
                if (e.hp <= 0) {
                    onEnemyKilled(e);
                    it = enemies_.erase(it);
                    continue;
                }
            }
            ++it;
        }

        // Careful: hurts player or partner if standing too close!
        const float pd = length(player_.pos - pos);
        if (pd < blastR * 0.72f) damagePlayer(24, pos);
        if (net_.role == NetRole::Host) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s) && length(remoteAt(s).pos - pos) < blastR * 0.72f) {
                    damageRemote(s, 24, pos);
                }
            }
        }
    }

    void updateBombs(float dt) {
        for (auto it = bombs_.begin(); it != bombs_.end();) {
            it->fuse -= dt;
            it->tickTimer -= dt;
            if (dungeon_.moveAndCollide(it->pos, {6.f, 6.f}, it->vel * dt)) {
                it->vel *= -0.35f;
            }
            it->vel *= std::pow(0.03f, dt);

            if (it->tickTimer <= 0.f && it->fuse > 0.f) {
                it->tickTimer = std::max(0.08f, it->fuse * 0.26f);
                audio_.play(Sfx::BombTick, 46.f, 1.f + (1.f - it->fuse / it->maxFuse) * 0.65f);
            }
            if (it->fuse <= 0.f) {
                const sf::Vector2f bp = it->pos;
                it = bombs_.erase(it);
                detonateBomb(bp);
                continue;
            }
            ++it;
        }
    }

    void tryGunShot() {
        if (player_.carryingBody) {
            addFloat("DROP BODY [E]", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 198, 128}, 12);
            return;
        }
        if (player_.downed || player_.gunCooldown > 0.f || player_.hurtTimer > 0.f || player_.dashTimer > 0.f) return;
        player_.holdingSword = false; // Draw bow immediately when shooting!
        const auto gi = static_cast<std::size_t>(player_.currentGun);
        const GunDef gun = getGuns()[gi];
        // Continuous quiver draw — zero reload pause!
        player_.reloadTimer = 0.f;
        int totalArrows = player_.gunAmmo[gi] + player_.gunReserve[gi];
        if (totalArrows <= 0) {
            audio_.play(Sfx::EmptyClick, 58.f, rng_.rangeFloat(0.95f, 1.08f));
            addFloat("NO ARROWS! [B] QUIVER", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 168, 128}, 13);
            player_.gunCooldown = 0.25f;
            return;
        }
        totalArrows -= 1;
        player_.gunAmmo[gi] = std::min(gun.maxMag, totalArrows);
        player_.gunReserve[gi] = std::max(0, totalArrows - player_.gunAmmo[gi]);
        player_.ammo = player_.gunAmmo[gi];
        player_.reserveAmmo = player_.gunReserve[gi];
        player_.gunCooldown = gun.fireCd;
        player_.muzzleFlash = 1.f;
        player_.recoilKick = 4.5f;
        reticlePulse_ = (gun.arrowClass == 2 || gun.arrowClass == 3) ? 1.25f : 0.9f;
        shakePower_ = std::max(shakePower_, (gun.arrowClass == 3) ? 4.2f : 1.8f);

        const sf::Vector2f spawn = player_.pos + player_.aimDir * 14.f;
        const int baseDmg = std::max(1, static_cast<int>(player_.attack * gun.dmgMult));
        const float baseAng = std::atan2(player_.aimDir.y, player_.aimDir.x);
        const int pierce = (gun.arrowClass == 1) ? 2 : 0; // Broadhead pierces up to 2 foes!

        for (int p = 0; p < gun.pellets; ++p) {
            const float off = (gun.pellets > 1)
                ? (static_cast<float>(p) / static_cast<float>(gun.pellets - 1) - 0.5f) * gun.spread
                : rng_.rangeFloat(-gun.spread * 0.5f, gun.spread * 0.5f);
            const float a = baseAng + off;
            const sf::Vector2f dir{std::cos(a), std::sin(a)};
            projectiles_.push_back({spawn, dir * gun.speed, 3.8f, baseDmg, 1.8f, gun.tracerColor, true,
                                    spawn, gun.optRange, gun.maxRange, gun.arrowClass, pierce});
        }

        // Crisp bowstring release audio & class-tinted release spark/feather puff (no brass casings!)
        const float pitch = (gun.arrowClass == 0) ? 1.18f : (gun.arrowClass == 1 ? 0.96f : (gun.arrowClass == 2 ? 1.32f : 0.86f));
        audio_.play(Sfx::SilentShot, gun.arrowClass == 3 ? 68.f : 52.f, rng_.rangeFloat(pitch * 0.95f, pitch * 1.05f));
        spawnBurst(spawn, gun.tracerColor, (gun.arrowClass == 2 || gun.arrowClass == 3) ? 10 : 5, 92.f, true);
        emitSound(player_.pos, gun.noiseRadius, gun.arrowClass == 3, gun.tracerColor);
    }

    void tryKnifeStab() {
        if (player_.carryingBody) {
            addFloat("DROP BODY [E]", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 198, 128}, 12);
            return;
        }
        if (player_.knifeCooldown > 0.f || player_.dashTimer > 0.f || player_.hurtTimer > 0.f) return;
        const auto swi = static_cast<std::size_t>(std::clamp(player_.currentSword, 0, 4));
        const SwordDef sw = getSwords()[swi];
        const float reach = player_.knifeReach + sw.reachBonus;
        player_.holdingSword = true; // Draw sword visibly in hero's hands!
        player_.comboStep = (player_.comboStep + 1) % 2;
        player_.attackAngle = std::atan2(player_.aimDir.y, player_.aimDir.x);
        player_.attackTimer = 0.20f;
        player_.knifeCooldown = 0.30f;
        player_.state = EntityState::Attack;
        reticlePulse_ = 0.95f;

        slashes_.push_back({player_.pos, player_.attackAngle, 1.48f, reach * 0.92f,
                            0.15f, 0.15f, sw.arcColor, sw.effect != SwordEffect::None});

        auto applySwordMagic = [&](Enemy& e, bool isBack) {
            if (sw.effect == SwordEffect::Fire) {
                e.burnTimer = 3.5f;
                e.burnTick = 0.45f;
                spawnBurst(e.pos, {255, 138, 42}, 10, 120.f, true);
                addFloat("IGNITE!", e.pos + sf::Vector2f{0.f, -34.f}, {255, 162, 62}, 12);
            } else if (sw.effect == SwordEffect::Frost) {
                e.chillTimer = 3.6f;
                spawnBurst(e.pos, {126, 232, 255}, 12, 110.f, true);
                addFloat("CHILLED!", e.pos + sf::Vector2f{0.f, -34.f}, {132, 236, 255}, 12);
            } else if (sw.effect == SwordEffect::Lightning) {
                int chained = 0;
                const int arcDmg = std::max(6, static_cast<int>(player_.attack * sw.dmgMult * 0.65f));
                for (auto& other : enemies_) {
                    if (other.get() == &e || other->hp <= 0) continue;
                    if (distSq(other->pos, e.pos) <= 125.f * 125.f && chained < 2) {
                        other->hp -= arcDmg;
                        other->flashTimer = 0.16f;
                        other->alerted = true;
                        bolts_.push_back({e.pos, other->pos, 0.18f, 0.18f, {178, 232, 255}});
                        spawnBurst(other->pos, {196, 152, 255}, 8, 95.f, true);
                        addFloat("ZAP " + std::to_string(arcDmg), other->pos + sf::Vector2f{0.f, -20.f}, {196, 178, 255}, 12);
                        ++chained;
                    }
                }
            } else if (sw.effect == SwordEffect::Shadow) {
                const int leech = isBack ? 10 : 6;
                player_.hp = std::min(player_.maxHp, player_.hp + leech);
                spawnBurst(player_.pos, {246, 82, 178}, 8, 70.f, true);
                addFloat("+" + std::to_string(leech) + " HP", player_.pos + sf::Vector2f{0.f, -30.f}, {255, 132, 214}, 12);
            }
        };

        bool hitAny = false;
        for (auto it = enemies_.begin(); it != enemies_.end();) {
            Enemy& e = **it;
            const sf::Vector2f toE = e.pos - player_.pos;
            const float d = length(toE);
            if (d <= reach + e.halfSize.x) {
                const float ang = std::atan2(toE.y, toE.x);
                if (std::abs(clampAngleDiff(player_.attackAngle, ang)) <= 1.15f || d < 28.f) {
                    hitAny = true;
                    const bool fromBack = isBehindEnemy(player_.pos, e);

                    if (!fromBack) {
                        // Front sword slash works (scaled by sword dmgMult), alerts enemy!
                        const int frontDmg = std::max(1, static_cast<int>(player_.attack * sw.dmgMult) + rng_.rangeInt(-2, 2));
                        e.hp -= frontDmg;
                        e.flashTimer = 0.14f;
                        e.hurtTimer = e.kind == EnemyKind::Warden ? 0.06f : 0.18f;
                        e.state = EntityState::Hurt;
                        e.vel = normalize(toE) * 125.f;
                        e.alerted = true;
                        e.suspicion = 1.f;
                        e.facingAngle = std::atan2(-toE.y, -toE.x);
                        player_.fury = std::min(100.f, player_.fury + 9.f);
                        audio_.play(Sfx::Hit, 62.f, rng_.rangeFloat(0.95f, 1.12f));
                        spawnBurst((player_.pos + e.pos) * 0.5f, sw.arcColor, 10, 130.f, true);
                        addFloat(std::to_string(frontDmg), e.pos + sf::Vector2f{0.f, -20.f}, sw.arcColor, 14);
                        applySwordMagic(e, false);
                        shakePower_ = std::max(shakePower_, 3.8f);
                        if (e.hp <= 0) {
                            onEnemyKilled(e);
                            it = enemies_.erase(it);
                            continue;
                        }
                        break;
                    }

                    // Brutal BACKSTAB execution!
                    const bool isBoss = (e.kind == EnemyKind::Warden);
                    const int dmg = isBoss ? static_cast<int>(player_.attack * sw.dmgMult * sw.bossBackstabMult)
                                           : std::max(e.hp, static_cast<int>(player_.attack * sw.dmgMult * sw.backstabMult));
                    e.hp -= dmg;
                    e.flashTimer = 0.16f;
                    e.hurtTimer = isBoss ? 0.10f : 0.25f;
                    e.state = EntityState::Hurt;
                    e.vel = normalize(toE) * 165.f;

                    player_.comboHits += 1;
                    player_.comboHitTimer = 3.0f;
                    player_.fury = std::min(100.f, player_.fury + 24.f);
                    audio_.play(Sfx::Backstab, 86.f, rng_.rangeFloat(0.94f, 1.04f));
                    spawnBurst(e.pos, sw.arcColor, 22, 185.f, true);
                    addFloat(isBoss ? ("BACKSTAB " + std::to_string(dmg)) : "EXECUTED!",
                             e.pos + sf::Vector2f{0.f, -26.f}, sw.arcColor, 17);
                    applySwordMagic(e, true);
                    shakePower_ = std::max(shakePower_, 8.5f);
                    hitstopTimer_ = std::max(hitstopTimer_, 0.055f);

                    if (e.hp <= 0) {
                        player_.stealthKills += 1;
                        const auto gi = static_cast<std::size_t>(player_.currentGun);
                        if (rng_.chance(0.45f) && player_.gunAmmo[gi] < player_.maxAmmo) {
                            player_.gunAmmo[gi] += 1;
                            player_.ammo = player_.gunAmmo[gi];
                            addFloat("+1 ARROW", player_.pos + sf::Vector2f{0.f, -34.f}, {255, 224, 128}, 12);
                        }
                        onEnemyKilled(e);
                        it = enemies_.erase(it);
                        continue;
                    }
                    break;
                }
            }
            ++it;
        }
        // Clean up any enemies slain by Stormreaver chain lightning
        for (auto it = enemies_.begin(); it != enemies_.end();) {
            if ((*it)->hp <= 0) {
                onEnemyKilled(**it);
                it = enemies_.erase(it);
            } else {
                ++it;
            }
        }

        // Allow knifing wooden crates silently too!
        if (!hitAny) {
            for (auto& c : dungeon_.crates) {
                if (!c.broken && distSq(c.pos, player_.pos) < (player_.knifeReach + 10.f) * (player_.knifeReach + 10.f)) {
                    breakCrate(c);
                    hitAny = true;
                    break;
                }
            }
            if (!hitAny) audio_.play(Sfx::Swing, 38.f, 1.35f);
        }
    }

    void tryEmberNova() {
        if (player_.fury < 100.f) {
            addFloat("NOVA CHARGING", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 178, 110}, 13);
            return;
        }
        player_.fury = 0.f;
        constexpr float novaR = 128.f;
        audio_.play(Sfx::Nova, 82.f);
        emitSound(player_.pos, 260.f, true, {255, 168, 72});
        shakePower_ = std::max(shakePower_, 12.f);
        hitstopTimer_ = std::max(hitstopTimer_, 0.055f);
        shockwaves_.push_back({player_.pos, 8.f, novaR, 0.38f, 0.38f, {255, 132, 42}});
        shockwaves_.push_back({player_.pos, 4.f, novaR * 0.72f, 0.26f, 0.26f, {255, 232, 112}});
        dungeon_.addDecal(player_.pos, 44.f, {14, 10, 12, 105}, 1, 0.f);
        spawnBurst(player_.pos, {255, 162, 56}, 32, 240.f, true);
        addFloat("EMBER NOVA!", player_.pos + sf::Vector2f{0.f, -28.f}, {255, 214, 86}, 18);

        // Vaporize nearby enemy projectiles
        for (auto it = projectiles_.begin(); it != projectiles_.end();) {
            if (distSq(it->pos, player_.pos) <= novaR * novaR) {
                spawnBurst(it->pos, {255, 212, 92}, 6, 95.f, true);
                it = projectiles_.erase(it);
            } else {
                ++it;
            }
        }

        const int dmg = static_cast<int>(player_.attack * 2.4f);
        for (auto it = enemies_.begin(); it != enemies_.end();) {
            Enemy& e = **it;
            const sf::Vector2f toE = e.pos - player_.pos;
            if (length(toE) <= novaR + e.halfSize.x) {
                e.hp -= dmg;
                e.flashTimer = 0.18f;
                e.hurtTimer = e.kind == EnemyKind::Warden ? 0.12f : 0.28f;
                e.state = EntityState::Hurt;
                e.vel = normalize(toE) * (e.kind == EnemyKind::Warden ? 140.f : 310.f);
                addFloat("!" + std::to_string(dmg), e.pos + sf::Vector2f{0.f, -18.f}, {255, 186, 56}, 18);
                if (e.hp <= 0) {
                    onEnemyKilled(e);
                    it = enemies_.erase(it);
                    continue;
                }
            }
            ++it;
        }

        for (auto& c : dungeon_.crates) {
            if (!c.broken && distSq(c.pos, player_.pos) <= novaR * novaR) {
                breakCrate(c);
            }
        }
    }

    void breakCrate(Crate& c) {
        c.broken = true;
        audio_.play(Sfx::Crate, 58.f, rng_.rangeFloat(0.9f, 1.15f));
        emitSound(c.pos, 150.f, true, {214, 178, 128});
        spawnBurst(c.pos, {168, 116, 62}, 10, 125.f, false);
        for (int i = 0; i < 3; ++i) {
            dungeon_.addDecal(c.pos + sf::Vector2f{rng_.rangeFloat(-8.f, 8.f), rng_.rangeFloat(-6.f, 6.f)},
                              rng_.rangeFloat(4.f, 7.f), {112, 74, 42, 180}, 2, rng_.rangeFloat(0.f, 180.f));
        }
        if (rng_.chance(0.42f)) spawnPickup(PickupKind::Gold, c.pos, rng_.rangeInt(4, 10));
        if (rng_.chance(0.16f)) spawnPickup(PickupKind::Potion, c.pos, 1);
        if (rng_.chance(0.32f)) spawnPickup(PickupKind::Ammo, c.pos, 1);
    }

    // Dispatch 1/3 of unalerted guards in EACH room/block to investigate & search the alarm site!
    void dispatchAlarmSearchers(const sf::Vector2f& alarmPos) {
        std::vector<int> roomIds(enemies_.size(), -1);
        std::vector<bool> eligible(enemies_.size(), false);
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            const Enemy& e = *enemies_[i];
            if (e.kind == EnemyKind::Warden || e.alerted || e.runningToAlarm) continue;
            roomIds[i] = dungeon_.findRoomIndex(e.pos);
            eligible[i] = true; // Includes BOTH other rooms (1/3 each) AND hallway/outer regions (1/4)!
        }
        const auto chosen = Dungeon::selectOneThirdPerBlock(roomIds, eligible);
        for (std::size_t idx : chosen) {
            Enemy& e = *enemies_[idx];
            e.searchingAlarm = true;
            e.alarmSitePos = alarmPos;
            e.investigating = true;
            e.investigatePos = alarmPos;
            e.investigateTimer = 14.f;
            e.searchTimer = 8.5f;
            e.searchStepTimer = 0.f;
            e.suspicion = std::max(e.suspicion, 0.62f);
            e.state = EntityState::Walk;
            addFloat("SEARCHING!", e.pos + sf::Vector2f{0.f, -e.halfSize.y - 12.f}, {255, 206, 72}, 12);
        }
        if (!chosen.empty()) {
            addFloat(std::to_string(chosen.size()) + " GUARDS RESPONDING",
                     alarmPos + sf::Vector2f{0.f, -46.f}, {255, 198, 92}, 13);
        }
    }

    void emitSound(const sf::Vector2f& pos, float radius, bool visualRing, sf::Color col = {148, 224, 255}) {
        if (visualRing) soundRipples_.push_back({pos, 6.f, radius, 0.42f, 0.42f, col});
        for (auto& ep : enemies_) {
            Enemy& e = *ep;
            if (e.alerted || e.kind == EnemyKind::Warden) continue;
            if (distSq(e.pos, pos) <= radius * radius) {
                e.investigating = true;
                e.investigatePos = pos;
                e.investigateTimer = 4.6f;
                if (e.suspicion < 0.42f) {
                    e.suspicion = 0.42f;
                    audio_.play(Sfx::Suspicious, 28.f, rng_.rangeFloat(0.95f, 1.12f));
                    addFloat("?", e.pos + sf::Vector2f{0.f, -e.halfSize.y - 12.f}, {255, 224, 96}, 15);
                }
            }
        }
    }

    void onEnemyKilled(const Enemy& e) {
        player_.kills += 1;
        player_.fury = std::min(100.f, player_.fury + (e.kind == EnemyKind::Brute ? 22.f : 10.f));
        const sf::Color blood = (e.kind == EnemyKind::Slime) ? sf::Color{116, 228, 178}
                              : (e.kind == EnemyKind::Skeleton) ? sf::Color{168, 42, 48}
                                                                : sf::Color{196, 52, 48};

        // Leave a persistent DEAD BODY that other guards can discover!
        if (e.kind != EnemyKind::Warden) {
            dungeon_.corpses.push_back({e.kind, e.pos, rng_.rangeFloat(-28.f, 28.f), e.facingLeft, false, false, 0.f});
        }

        spawnBurst(e.pos, blood, e.kind == EnemyKind::Warden ? 40 : 18, 185.f, e.kind != EnemyKind::Skeleton);
        sf::Color decalCol = blood;
        decalCol.a = (e.kind == EnemyKind::Slime) ? 105 : 115;
        dungeon_.addDecal(e.pos, e.kind == EnemyKind::Warden ? 30.f : rng_.rangeFloat(11.f, 16.f), decalCol, 0, rng_.rangeFloat(0.f, 180.f));

        shockwaves_.push_back({e.pos, 4.f, e.kind == EnemyKind::Warden ? 118.f : 30.f, 0.28f, 0.28f, blood});
        audio_.play(Sfx::Kill, e.kind == EnemyKind::Warden ? 85.f : 56.f, rng_.rangeFloat(0.88f, 1.12f));
        shakePower_ = std::max(shakePower_, e.kind == EnemyKind::Warden ? 14.f : 5.5f);
        hitstopTimer_ = std::max(hitstopTimer_, e.kind == EnemyKind::Warden ? 0.11f : 0.032f);

        const int coins = (e.kind == EnemyKind::Warden) ? 10 : (e.kind == EnemyKind::Brute ? 4 : rng_.rangeInt(1, 2));
        for (int i = 0; i < coins; ++i) spawnPickup(PickupKind::Gold, e.pos, rng_.rangeInt(4, 8 + floor_ * 2));
        const int orbs = (e.kind == EnemyKind::Warden) ? 8 : (e.kind == EnemyKind::Brute ? 3 : 2);
        for (int i = 0; i < orbs; ++i) spawnPickup(PickupKind::Xp, e.pos, std::max(1, e.xpReward / orbs));
        if (e.kind == EnemyKind::Warden || (e.kind == EnemyKind::Brute && rng_.chance(0.42f)) || rng_.chance(0.10f)) {
            spawnPickup(PickupKind::Potion, e.pos, 1);
        }
        // Scarce bullet drops!
        if (e.kind == EnemyKind::Brute || rng_.chance(0.24f)) {
            spawnPickup(PickupKind::Ammo, e.pos, 1);
        }
        if (e.dropsKey) {
            spawnPickup(PickupKind::Key, e.pos, 1);
            if (e.kind == EnemyKind::Warden) {
                saveCheckpoint(floor_ + 1);
                addFloat("BOSS SLAIN — CHECKPOINT SAVED!", e.pos + sf::Vector2f{0.f, -26.f}, {255, 224, 96}, 18);
                reconnectToast_ = "BOSS CLEARED! PROGRESS SAVED AT FLOOR " + std::to_string(floor_ + 1);
                reconnectToastTimer_ = 3.8f;
            } else {
                addFloat("FLOOR KEY!", e.pos + sf::Vector2f{0.f, -26.f}, {255, 224, 96}, 18);
            }
        }
    }

    void tryDash() {
        if (player_.dashCooldown > 0.f || player_.hurtTimer > 0.f) return;
        sf::Vector2f dir{0.f, 0.f};
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) dir.y -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) dir.y += 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) dir.x -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) dir.x += 1.f;
        player_.dashDir = (length(dir) > 0.1f) ? normalize(dir) : player_.aimDir;
        player_.dashTimer = 0.16f;
        player_.dashCooldown = player_.dashMaxCooldown;
        player_.invulnTimer = std::max(player_.invulnTimer, 0.24f);
        audio_.play(Sfx::Dash, 54.f, rng_.rangeFloat(0.95f, 1.12f));
        spawnBurst(player_.pos, {150, 228, 255}, 9, 100.f, true);
    }

    void usePotion() {
        if (player_.potions <= 0 || player_.hp >= player_.maxHp) return;
        player_.potions -= 1;
        const int heal = std::max(30, player_.maxHp / 2);
        player_.hp = std::min(player_.maxHp, player_.hp + heal);
        audio_.play(Sfx::Potion, 66.f);
        addFloat("+" + std::to_string(heal) + " HP", player_.pos + sf::Vector2f{0.f, -20.f}, {116, 255, 146}, 16);
        spawnBurst(player_.pos, {116, 255, 146}, 16, 95.f, true);
    }

    void tryInteract() {
        // 0) Turn OFF an active Manor Alarm Switch!
        if (!player_.carryingBody) {
            for (auto& al : dungeon_.alarms) {
                if (al.active && distSq(player_.pos, al.pos) < 56.f * 56.f) {
                    al.active = false;
                    bool anyActive = false;
                    for (const auto& o : dungeon_.alarms) if (o.active) anyActive = true;
                    if (!anyActive) {
                        hauntAlert_ = 0;
                        for (auto& ep : enemies_) {
                            if (ep->kind != EnemyKind::Warden) {
                                ep->runningToAlarm = false;
                                ep->searchingAlarm = false;
                                ep->searchTimer = 0.f;
                                ep->targetAlarmIdx = -1;
                                ep->alerted = false;
                                ep->suspicion = 0.25f;
                            }
                        }
                    }
                    player_.gold += 20;
                    audio_.play(Sfx::AlarmOff, 76.f);
                    spawnBurst(al.pos, {96, 248, 198}, 16, 95.f, true);
                    addFloat("ALARM OFF! +20G", al.pos + sf::Vector2f{0.f, -26.f}, {96, 255, 204}, 16);
                    return;
                }
            }
        }

        // 1) If carrying a dead body: stash in Closet (+15G), hide in Deep Shadow (+10G), or drop in open!
        if (player_.carryingBody) {
            // Check nearby Shadow Closet first
            for (auto& cl : dungeon_.closets) {
                if (distSq(player_.pos, cl.pos) < 58.f * 58.f) {
                    cl.storedBodies += 1;
                    player_.carryingBody = false;
                    player_.bodiesHidden += 1;
                    player_.gold += 15;
                    player_.fury = std::min(100.f, player_.fury + 12.f);
                    audio_.play(Sfx::BodyHide, 66.f);
                    spawnBurst(cl.pos, {96, 248, 198}, 12, 70.f, true);
                    addFloat("HIDDEN IN CLOSET +15G", cl.pos + sf::Vector2f{0.f, -24.f}, {118, 255, 198}, 14);
                    return;
                }
            }
            // Hide in deep shadow corner (far from lit lamps!)
            const bool inShadow = (player_.lightExposure < 0.36f);
            dungeon_.corpses.push_back({player_.carriedKind, player_.pos, rng_.rangeFloat(-20.f, 20.f),
                                        player_.carriedFacingLeft, inShadow, false, 0.f});
            player_.carryingBody = false;
            if (inShadow) {
                player_.bodiesHidden += 1;
                player_.gold += 10;
                player_.fury = std::min(100.f, player_.fury + 8.f);
                audio_.play(Sfx::BodyHide, 58.f);
                spawnBurst(player_.pos, {82, 196, 178}, 10, 55.f, false);
                addFloat("HIDDEN IN SHADOW +10G", player_.pos + sf::Vector2f{0.f, -22.f}, {118, 246, 198}, 13);
            } else {
                audio_.play(Sfx::Crate, 40.f, 0.85f);
                addFloat("DROPPED (VISIBLE!)", player_.pos + sf::Vector2f{0.f, -22.f}, {255, 178, 96}, 13);
            }
            return;
        }

        // 2) Pick up a dead body to carry it away!
        for (auto it = dungeon_.corpses.begin(); it != dungeon_.corpses.end(); ++it) {
            if (!it->hidden && distSq(player_.pos, it->pos) < 48.f * 48.f) {
                player_.carryingBody = true;
                player_.carriedKind = it->kind;
                player_.carriedFacingLeft = it->facingLeft;
                dungeon_.corpses.erase(it);
                audio_.play(Sfx::BodyHide, 44.f, 1.25f);
                addFloat("CARRYING -> CLOSET / SHADOW", player_.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 148}, 13);
                return;
            }
        }

        for (auto& ch : dungeon_.chests) {
            if (!ch.opened && distSq(player_.pos, ch.pos) < 50.f * 50.f) {
                ch.opened = true;
                audio_.play(Sfx::Chest, 70.f);
                spawnBurst(ch.pos, {255, 220, 82}, 20, 140.f, true);
                for (int i = 0; i < 4; ++i) spawnPickup(PickupKind::Gold, ch.pos, rng_.rangeInt(8, 16 + floor_ * 2));
                if (rng_.chance(0.75f)) spawnPickup(PickupKind::Potion, ch.pos, 1);
                if (ch.hasKey) {
                    spawnPickup(PickupKind::Key, ch.pos, 1);
                    addFloat("FLOOR KEY!", ch.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 72}, 16);
                } else {
                    addFloat("TREASURE!", ch.pos + sf::Vector2f{0.f, -20.f}, {255, 224, 128}, 14);
                }
                return;
            }
        }

        for (auto& swp : dungeon_.swordPickups) {
            if (!swp.collected && distSq(player_.pos, swp.pos) < 56.f * 56.f) {
                swp.collected = true;
                const auto sid = static_cast<std::size_t>(std::clamp<int>(swp.swordId, 1, 4));
                const auto sw = getSwords()[sid];
                if (!player_.swordUnlocked[sid]) {
                    player_.swordUnlocked[sid] = true;
                    player_.currentSword = static_cast<int>(sid);
                    audio_.play(Sfx::Shrine, 72.f, 1.15f);
                    shockwaves_.push_back({swp.pos, 4.f, 64.f, 0.34f, 0.34f, sw.arcColor});
                    spawnBurst(swp.pos, sw.arcColor, 24, 150.f, true);
                    addFloat("FOUND " + sw.name + "!", swp.pos + sf::Vector2f{0.f, -28.f}, sw.arcColor, 16);
                    reconnectToast_ = sw.name + " — " + sw.desc;
                    reconnectToastTimer_ = 3.4f;
                } else {
                    player_.gold += 30;
                    audio_.play(Sfx::Buy, 62.f, 1.1f);
                    addFloat("SALVAGED +30G", swp.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 96}, 14);
                }
                return;
            }
        }

        for (auto& ln : dungeon_.loreNotes) {
            if (!ln.read && distSq(player_.pos, ln.pos) < 52.f * 52.f) {
                ln.read = true;
                player_.gold += 25;
                player_.xp += 15;
                audio_.play(Sfx::Key, 58.f, 1.35f);
                spawnBurst(ln.pos, {255, 224, 148}, 16, 110.f, true);
                addFloat(Dungeon::loreChapterTitle(ln.chapter), ln.pos + sf::Vector2f{0.f, -34.f}, {255, 224, 112}, 14);
                addFloat(Dungeon::loreChapterText(ln.chapter), ln.pos + sf::Vector2f{0.f, -18.f}, {238, 228, 206}, 12);
                reconnectToast_ = std::string(Dungeon::loreChapterTitle(ln.chapter)) + " — " + Dungeon::loreChapterText(ln.chapter);
                reconnectToastTimer_ = 4.6f;
                return;
            }
        }

        for (auto& sh : dungeon_.shrines) {
            if (!sh.used && distSq(player_.pos, sh.pos) < 52.f * 52.f) {
                sh.used = true;
                const int heal = std::max(35, player_.maxHp / 2);
                player_.hp = std::min(player_.maxHp, player_.hp + heal);
                player_.fury = 100.f;
                audio_.play(Sfx::Shrine, 74.f);
                shockwaves_.push_back({sh.pos, 4.f, 72.f, 0.36f, 0.36f, {92, 248, 196}});
                spawnBurst(sh.pos, {126, 255, 214}, 24, 140.f, true);
                addFloat("BLESSED +" + std::to_string(heal) + " HP & NOVA", sh.pos + sf::Vector2f{0.f, -26.f}, {126, 255, 214}, 15);
                return;
            }
        }
    }

    void damagePlayer(int dmg, const sf::Vector2f& fromPos) {
        if (player_.downed || player_.invulnTimer > 0.f || mode_ != GameMode::Playing) return;
        player_.hp = std::max(0, player_.hp - dmg);
        player_.invulnTimer = 0.65f;
        player_.hurtTimer = 0.16f;
        player_.vel = normalize(player_.pos - fromPos) * 210.f;
        player_.comboHits = 0;
        damageVignette_ = 0.85f;
        shakePower_ = std::max(shakePower_, 8.f);
        audio_.play(Sfx::Hurt, 74.f);
        addFloat("-" + std::to_string(dmg), player_.pos + sf::Vector2f{0.f, -18.f}, {255, 78, 86}, 16);
        spawnBurst(player_.pos, {255, 86, 92}, 12, 130.f, true);

        if (player_.hp <= 0) {
            player_.downed = true;
            player_.carryingBody = false;
            if (anyPlayerAlive()) {
                audio_.play(Sfx::BossRoar, 56.f, 0.82f);
                addFloat("P1 DOWN — SPECTATING TEAM!", player_.pos + sf::Vector2f{0.f, -28.f}, {255, 168, 92}, 16);
                reconnectToast_ = "P1 DOWN — SPECTATING SQUAD";
                reconnectToastTimer_ = 2.6f;
            } else {
                readyMask_ = 0;
                mode_ = GameMode::GameOver;
                audio_.play(Sfx::BossRoar, 65.f, 0.72f);
            }
        }
    }

    void damageRemote(int slot, int dmg, const sf::Vector2f& fromPos) {
        if (net_.role != NetRole::Host || !net_.isSlotConnected(slot)) return;
        Player& p = remoteAt(slot);
        if (p.downed || p.invulnTimer > 0.f || mode_ != GameMode::Playing) return;
        p.hp = std::max(0, p.hp - dmg);
        p.invulnTimer = 0.65f;
        p.hurtTimer = 0.16f;
        dungeon_.moveAndCollide(p.pos, p.halfSize, normalize(p.pos - fromPos) * 18.f);
        audio_.play(Sfx::Hurt, 60.f, 1.08f);
        addFloat("-" + std::to_string(dmg), p.pos + sf::Vector2f{0.f, -18.f}, slotColor(slot), 15);
        spawnBurst(p.pos, slotColor(slot), 10, 120.f, true);

        if (p.hp <= 0) {
            p.downed = true;
            p.carryingBody = false;
            if (anyPlayerAlive()) {
                audio_.play(Sfx::BossRoar, 56.f, 0.82f);
                addFloat("P" + std::to_string(slot + 1) + " DOWN — SPECTATING!", p.pos + sf::Vector2f{0.f, -28.f}, {255, 168, 92}, 16);
                reconnectToast_ = "P" + std::to_string(slot + 1) + " DOWN — TEAM ALIVE!";
                reconnectToastTimer_ = 2.6f;
            } else {
                readyMask_ = 0;
                mode_ = GameMode::GameOver;
                audio_.play(Sfx::BossRoar, 65.f, 0.72f);
            }
        }
    }

    void updateEnemies(float dt) {
        std::vector<std::unique_ptr<Enemy>> summoned;

        for (auto& ep : enemies_) {
            Enemy& e = *ep;
            e.animTime += dt;
            if (e.flashTimer > 0.f) e.flashTimer -= dt;
            if (e.attackCooldown > 0.f) e.attackCooldown -= dt;

            // Elemental sword / Blaze arrow status effects (Burn DOT & Frost Chill!)
            if (e.burnTimer > 0.f) {
                e.burnTimer -= dt;
                e.burnTick -= dt;
                if (rng_.chance(dt * 12.f)) {
                    spawnParticle(e.pos + sf::Vector2f{rng_.rangeFloat(-8.f, 8.f), rng_.rangeFloat(-10.f, 4.f)},
                                  {rng_.rangeFloat(-18.f, 18.f), -34.f}, 2.8f, 0.28f, {255, 138, 42}, true);
                }
                if (e.burnTick <= 0.f) {
                    e.burnTick = 0.55f;
                    const int bd = std::max(3, 5 + floor_);
                    e.hp -= bd;
                    e.flashTimer = 0.08f;
                    addFloat("BURN " + std::to_string(bd), e.pos + sf::Vector2f{0.f, -24.f}, {255, 148, 52}, 11);
                }
            }
            if (e.chillTimer > 0.f) {
                e.chillTimer -= dt;
                if (rng_.chance(dt * 6.f)) {
                    spawnParticle(e.pos + sf::Vector2f{rng_.rangeFloat(-8.f, 8.f), rng_.rangeFloat(-8.f, 6.f)},
                                  {rng_.rangeFloat(-10.f, 10.f), 16.f}, 2.4f, 0.34f, {132, 236, 255}, true);
                }
            }
            if (e.hp <= 0) continue;

            // Enemies react to whichever ALIVE player (P1..P4) is closer in co-op!
            sf::Vector2f targetPos = player_.pos;
            bool targetSneak = player_.sneaking;
            float targetExp = player_.lightExposure;
            float bestD2 = (!player_.downed && player_.hp > 0) ? distSq(player_.pos, e.pos) : 1e12f;
            if (net_.role == NetRole::Host) {
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && !remoteAt(s).downed && remoteAt(s).hp > 0) {
                        const float rd2 = distSq(remoteAt(s).pos, e.pos);
                        if (rd2 < bestD2) {
                            bestD2 = rd2;
                            targetPos = remoteAt(s).pos;
                            targetSneak = remoteAt(s).sneaking;
                            targetExp = remoteAt(s).lightExposure;
                        }
                    }
                }
            }

            const sf::Vector2f toPlayer = targetPos - e.pos;
            const float dist = length(toPlayer);
            const sf::Vector2f dir = normalize(toPlayer);

            // Dynamic stealth detection range based on target light exposure & sneak
            const float lightMult = 0.52f + targetExp * 0.62f;
            const float effRange = (e.kind == EnemyKind::Warden) ? e.visionRange : e.visionRange * lightMult;
            const float angleToPlayer = std::atan2(toPlayer.y, toPlayer.x);
            const float angleDiff = std::abs(clampAngleDiff(e.facingAngle, angleToPlayer));
            const bool hasLos = dist < effRange && dungeon_.hasLineOfSight(e.pos, targetPos);
            const bool inCone = hasLos && (e.kind == EnemyKind::Warden || angleDiff <= e.visionHalfAngle || (dist < 28.f && !targetSneak));

            if (e.kind != EnemyKind::Warden) {
                if (inCone) {
                    const float alarmMult = (hauntAlert_ >= 3) ? 1.45f : (1.f + hauntAlert_ * 0.14f);
                    const float fillRate = (1.f - std::min(0.75f, dist / std::max(1.f, effRange))) * (1.5f + targetExp * 2.5f) * alarmMult;
                    const float prev = e.suspicion;
                    e.suspicion = std::min(1.f, e.suspicion + fillRate * dt);
                    e.investigatePos = targetPos;
                    e.investigateTimer = 4.6f;
                    e.investigating = true;
                    if (prev < 0.25f && e.suspicion >= 0.25f && !e.alerted) {
                        audio_.play(Sfx::Suspicious, 32.f, rng_.rangeFloat(0.95f, 1.1f));
                    }
                    if (e.suspicion >= 1.f && !e.alerted) {
                        e.alerted = true;
                        e.state = EntityState::Walk;
                        raiseManorAlarm(e.pos, "SPOTTED!");
                        emitSound(e.pos, 140.f, false);
                        // Coordinated squad callout: nearby guards investigate the Last Known Position!
                        for (auto& ally : enemies_) {
                            if (ally.get() != &e && !ally->alerted && !ally->runningToAlarm &&
                                distSq(ally->pos, e.pos) < 210.f * 210.f) {
                                ally->investigating = true;
                                ally->investigatePos = targetPos;
                                ally->investigateTimer = 5.5f;
                                ally->state = EntityState::Walk;
                            }
                        }
                    }
                } else if (e.alerted) {
                    if (hasLos) {
                        e.investigatePos = targetPos;
                        e.investigateTimer = 5.0f;
                    } else {
                        e.investigateTimer -= dt;
                        if (e.investigateTimer <= 0.f) {
                            e.alerted = false;
                            e.suspicion = 0.50f;
                            e.investigating = true;
                            e.investigateTimer = 2.8f;
                        }
                    }
                } else {
                // Check if enemy's vision cone spots a DEAD BODY -> sprint to nearest Alarm Switch!
                    for (auto& corpse : dungeon_.corpses) {
                        if (corpse.hidden || corpse.discovered) continue;
                        const sf::Vector2f toC = corpse.pos - e.pos;
                        const float cd = length(toC);
                        if (cd < e.visionRange && dungeon_.hasLineOfSight(e.pos, corpse.pos)) {
                            const float angC = std::atan2(toC.y, toC.x);
                            if (std::abs(clampAngleDiff(e.facingAngle, angC)) <= e.visionHalfAngle) {
                                corpse.discovered = true;
                                e.suspicion = 1.f;
                                // Find nearest inactive alarm panel to pull!
                                int bestIdx = -1;
                                float bestDist = 1e18f;
                                for (std::size_t ai = 0; ai < dungeon_.alarms.size(); ++ai) {
                                    if (!dungeon_.alarms[ai].active) {
                                        const float d2 = distSq(e.pos, dungeon_.alarms[ai].pos);
                                        if (d2 < bestDist) { bestDist = d2; bestIdx = static_cast<int>(ai); }
                                    }
                                }
                                if (bestIdx >= 0) {
                                    e.runningToAlarm = true;
                                    e.targetAlarmIdx = bestIdx;
                                    e.state = EntityState::Walk;
                                    audio_.play(Sfx::Alert, 64.f, 1.15f);
                                    addFloat("CORPSE! TO ALARM!", e.pos + sf::Vector2f{0.f, -26.f}, {255, 92, 62}, 15);
                                } else {
                                    e.alerted = true;
                                    e.investigatePos = corpse.pos;
                                    e.investigateTimer = 6.f;
                                    e.state = EntityState::Walk;
                                    raiseManorAlarm(e.pos, "CORPSE FOUND!");
                                }
                                emitSound(corpse.pos, 185.f, true, {255, 72, 62});
                                break;
                            }
                        }
                    }

                    e.suspicion = std::max(0.f, e.suspicion - dt * 0.22f);
                    if (e.investigating) {
                        e.investigateTimer -= dt;
                        if (e.investigateTimer <= 0.f || distSq(e.pos, e.investigatePos) < 22.f * 22.f) {
                            e.investigating = false;
                        }
                    }
                }
            }

            const float chillMult = (e.chillTimer > 0.f) ? 0.45f : 1.0f;
            const float lockdownSpeed = ((hauntAlert_ >= 3) ? 1.28f : (1.f + hauntAlert_ * 0.06f)) * chillMult;
            const bool seesPlayer = (e.kind == EnemyKind::Warden) ? hasLos : (e.alerted && hasLos);
            const auto faceToward = [&](float targetAngle, float turnRate) {
                const float diff = clampAngleDiff(e.facingAngle, targetAngle);
                e.facingAngle += std::clamp(diff, -turnRate * dt, turnRate * dt);
                e.facingLeft = std::cos(e.facingAngle) < -0.15f;
            };
            // Smart BFS steering: walks straight when clear LOS, routes through doorways around walls otherwise!
            const auto smartDir = [&](const sf::Vector2f& goalPos) {
                if (dungeon_.hasLineOfSight(e.pos, goalPos)) return normalize(goalPos - e.pos);
                return dungeon_.findPathStep(e.pos, goalPos);
            };

            switch (e.state) {
                case EntityState::Hurt:
                    e.hurtTimer -= dt;
                    dungeon_.moveAndCollide(e.pos, e.halfSize, e.vel * dt);
                    e.vel *= std::pow(0.01f, dt);
                    if (e.hurtTimer <= 0.f) e.state = EntityState::Walk;
                    break;

                case EntityState::Idle:
                    e.stateTimer -= dt;
                    // Gentle patrol sweep
                    e.facingAngle += std::sin(e.animTime * 1.4f) * 0.55f * dt;
                    e.facingLeft = std::cos(e.facingAngle) < -0.15f;
                    if (seesPlayer || e.investigating) {
                        e.state = EntityState::Walk;
                    } else if (e.stateTimer <= 0.f) {
                        e.wanderDir = normalize({rng_.rangeFloat(-1.f, 1.f), rng_.rangeFloat(-1.f, 1.f)});
                        e.stateTimer = rng_.rangeFloat(1.4f, 2.8f);
                        e.state = EntityState::Walk;
                    }
                    break;

                case EntityState::Walk:
                    // PRIORITY: Sprint to pull the Manor Alarm switch!
                    if (e.runningToAlarm && e.targetAlarmIdx >= 0 &&
                        static_cast<std::size_t>(e.targetAlarmIdx) < dungeon_.alarms.size()) {
                        auto& panel = dungeon_.alarms[static_cast<std::size_t>(e.targetAlarmIdx)];
                        if (panel.active) {
                            e.runningToAlarm = false;
                            e.alerted = true;
                        } else {
                            const sf::Vector2f toAl = panel.pos - e.pos;
                            const float ad = length(toAl);
                            if (ad < 26.f) {
                                panel.active = true;
                                e.runningToAlarm = false;
                                e.alerted = true;
                                hauntAlert_ = 3;
                                audio_.play(Sfx::AlarmBell, 90.f, 0.9f);
                                shakePower_ = std::max(shakePower_, 11.f);
                                addFloat("ALARM PULLED! LOCKDOWN!", panel.pos + sf::Vector2f{0.f, -28.f}, {255, 58, 52}, 18);
                                soundRipples_.push_back({panel.pos, 8.f, 380.f, 0.55f, 0.55f, {255, 58, 52}});
                                dispatchAlarmSearchers(panel.pos);
                            } else {
                                const sf::Vector2f nd = smartDir(panel.pos);
                                faceToward(std::atan2(nd.y, nd.x), 8.f);
                                dungeon_.moveAndCollide(e.pos, e.halfSize, nd * (e.speed * 1.18f) * dt);
                            }
                            break;
                        }
                    }

                    if (e.kind == EnemyKind::Warden && seesPlayer) {
                        e.bossSummonCd -= dt;
                        if (e.bossSummonCd <= 0.f && enemies_.size() < 6) {
                            e.bossSummonCd = e.enraged ? 8.5f : 11.f;
                            summoned.push_back(createEnemy(EnemyKind::Slime, e.pos + sf::Vector2f{-34.f, 16.f}, false));
                            summoned.push_back(createEnemy(EnemyKind::Imp, e.pos + sf::Vector2f{34.f, 16.f}, false));
                            audio_.play(Sfx::BossRoar, 55.f, 1.1f);
                            addFloat("SUMMON!", e.pos + sf::Vector2f{0.f, -32.f}, {255, 138, 72}, 16);
                        }
                    }

                    if (!seesPlayer && e.searchingAlarm) {
                        const float distToAlarm = length(e.alarmSitePos - e.pos);
                        if (distToAlarm > 110.f) {
                            // Route smartly via BFS around walls toward the alarm site!
                            const sf::Vector2f toSite = smartDir(e.alarmSitePos);
                            const float sweep = std::sin(e.animTime * 3.8f) * 0.42f;
                            faceToward(std::atan2(toSite.y, toSite.x) + sweep, 5.5f);
                            dungeon_.moveAndCollide(e.pos, e.halfSize, toSite * (e.speed * 0.96f) * dt);
                        } else {
                            // Reached alarm site -> sweep nearby floor spots actively searching for player!
                            e.searchTimer -= dt;
                            e.searchStepTimer -= dt;
                            if (e.searchStepTimer <= 0.f) {
                                e.searchStepTimer = rng_.rangeFloat(1.3f, 2.2f);
                                const float ang = rng_.rangeFloat(0.f, 2.f * PI);
                                const float r = rng_.rangeFloat(28.f, 108.f);
                                const sf::Vector2f cand = e.alarmSitePos + sf::Vector2f{std::cos(ang) * r, std::sin(ang) * r};
                                if (!isSolidTile(dungeon_.getTile(static_cast<int>(cand.x) / TILE_SIZE, static_cast<int>(cand.y) / TILE_SIZE))) {
                                    e.investigatePos = cand;
                                }
                            }
                            const sf::Vector2f toP = e.investigatePos - e.pos;
                            if (length(toP) > 16.f) {
                                const sf::Vector2f nd = smartDir(e.investigatePos);
                                faceToward(std::atan2(nd.y, nd.x) + std::sin(e.animTime * 4.5f) * 0.35f, 5.2f);
                                dungeon_.moveAndCollide(e.pos, e.halfSize, nd * (e.speed * 0.72f) * dt);
                            } else {
                                // Stand and scan left/right with vision cone!
                                e.facingAngle += std::sin(e.animTime * 3.2f) * 1.9f * dt;
                                e.facingLeft = std::cos(e.facingAngle) < -0.15f;
                            }
                            if (e.searchTimer <= 0.f) {
                                e.searchingAlarm = false;
                                e.investigating = false;
                                e.suspicion = 0.25f;
                            }
                        }
                    } else if (!seesPlayer && e.investigating) {
                        const sf::Vector2f toInv = smartDir(e.investigatePos);
                        if (length(toInv) > 0.1f) {
                            faceToward(std::atan2(toInv.y, toInv.x), 5.2f);
                            dungeon_.moveAndCollide(e.pos, e.halfSize, toInv * (e.speed * 0.80f * lockdownSpeed) * dt);
                        }
                    } else if (!seesPlayer) {
                        e.stateTimer -= dt;
                        if (length(e.wanderDir) > 0.1f) {
                            faceToward(std::atan2(e.wanderDir.y, e.wanderDir.x), 2.8f);
                        }
                        if (dungeon_.moveAndCollide(e.pos, e.halfSize, e.wanderDir * (e.speed * 0.36f * lockdownSpeed) * dt)) {
                            e.wanderDir = -e.wanderDir;
                        }
                        if (e.stateTimer <= 0.f) {
                            e.state = EntityState::Idle;
                            e.stateTimer = rng_.rangeFloat(1.0f, 2.0f);
                        }
                    } else if (e.kind == EnemyKind::Imp) {
                        faceToward(angleToPlayer, 7.f);
                        sf::Vector2f moveDir = dir;
                        if (dist < 115.f) moveDir = -dir;
                        else if (dist < 175.f) moveDir = {-dir.y * 0.6f, dir.x * 0.6f};
                        dungeon_.moveAndCollide(e.pos, e.halfSize, moveDir * (e.speed * lockdownSpeed) * dt);
                        if (e.attackCooldown <= 0.f && dist < 245.f) {
                            e.state = EntityState::Attack;
                            e.stateTimer = 0.52f;
                            e.attackDir = dir;
                            e.didAttackEffect = false;
                        }
                    } else if (e.kind == EnemyKind::Warden) {
                        faceToward(angleToPlayer, 6.f);
                        dungeon_.moveAndCollide(e.pos, e.halfSize, dir * (e.speed * lockdownSpeed) * dt);
                        if (e.attackCooldown <= 0.f) {
                            e.state = EntityState::Attack;
                            e.bossPhase = (e.bossPhase + 1) % 3;
                            e.stateTimer = e.enraged ? 0.54f : 0.65f;
                            e.attackDir = dir;
                            e.didAttackEffect = false;
                        }
                    } else {
                        faceToward(angleToPlayer, 7.f);
                        const float attackDist = (e.kind == EnemyKind::Brute) ? 62.f : 44.f;
                        dungeon_.moveAndCollide(e.pos, e.halfSize, dir * (e.speed * lockdownSpeed) * dt);
                        if (e.attackCooldown <= 0.f && dist <= attackDist) {
                            e.state = EntityState::Attack;
                            e.stateTimer = (e.kind == EnemyKind::Brute) ? 0.54f : 0.40f;
                            e.attackDir = dir;
                            e.didAttackEffect = false;
                        }
                    }
                    break;

                case EntityState::Attack:
                    e.stateTimer -= dt;
                    if (!e.didAttackEffect && e.stateTimer <= 0.24f) {
                        e.didAttackEffect = true;
                        performEnemyAttack(e);
                    }
                    if (e.kind == EnemyKind::Skeleton || e.kind == EnemyKind::Slime) {
                        if (e.stateTimer <= 0.24f && e.stateTimer > 0.08f) {
                            dungeon_.moveAndCollide(e.pos, e.halfSize, e.attackDir * (e.speed * 2.2f) * dt);
                        }
                    } else if (e.kind == EnemyKind::Warden && e.bossPhase == 1 && e.stateTimer <= 0.24f) {
                        dungeon_.moveAndCollide(e.pos, e.halfSize, e.attackDir * (e.enraged ? 280.f : 240.f) * dt);
                    }
                    if (e.stateTimer <= 0.f) {
                        e.state = EntityState::Walk;
                        e.attackCooldown = (e.kind == EnemyKind::Imp) ? 1.85f
                                         : (e.kind == EnemyKind::Brute) ? 1.75f
                                         : (e.kind == EnemyKind::Warden) ? (e.enraged ? 1.05f : 1.45f)
                                         : 1.15f;
                    }
                    break;
            }

            for (auto& other : enemies_) {
                if (&other == &ep) continue;
                const sf::Vector2f sep = e.pos - other->pos;
                const float d = length(sep);
                const float minD = e.halfSize.x + other->halfSize.x;
                if (d > 0.1f && d < minD) {
                    dungeon_.moveAndCollide(e.pos, e.halfSize, (sep / d) * ((minD - d) * 0.35f));
                }
            }

            if (intersects(e.bounds(), player_.bounds())) {
                damagePlayer(e.damage, e.pos);
            }
            if (net_.role == NetRole::Host) {
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && intersects(e.bounds(), remoteAt(s).bounds())) {
                        damageRemote(s, e.damage, e.pos);
                    }
                }
            }
        }

        for (auto& s : summoned) enemies_.push_back(std::move(s));

        // Clean up enemies slain by Fire Sword / Blaze Arrow burn DOT
        for (auto it = enemies_.begin(); it != enemies_.end();) {
            if ((*it)->hp <= 0) {
                onEnemyKilled(**it);
                it = enemies_.erase(it);
            } else {
                ++it;
            }
        }

        // Awakening Unlit Knight Statues hook (rise as Knight Sentinels on Lockdown or close lit ambush!)
        for (auto& f : dungeon_.furniture) {
            if (f.kind != FurnitureKind::KnightStatue || f.awakened) continue;
            const float d = length(player_.pos - f.pos);
            const bool nearPlayer = (d < 120.f);
            f.awakenGlow = std::clamp(f.awakenGlow + dt * (nearPlayer ? 2.4f : -1.8f), 0.f, 1.f);
            if (f.canAwaken && enemies_.size() < 12 &&
                ((hauntAlert_ >= 3 && d < 170.f) || (d < 84.f && player_.lightExposure > 0.55f))) {
                f.awakened = true;
                auto k = createEnemy(EnemyKind::Brute, f.pos, false);
                k->alerted = true;
                k->suspicion = 1.f;
                k->investigatePos = player_.pos;
                k->investigateTimer = 6.f;
                enemies_.push_back(std::move(k));
                audio_.play(Sfx::BossRoar, 62.f, 1.35f);
                shockwaves_.push_back({f.pos, 6.f, 64.f, 0.34f, 0.34f, {255, 86, 62}});
                spawnBurst(f.pos, {204, 198, 214}, 18, 130.f, false);
                addFloat("THE ARMOR AWAKENS!", f.pos + sf::Vector2f{0.f, -32.f}, {255, 118, 72}, 15);
            }
        }
    }

    void performEnemyAttack(Enemy& e) {
        if (e.kind == EnemyKind::Imp) {
            projectiles_.push_back({e.pos, e.attackDir * 195.f, 5.5f, e.damage, 2.5f, {255, 118, 42}});
            audio_.play(Sfx::Fireball, 42.f, rng_.rangeFloat(0.95f, 1.12f));
        } else if (e.kind == EnemyKind::Brute) {
            shockwaves_.push_back({e.pos, 6.f, 68.f, 0.30f, 0.30f, {255, 92, 58}});
            dungeon_.addDecal(e.pos, 24.f, {16, 12, 16, 115}, 1, 0.f);
            shakePower_ = std::max(shakePower_, 5.f);
            audio_.play(Sfx::Crate, 62.f, 0.72f);
            if (distSq(e.pos, player_.pos) < 68.f * 68.f) damagePlayer(e.damage, e.pos);
            if (net_.role == NetRole::Host) {
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && distSq(e.pos, remoteAt(s).pos) < 68.f * 68.f) damageRemote(s, e.damage, e.pos);
                }
            }
        } else if (e.kind == EnemyKind::Warden) {
            if (e.bossPhase == 0) {
                const int n = e.enraged ? 14 : 10;
                const float base = std::atan2(e.attackDir.y, e.attackDir.x);
                for (int i = 0; i < n; ++i) {
                    const float a = base + (2.f * PI * static_cast<float>(i)) / static_cast<float>(n);
                    projectiles_.push_back({e.pos, {std::cos(a) * 165.f, std::sin(a) * 165.f}, 6.5f, e.damage, 3.0f,
                                            e.enraged ? sf::Color{255, 58, 42} : sf::Color{255, 112, 42}});
                }
                audio_.play(Sfx::Fireball, 62.f, 0.8f);
            } else if (e.bossPhase == 2) {
                shockwaves_.push_back({e.pos, 8.f, 112.f, 0.36f, 0.36f, {255, 112, 42}});
                dungeon_.addDecal(e.pos, 34.f, {16, 10, 12, 120}, 1, 0.f);
                shakePower_ = std::max(shakePower_, 9.f);
                audio_.play(Sfx::BossRoar, 56.f, 0.9f);
                if (distSq(e.pos, player_.pos) < 108.f * 108.f) damagePlayer(e.damage, e.pos);
                if (net_.role == NetRole::Host) {
                    for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                        if (net_.isSlotConnected(s) && distSq(e.pos, remoteAt(s).pos) < 108.f * 108.f) damageRemote(s, e.damage, e.pos);
                    }
                }
            } else {
                audio_.play(Sfx::Swing, 68.f, 0.65f);
            }
        } else {
            const sf::Vector2f hitPos = e.pos + e.attackDir * 16.f;
            if (distSq(hitPos, player_.pos) < 26.f * 26.f) {
                damagePlayer(e.damage, e.pos);
            }
            if (net_.role == NetRole::Host) {
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && distSq(hitPos, remoteAt(s).pos) < 26.f * 26.f) {
                        damageRemote(s, e.damage, e.pos);
                    }
                }
            }
        }
    }

    void updateProjectiles(float dt) {
        for (auto it = projectiles_.begin(); it != projectiles_.end();) {
            it->life -= dt;
            it->pos += it->vel * dt;
            if (rng_.chance(dt * 34.f)) {
                spawnParticle(it->pos, {rng_.rangeFloat(-20.f, 20.f), rng_.rangeFloat(-20.f, 20.f)}, 3.f, 0.2f, it->color, true);
            }

            const sf::FloatRect r{{it->pos.x - it->radius, it->pos.y - it->radius}, {it->radius * 2.f, it->radius * 2.f}};
            if (it->fromPlayer) {
                bool consumed = false;
                const float traveled = length(it->pos - it->origin);
                if (traveled >= it->maxRange) {
                    spawnBurst(it->pos, {168, 178, 192, 160}, 3, 40.f, false);
                    it = projectiles_.erase(it);
                    continue;
                }

                // Shoot out lit mansion lamps/candles!
                for (auto& t : dungeon_.torches) {
                    if (t.lit && distSq(it->pos, t.pos) < 18.f * 18.f) {
                        t.lit = false;
                        audio_.play(Sfx::TorchOut, 62.f, rng_.rangeFloat(0.95f, 1.1f));
                        spawnBurst(t.pos + sf::Vector2f{0.f, -5.f}, {120, 128, 148, 180}, 12, 65.f, false);
                        addFloat("DARKNESS", t.pos + sf::Vector2f{0.f, -18.f}, {140, 224, 244}, 12);
                        emitSound(t.pos, 118.f, true, {120, 210, 236});
                        consumed = true;
                        break;
                    }
                }

                // Hit enemies with distance-based bullet falloff + stealth bonus!
                if (!consumed) {
                    for (auto eit = enemies_.begin(); eit != enemies_.end();) {
                        Enemy& e = **eit;
                        if (intersects(r, e.bounds())) {
                            const bool stealth = (!e.alerted && e.kind != EnemyKind::Warden);
                            const bool isFar = (traveled > it->optRange && it->arrowClass != 1);
                            float falloff = 1.f;
                            if (isFar) {
                                const float u = std::clamp((traveled - it->optRange) / std::max(1.f, it->maxRange - it->optRange), 0.f, 1.f);
                                falloff = 1.f - u * 0.55f;
                            }
                            const float stealthMult = (it->arrowClass == 0) ? 3.0f : 2.2f; // Whisper excels in stealth!
                            const int dmg = std::max(1, static_cast<int>(it->damage * falloff * (stealth ? stealthMult : 1.0f)));
                            e.hp -= dmg;
                            e.flashTimer = 0.14f;
                            e.hurtTimer = e.kind == EnemyKind::Warden ? 0.06f : 0.18f;
                            // Unique Arrow Class Traits!
                            if (it->arrowClass == 2) {
                                // Voidfang: CHILL & SLOW enemies!
                                e.chillTimer = 3.2f;
                                spawnBurst(e.pos, {196, 124, 255}, 9, 105.f, true);
                                addFloat("CHILLED!", e.pos + sf::Vector2f{0.f, -32.f}, {188, 148, 255}, 12);
                            } else if (it->arrowClass == 3) {
                                // Sunfire Blaze: IGNITE + 54px fiery blast splash!
                                e.burnTimer = 3.5f;
                                e.burnTick = 0.45f;
                                shockwaves_.push_back({e.pos, 6.f, 54.f, 0.28f, 0.28f, {255, 138, 42}});
                                spawnBurst(e.pos, {255, 138, 42}, 16, 145.f, true);
                                addFloat("BLAZE BLAST!", e.pos + sf::Vector2f{0.f, -32.f}, {255, 162, 56}, 13);
                                const int splashDmg = std::max(5, static_cast<int>(it->damage * 0.55f));
                                for (auto& other : enemies_) {
                                    if (other.get() == &e || other->hp <= 0) continue;
                                    if (distSq(other->pos, e.pos) <= 54.f * 54.f) {
                                        other->hp -= splashDmg;
                                        other->burnTimer = 2.8f;
                                        other->burnTick = 0.5f;
                                        other->flashTimer = 0.12f;
                                    }
                                }
                            }
                            e.state = EntityState::Hurt;
                            e.vel = normalize(it->vel) * 145.f;
                            if (!stealth || e.hp > 0) {
                                e.suspicion = std::min(1.f, e.suspicion + 0.55f);
                                e.investigatePos = player_.pos;
                                e.investigating = true;
                                e.investigateTimer = 4.f;
                            }
                            player_.fury = std::min(100.f, player_.fury + (stealth ? 15.f : 6.f));
                            if (stealth) {
                                audio_.play(Sfx::Backstab, 68.f, 1.15f);
                                addFloat("STEALTH " + std::to_string(dmg) + (isFar ? " (FAR)" : ""),
                                         e.pos + sf::Vector2f{0.f, -20.f}, {92, 246, 228}, 15);
                                spawnBurst(e.pos, {92, 246, 228}, 12, 130.f, true);
                                if (e.hp <= 0) player_.stealthKills += 1;
                            } else {
                                audio_.play(Sfx::Hit, 48.f, 1.2f);
                                addFloat(std::to_string(dmg) + (isFar ? " FAR" : ""),
                                         e.pos + sf::Vector2f{0.f, -16.f},
                                         isFar ? sf::Color{218, 178, 132} : sf::Color{255, 228, 148}, isFar ? 12 : 14);
                                spawnBurst(e.pos, it->color, 7, 100.f, true);
                            }
                            if (e.kind == EnemyKind::Warden && !e.enraged && e.hp > 0 && e.hp * 2 <= e.maxHp) {
                                e.enraged = true;
                                e.speed *= 1.25f;
                                shockwaves_.push_back({e.pos, 10.f, 130.f, 0.42f, 0.42f, {255, 58, 38}});
                                audio_.play(Sfx::BossRoar, 82.f, 1.12f);
                                addFloat("ENRAGED!", e.pos + sf::Vector2f{0.f, -34.f}, {255, 78, 56}, 20);
                                shakePower_ = std::max(shakePower_, 12.f);
                            }
                            if (e.hp <= 0) {
                                onEnemyKilled(e);
                                eit = enemies_.erase(eit);
                            }
                            // Broadhead Piercing arrows continue straight through!
                            if (it->pierceLeft > 0) {
                                it->pierceLeft -= 1;
                                addFloat("PIERCE!", e.pos + sf::Vector2f{0.f, -34.f}, {92, 248, 224}, 12);
                                it->pos += normalize(it->vel) * 18.f;
                                consumed = false;
                                if (eit != enemies_.end()) ++eit;
                                continue;
                            }
                            consumed = true;
                            break;
                        }
                        ++eit;
                    }
                }

                // Shoot a thrown bomb to detonate it early!
                if (!consumed) {
                    for (auto bit = bombs_.begin(); bit != bombs_.end(); ++bit) {
                        if (distSq(it->pos, bit->pos) < 15.f * 15.f) {
                            const sf::Vector2f bp = bit->pos;
                            bombs_.erase(bit);
                            detonateBomb(bp);
                            consumed = true;
                            break;
                        }
                    }
                }

                // Break crates
                if (!consumed) {
                    for (auto& c : dungeon_.crates) {
                        if (!c.broken && intersects(r, c.bounds())) {
                            breakCrate(c);
                            consumed = true;
                            break;
                        }
                    }
                }

                // Hitting a wall creates a distraction sound ripple!
                if (!consumed && (it->life <= 0.f || dungeon_.rectCollidesSolid(r))) {
                    spawnBurst(it->pos, it->color, 6, 85.f, true);
                    if (it->life > 0.f) {
                        emitSound(it->pos, 165.f, true, {92, 246, 228});
                        audio_.play(Sfx::Hit, 28.f, 1.6f);
                    }
                    consumed = true;
                }

                if (consumed) it = projectiles_.erase(it);
                else ++it;
                continue;
            }

            if (it->life <= 0.f || dungeon_.rectCollidesSolid(r)) {
                spawnBurst(it->pos, it->color, 6, 80.f, true);
                dungeon_.addDecal(it->pos, 8.f, {18, 12, 12, 110}, 1, 0.f);
                it = projectiles_.erase(it);
                continue;
            }
            if (intersects(r, player_.bounds())) {
                damagePlayer(it->damage, it->pos);
                spawnBurst(it->pos, it->color, 8, 95.f, true);
                it = projectiles_.erase(it);
                continue;
            }
            if (net_.role == NetRole::Host) {
                bool hitAny = false;
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && intersects(r, remoteAt(s).bounds())) {
                        damageRemote(s, it->damage, it->pos);
                        hitAny = true;
                        break;
                    }
                }
                if (hitAny) {
                    spawnBurst(it->pos, it->color, 8, 95.f, true);
                    it = projectiles_.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }

    void spawnPickup(PickupKind kind, const sf::Vector2f& pos, int value) {
        const float a = rng_.rangeFloat(0.f, 2.f * PI);
        const float spd = rng_.rangeFloat(45.f, 95.f);
        pickups_.push_back({kind, pos, {std::cos(a) * spd, std::sin(a) * spd}, value, 0.f});
    }

    void updatePickups(float dt) {
        for (auto it = pickups_.begin(); it != pickups_.end();) {
            it->life += dt;
            dungeon_.moveAndCollide(it->pos, {5.f, 5.f}, it->vel * dt, false);
            it->vel *= std::pow(0.01f, dt);

            int bestSlot = 0;
            float dist = (!player_.downed && player_.hp > 0) ? length(player_.pos - it->pos) : 99999.f;
            if (net_.role == NetRole::Host) {
                for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                    if (net_.isSlotConnected(s) && !remoteAt(s).downed && remoteAt(s).hp > 0) {
                        const float rd = length(remoteAt(s).pos - it->pos);
                        if (rd < dist) { dist = rd; bestSlot = s; }
                    }
                }
            }
            Player& collector = (bestSlot == 0) ? player_ : remoteAt(bestSlot);
            const sf::Vector2f d = collector.pos - it->pos;

            const float magnet = (it->kind == PickupKind::Xp || it->kind == PickupKind::Gold) ? 95.f : 56.f;
            if (dist < magnet && it->life > 0.18f) {
                it->pos += normalize(d) * (240.f * dt);
            }

            if (dist < 18.f && it->life > 0.12f) {
                switch (it->kind) {
                    case PickupKind::Gold:
                        collector.gold += it->value;
                        audio_.play(Sfx::Coin, 42.f, rng_.rangeFloat(0.95f, 1.12f));
                        break;
                    case PickupKind::Xp:
                        collector.xp += it->value;
                        audio_.play(Sfx::Xp, 32.f, rng_.rangeFloat(0.95f, 1.25f));
                        if (collector.xp >= collector.xpNext) {
                            if (bestSlot != 0) triggerRemoteLevelUp(bestSlot);
                            else triggerLevelUp();
                        }
                        break;
                    case PickupKind::Potion:
                        collector.potions += 1;
                        audio_.play(Sfx::Potion, 52.f, 1.25f);
                        addFloat("+1 POTION", collector.pos + sf::Vector2f{0.f, -20.f}, {255, 118, 138}, 14);
                        break;
                    case PickupKind::Ammo: {
                        const auto gi = static_cast<std::size_t>(collector.currentGun % 4);
                        const GunDef gd = getGuns()[gi];
                        if (bestSlot == 0) {
                            player_.gunReserve[gi] = std::min(gd.maxReserve, player_.gunReserve[gi] + it->value * 3);
                            player_.reserveAmmo = player_.gunReserve[gi];
                        } else {
                            collector.reserveAmmo = std::min(gd.maxReserve, collector.reserveAmmo + it->value * 3);
                        }
                        audio_.play(Sfx::Ammo, 56.f, rng_.rangeFloat(0.95f, 1.1f));
                        addFloat("+" + std::to_string(it->value * 3) + " ARROWS", collector.pos + sf::Vector2f{0.f, -20.f}, {255, 224, 128}, 13);
                        break;
                    }
                    case PickupKind::Key:
                        player_.hasKey = true;
                        for (auto& rp : remotes_) rp.hasKey = true;
                        dungeon_.unlockStairs();
                        audio_.play(Sfx::Key, 76.f);
                        addFloat("KEY FOUND! STAIRS OPEN", collector.pos + sf::Vector2f{0.f, -28.f}, {255, 224, 76}, 16);
                        break;
                }
                it = pickups_.erase(it);
                continue;
            }
            ++it;
        }
    }

    static std::vector<UpgradeOption> upgradePool() {
        return {
            {"KEEN EDGE", "+6 Bow/Sword Dmg\n& +5% Crit Chance", {255, 118, 72}, 0},
            {"VITALITY", "+22 Max HP\n& Full Heal", {112, 240, 146}, 1},
            {"SHADOW STEP", "+12% Move Speed\n& -18% Dash CD", {108, 224, 255}, 2},
            {"BLADE MASTER", "+12 Sword Reach\n& +6 Arrows", {255, 212, 68}, 3},
            {"APOTHECARY", "+2 Health Tonics\n& Calm Alarm -1", {248, 108, 152}, 4},
            {"HUNTER QUIVER", "Full Arrows Refill\n& +25 Gold", {88, 246, 224}, 5}
        };
    }

    void triggerLevelUp() {
        player_.xp -= player_.xpNext;
        player_.level += 1;
        player_.xpNext = static_cast<int>(static_cast<float>(player_.xpNext) * 1.38f + 15.f);
        audio_.play(Sfx::LevelUp, 72.f, 1.f, false); // don't pop Host's level-up chime on Client!

        const auto pool = upgradePool();
        currentUpgrades_.clear();
        std::vector<int> used;
        while (currentUpgrades_.size() < 3) {
            const int idx = rng_.rangeInt(0, static_cast<int>(pool.size()) - 1);
            if (std::find(used.begin(), used.end(), idx) == used.end()) {
                used.push_back(idx);
                currentUpgrades_.push_back(pool[static_cast<std::size_t>(idx)]);
            }
        }
        mode_ = GameMode::LevelUp;
    }

    void triggerRemoteLevelUp(int slot) {
        Player& rp = remoteAt(slot);
        rp.xp -= rp.xpNext;
        rp.level += 1;
        rp.xpNext = static_cast<int>(static_cast<float>(rp.xpNext) * 1.38f + 15.f);
        std::uint8_t ids[3]{0, 1, 2};
        std::vector<int> used;
        while (used.size() < 3) {
            const int idx = rng_.rangeInt(0, 5);
            if (std::find(used.begin(), used.end(), idx) == used.end()) {
                ids[used.size()] = static_cast<std::uint8_t>(idx);
                used.push_back(idx);
            }
        }
        net_.sendLevelUpOffer(slot, ids[0], ids[1], ids[2]);
        addFloat("P" + std::to_string(slot + 1) + " LEVEL UP!", rp.pos + sf::Vector2f{0.f, -28.f}, slotColor(slot), 16);
    }

    void applyUpgradeToPlayer(Player& target, int id) {
        switch (id) {
            case 0: target.attack += 6; target.critChance = std::min(0.6f, target.critChance + 0.05f); break;
            case 1: target.maxHp += 22; target.hp = target.maxHp; break;
            case 2: target.moveSpeed *= 1.12f; target.dashMaxCooldown = std::max(0.45f, target.dashMaxCooldown * 0.82f); break;
            case 3: {
                target.knifeReach += 12.f;
                const auto gi = static_cast<std::size_t>(std::clamp(target.currentGun, 0, 3));
                const GunDef gd = getGuns()[gi];
                const int tot = std::min(gd.maxMag + gd.maxReserve, target.gunAmmo[gi] + target.gunReserve[gi] + 6);
                target.gunAmmo[gi] = std::min(gd.maxMag, tot);
                target.gunReserve[gi] = std::max(0, tot - target.gunAmmo[gi]);
                target.ammo = target.gunAmmo[gi];
                target.reserveAmmo = target.gunReserve[gi];
                break;
            }
            case 4: target.potions += 2; hauntAlert_ = std::max(0, hauntAlert_ - 1); break;
            case 5: {
                const auto gi = static_cast<std::size_t>(std::clamp(target.currentGun, 0, 3));
                const GunDef gd = getGuns()[gi];
                target.gunAmmo[gi] = gd.maxMag;
                target.gunReserve[gi] = gd.maxReserve;
                target.ammo = gd.maxMag;
                target.reserveAmmo = gd.maxReserve;
                target.gold += 25;
                break;
            }
            default: break;
        }
    }

    void pickUpgrade(int idx) {
        if (idx < 0 || idx >= static_cast<int>(currentUpgrades_.size())) return;
        const int id = currentUpgrades_[static_cast<std::size_t>(idx)].id;
        if (net_.role == NetRole::Client) {
            net_.sendLevelUpPick(static_cast<std::uint8_t>(id));
            audio_.play(Sfx::Coin, 62.f, 1.25f, false);
            spawnBurst(localOp().pos, {255, 226, 98}, 22, 145.f, true);
            mode_ = GameMode::Playing;
            return;
        }
        applyUpgradeToPlayer(player_, id);
        audio_.play(Sfx::Coin, 62.f, 1.25f, false);
        spawnBurst(player_.pos, {255, 226, 98}, 22, 145.f, true);
        mode_ = GameMode::Playing;
    }

    void spawnParticle(const sf::Vector2f& pos, const sf::Vector2f& vel, float size, float life, sf::Color c, bool add) {
        if (particles_.size() > 320) return;
        particles_.push_back({pos, vel, size, life, life, c, add});
    }

    void spawnBurst(const sf::Vector2f& pos, sf::Color c, int count, float speed, bool add) {
        for (int i = 0; i < count; ++i) {
            const float a = rng_.rangeFloat(0.f, 2.f * PI);
            const float s = rng_.rangeFloat(speed * 0.35f, speed);
            spawnParticle(pos, {std::cos(a) * s, std::sin(a) * s}, rng_.rangeFloat(2.2f, 4.8f),
                          rng_.rangeFloat(0.22f, 0.48f), c, add);
        }
    }

    void addFloat(const std::string& text, const sf::Vector2f& pos, sf::Color c, unsigned int size) {
        floats_.push_back({text, pos, {rng_.rangeFloat(-10.f, 10.f), -42.f}, 0.72f, 0.72f, c, size});
    }

    // ------------------------------------------------------------------ Rendering
    void render() {
        window_.clear(dungeon_.biome.bg);

        sf::Vector2f viewCenter = camPos_;
        if (mode_ == GameMode::Title) {
            // Gentle atmospheric camera orbit around starting room
            viewCenter = dungeon_.playerSpawn + sf::Vector2f{std::cos(globalTime_ * 0.35f) * 32.f, std::sin(globalTime_ * 0.28f) * 20.f};
        }
        sf::Vector2f shake{0.f, 0.f};
        if (shakePower_ > 0.2f) {
            shake = {rng_.rangeFloat(-shakePower_, shakePower_), rng_.rangeFloat(-shakePower_, shakePower_)};
        }
        worldView_.setCenter(viewCenter + shake);
        window_.setView(worldView_);

        drawTiles();
        drawFloorDecals();
        drawShellCasings();
        drawDeadBodies();
        drawRuneRings();
        drawVisionCones();
        drawSoundRipples();
        drawProps();
        drawBombs();
        drawPickups();
        drawAfterImages();
        drawEnemies();
        drawLaserSight();
        drawPlayer();
        if (net_.role != NetRole::Solo) drawPartners();
        drawSlashes();
        drawProjectiles();
        drawShockwaves();
        drawParticles();
        drawAmbientMotes();
        drawDynamicLightmap();
        drawBloomPass();
        drawEnemyAwarenessIcons();
        drawFloatingTexts();
        drawGoalIndicator();

        window_.setView(uiView_);
        if (mode_ == GameMode::Playing || mode_ == GameMode::Paused || mode_ == GameMode::LevelUp || mode_ == GameMode::Shop) {
            drawHud();
            drawMinimap();
            // On-screen Pause button (||) clickable on desktop & tappable on Android!
            if (mode_ == GameMode::Playing) {
                sf::RectangleShape pb(hudPauseRect_.size);
                pb.setPosition(hudPauseRect_.position);
                pb.setFillColor({16, 16, 26, 215});
                pb.setOutlineThickness(2.f);
                pb.setOutlineColor({118, 242, 255, 200});
                window_.draw(pb);
                sf::RectangleShape b1({6.f, 20.f}), b2({6.f, 20.f});
                b1.setPosition({hudPauseRect_.position.x + 13.f, hudPauseRect_.position.y + 12.f});
                b2.setPosition({hudPauseRect_.position.x + 25.f, hudPauseRect_.position.y + 12.f});
                b1.setFillColor({235, 242, 255});
                b2.setFillColor({235, 242, 255});
                window_.draw(b1);
                window_.draw(b2);
            }
        }
        if (hauntAlert_ >= 3) {
            const float pulse = (std::sin(globalTime_ * 4.5f) * 0.5f + 0.5f) * 32.f;
            sf::RectangleShape lockVig({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
            lockVig.setFillColor(sf::Color::Transparent);
            lockVig.setOutlineThickness(-12.f);
            lockVig.setOutlineColor({200, 24, 34, static_cast<std::uint8_t>(26 + pulse)});
            window_.draw(lockVig);
        }
        if (damageVignette_ > 0.01f) {
            sf::RectangleShape vig({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
            vig.setFillColor({200, 24, 34, static_cast<std::uint8_t>(damageVignette_ * 78.f)});
            window_.draw(vig);
        }
        if (mode_ == GameMode::Title) drawTitleOverlay();
        else if (mode_ == GameMode::LevelUp) drawLevelUpOverlay();
        else if (mode_ == GameMode::Shop) drawShopOverlay();
        else if (mode_ == GameMode::TouchLayout) drawTouchLayoutOverlay();
        else if (mode_ == GameMode::Paused) drawPausedOverlay();
        else if (mode_ == GameMode::GameOver) drawGameOverOverlay();

        if (TouchControls::enabled() && mode_ == GameMode::Playing) {
            touch_.draw(window_, assets_.hasFont ? &assets_.font : nullptr);
        }

        drawCrosshair();
        window_.display();
    }

    void drawTiles() {
        const auto& bt = assets_.biomeTiles[static_cast<std::size_t>((floor_ - 1) % 4)];
        const sf::Vector2f c = worldView_.getCenter();
        const int x0 = std::max(0, static_cast<int>((c.x - VIEW_W * 0.5f) / TILE_SIZE) - 1);
        const int x1 = std::min(MAP_W - 1, static_cast<int>((c.x + VIEW_W * 0.5f) / TILE_SIZE) + 1);
        const int y0 = std::max(0, static_cast<int>((c.y - VIEW_H * 0.5f) / TILE_SIZE) - 1);
        const int y1 = std::min(MAP_H - 1, static_cast<int>((c.y + VIEW_H * 0.5f) / TILE_SIZE) + 1);

        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const TileType t = dungeon_.getTile(x, y);
                if (t == TileType::Void) continue;
                const float px = static_cast<float>(x * TILE_SIZE);
                const float py = static_cast<float>(y * TILE_SIZE);

                switch (t) {
                    case TileType::Floor:
                    case TileType::FloorAlt: {
                        sf::Sprite sp(bt.floor[dungeon_.getTileVariant(x, y)]);
                        sp.setPosition({px, py});
                        window_.draw(sp);
                        // Ambient occlusion shadow below front walls & pillars
                        if (dungeon_.getTile(x, y - 1) == TileType::Wall || dungeon_.getTile(x, y - 1) == TileType::Pillar) {
                            sf::RectangleShape ao({static_cast<float>(TILE_SIZE), 9.f});
                            ao.setPosition({px, py});
                            ao.setFillColor({0, 0, 0, 82});
                            window_.draw(ao);
                        }
                        if (dungeon_.getTile(x - 1, y) == TileType::Wall || dungeon_.getTile(x - 1, y) == TileType::WallTop) {
                            sf::RectangleShape ao({5.f, static_cast<float>(TILE_SIZE)});
                            ao.setPosition({px, py});
                            ao.setFillColor({0, 0, 0, 48});
                            window_.draw(ao);
                        }
                        break;
                    }
                    case TileType::Wall: {
                        sf::Sprite sp(bt.wallFront);
                        sp.setPosition({px, py});
                        window_.draw(sp);
                        break;
                    }
                    case TileType::WallTop: {
                        sf::Sprite sp(bt.wallTop);
                        sp.setPosition({px, py});
                        window_.draw(sp);
                        break;
                    }
                    case TileType::Pillar: {
                        sf::Sprite floorSp(bt.floor[0]);
                        floorSp.setPosition({px, py});
                        window_.draw(floorSp);
                        sf::Sprite pSp(bt.pillar);
                        pSp.setPosition({px, py});
                        window_.draw(pSp);
                        break;
                    }
                    case TileType::StairsLocked:
                    case TileType::StairsOpen: {
                        sf::Sprite sp(t == TileType::StairsOpen ? bt.stairsOpen : bt.stairsLocked);
                        sp.setPosition({px, py});
                        window_.draw(sp);
                        break;
                    }
                    default: break;
                }
            }
        }

        // Storytelling skulls & bones
        for (const auto& fp : dungeon_.props) {
            sf::Sprite sp(fp.kind == 0 ? assets_.skullTex : assets_.bonesTex);
            const auto sz = sp.getTexture().getSize();
            sp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
            sp.setPosition(fp.pos);
            sp.setColor({235, 228, 218, 215});
            window_.draw(sp);
        }

        // Animated wrought-iron wall torches
        for (const auto& torch : dungeon_.torches) {
            sf::RectangleShape bracket({4.f, 10.f});
            bracket.setOrigin({2.f, 5.f});
            bracket.setPosition(torch.pos);
            bracket.setFillColor({56, 48, 46});
            window_.draw(bracket);

            sf::RectangleShape cup({8.f, 3.f});
            cup.setOrigin({4.f, 1.5f});
            cup.setPosition(torch.pos + sf::Vector2f{0.f, -3.f});
            cup.setFillColor({82, 68, 56});
            window_.draw(cup);

            const float flick = 1.f + std::sin(globalTime_ * 15.f + torch.phase) * 0.24f;
            if (torch.lit) {
                sf::CircleShape outer(4.6f * flick);
                outer.setOrigin({outer.getRadius(), outer.getRadius()});
                outer.setPosition(torch.pos + sf::Vector2f{0.f, -6.f});
                outer.setFillColor(torch.color);
                window_.draw(outer);

                sf::CircleShape inner(2.2f * flick);
                inner.setOrigin({inner.getRadius(), inner.getRadius()});
                inner.setPosition(torch.pos + sf::Vector2f{0.f, -5.5f});
                inner.setFillColor({255, 248, 198});
                window_.draw(inner);
            } else {
                // Extinguished charred torch stub
                sf::CircleShape ember(2.f);
                ember.setOrigin({2.f, 2.f});
                ember.setPosition(torch.pos + sf::Vector2f{0.f, -4.5f});
                ember.setFillColor({78, 52, 48, 190});
                window_.draw(ember);
            }
        }
    }

    void drawVisionCones() {
        constexpr int rays = 14;
        const float lightMult = 0.52f + player_.lightExposure * 0.62f;

        for (const auto& ep : enemies_) {
            const Enemy& e = *ep;
            if (e.kind == EnemyKind::Warden) continue;
            if (distSq(e.pos, worldView_.getCenter()) > 560.f * 560.f) continue;

            const float range = e.visionRange * lightMult;
            sf::Color coneCol = e.alerted ? sf::Color{255, 58, 52, 62}
                              : (e.suspicion > 0.1f || e.investigating) ? sf::Color{255, 206, 56, 58}
                              : sf::Color{218, 196, 132, 34};
            sf::Color edgeCol = coneCol;
            edgeCol.a = static_cast<std::uint8_t>(std::min(150, coneCol.a + 48));

            sf::VertexArray fan(sf::PrimitiveType::TriangleFan);
            fan.append({e.pos, coneCol});
            sf::VertexArray border(sf::PrimitiveType::LineStrip);
            for (int i = 0; i <= rays; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(rays) - 0.5f;
                const float ang = e.facingAngle + t * (e.visionHalfAngle * 2.f);
                const sf::Vector2f hit = dungeon_.castRay(e.pos, ang, range);
                sf::Color tipCol = coneCol;
                tipCol.a = static_cast<std::uint8_t>(coneCol.a * 0.3f);
                fan.append({hit, tipCol});
                border.append({hit, edgeCol});
            }
            window_.draw(fan);
            window_.draw(border);
        }
    }

    void drawSoundRipples() {
        for (const auto& sr : soundRipples_) {
            const float a = std::clamp(sr.life / sr.maxLife, 0.f, 1.f);
            sf::CircleShape ring(sr.radius);
            ring.setOrigin({sr.radius, sr.radius});
            ring.setPosition(sr.pos);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(1.6f);
            sf::Color c = sr.color;
            c.a = static_cast<std::uint8_t>(a * 140.f);
            ring.setOutlineColor(c);
            window_.draw(ring, sf::RenderStates(sf::BlendAdd));
        }
    }

    void drawDeadBodies() {
        for (const auto& c : dungeon_.corpses) {
            if (c.hidden) {
                // Wrapped dark shroud bundle
                sf::CircleShape shroud(10.f);
                shroud.setScale({1.35f, 0.72f});
                shroud.setOrigin({10.f, 10.f});
                shroud.setPosition(c.pos);
                shroud.setFillColor({18, 18, 28, 165});
                shroud.setOutlineThickness(1.f);
                shroud.setOutlineColor({58, 62, 82, 160});
                window_.draw(shroud);
                continue;
            }
            const sf::Texture& tex = (c.kind == EnemyKind::Slime) ? assets_.slimeTex
                                   : (c.kind == EnemyKind::Skeleton) ? assets_.skeletonTex
                                   : (c.kind == EnemyKind::Imp) ? assets_.impTex
                                                                  : assets_.bruteTex;
            sf::Sprite sp(tex);
            const auto sz = tex.getSize();
            sp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
            sp.setPosition(c.pos);
            sp.setRotation(sf::degrees(c.facingLeft ? -82.f : 82.f));
            sp.setScale({0.48f, 0.36f});
            sp.setColor(c.discovered ? sf::Color{178, 118, 118, 225} : sf::Color{126, 120, 128, 215});
            window_.draw(sp);

            const Player& local = localOp();
            if (!local.carryingBody && distSq(local.pos, c.pos) < 52.f * 52.f) {
                drawWorldText("[E] CARRY BODY", c.pos + sf::Vector2f{0.f, -18.f}, {255, 224, 128}, 11);
            }
        }
    }

    // Always-on tactical aim guide line showing optimal range, falloff zone, and target lock!
    void drawLaserSight() {
        const Player& local = localOp();
        if (mode_ != GameMode::Playing || local.carryingBody) return;
        const GunDef gun = getGuns()[static_cast<std::size_t>(local.currentGun % 4)];
        const float ang = std::atan2(local.aimDir.y, local.aimDir.x);
        const sf::Vector2f start = local.pos + local.aimDir * 14.f;
        const sf::Vector2f wallHit = dungeon_.castRay(start, ang, gun.maxRange);
        float maxD = length(wallHit - start);

        // Check if laser intersects an enemy
        bool locked = false;
        for (const auto& ep : enemies_) {
            const sf::Vector2f toE = ep->pos - start;
            const float proj = toE.x * local.aimDir.x + toE.y * local.aimDir.y;
            if (proj > 0.f && proj < maxD) {
                const sf::Vector2f closest = start + local.aimDir * proj;
                if (length(closest - ep->pos) <= ep->halfSize.x + 4.f) {
                    maxD = proj;
                    locked = true;
                }
            }
        }

        const float optEnd = std::min(maxD, gun.optRange);
        const sf::Vector2f pOpt = start + local.aimDir * optEnd;
        const sf::Vector2f pEnd = start + local.aimDir * maxD;

        const std::uint8_t baseA = local.sneaking ? 185 : 105;
        const sf::Color optCol = (local.ammo == 0) ? sf::Color{255, 78, 72, baseA}
                               : locked ? sf::Color{92, 255, 198, 225}
                                        : sf::Color{110, 242, 188, baseA};
        const sf::Color farCol{255, 178, 72, static_cast<std::uint8_t>(baseA * 0.72f)};

        sf::VertexArray line(sf::PrimitiveType::Lines);
        line.append({start, optCol});
        line.append({pOpt, optCol});
        if (maxD > gun.optRange) {
            line.append({pOpt, farCol});
            line.append({pEnd, {255, 92, 72, static_cast<std::uint8_t>(baseA * 0.25f)}});
        }
        window_.draw(line, sf::RenderStates(sf::BlendAdd));

        // Optimal range tick dot
        if (maxD >= gun.optRange - 1.f) {
            sf::CircleShape tick(2.4f);
            tick.setOrigin({2.4f, 2.4f});
            tick.setPosition(pOpt);
            tick.setFillColor({255, 224, 96, baseA});
            window_.draw(tick, sf::RenderStates(sf::BlendAdd));
        }

        // Target lock diamond on enemy or wall tip
        sf::CircleShape tip(locked ? 4.5f : 2.6f, locked ? 4 : 8);
        tip.setOrigin({tip.getRadius(), tip.getRadius()});
        tip.setPosition(pEnd);
        tip.setFillColor(locked ? sf::Color{92, 255, 214, 210} : sf::Color{255, 228, 148, baseA});
        window_.draw(tip, sf::RenderStates(sf::BlendAdd));
    }

    void drawEnemyAwarenessIcons() {
        for (const auto& ep : enemies_) {
            const Enemy& e = *ep;
            if (e.kind == EnemyKind::Warden) continue;
            const sf::Vector2f top = e.pos + sf::Vector2f{0.f, -e.halfSize.y - 18.f};

            if (distSq(e.pos, player_.pos) < (player_.knifeReach + 24.f) * (player_.knifeReach + 24.f)) {
                if (isBehindEnemy(player_.pos, e)) {
                    drawWorldText("[RMB] BACKSTAB!", top + sf::Vector2f{0.f, -11.f}, {92, 255, 224}, 11);
                }
            }
            if (e.runningToAlarm && e.targetAlarmIdx >= 0 &&
                static_cast<std::size_t>(e.targetAlarmIdx) < dungeon_.alarms.size()) {
                const sf::Vector2f ap = dungeon_.alarms[static_cast<std::size_t>(e.targetAlarmIdx)].pos;
                sf::VertexArray line(sf::PrimitiveType::Lines);
                line.append({e.pos, {255, 62, 52, 160}});
                line.append({ap, {255, 178, 62, 90}});
                window_.draw(line, sf::RenderStates(sf::BlendAdd));
                drawWorldText("TO ALARM!", top + sf::Vector2f{0.f, -12.f}, {255, 78, 52}, 12);
            } else if (e.alerted) {
                drawWorldText("!", top, {255, 72, 62}, 15);
            } else if (e.suspicion > 0.05f || e.investigating) {
                drawWorldText("?", top, {255, 224, 72}, 14);
                const float bw = 20.f;
                sf::RectangleShape bg({bw, 3.f});
                bg.setPosition({e.pos.x - bw * 0.5f, top.y + 8.f});
                bg.setFillColor({20, 16, 22, 220});
                window_.draw(bg);
                sf::RectangleShape fg({bw * std::clamp(e.suspicion, 0.f, 1.f), 3.f});
                fg.setPosition(bg.getPosition());
                fg.setFillColor({255, 208, 56});
                window_.draw(fg);
            }
        }
    }

    void drawFloorDecals() {
        for (const auto& d : dungeon_.decals) {
            if (d.shape == 2) {
                sf::RectangleShape plank({d.radius * 2.f, 3.f});
                plank.setOrigin({d.radius, 1.5f});
                plank.setPosition(d.pos);
                plank.setRotation(sf::degrees(d.angle));
                plank.setFillColor(d.color);
                window_.draw(plank);
            } else {
                sf::CircleShape blob(d.radius);
                blob.setScale({1.15f, 0.72f});
                blob.setOrigin({d.radius, d.radius});
                blob.setPosition(d.pos);
                blob.setRotation(sf::degrees(d.angle));
                blob.setFillColor(d.color);
                window_.draw(blob);
            }
        }
    }

    void drawRuneRings() {
        // Rotating arcane rune ring on unlocked stairs
        if (dungeon_.stairsUnlocked) {
            const float r = 24.f + std::sin(globalTime_ * 4.f) * 2.f;
            sf::CircleShape ring(r, 8);
            ring.setOrigin({r, r});
            ring.setPosition(dungeon_.stairsWorld);
            ring.setRotation(sf::degrees(globalTime_ * 42.f));
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f);
            ring.setOutlineColor({118, 246, 255, 165});
            window_.draw(ring, sf::RenderStates(sf::BlendAdd));
        }

        // Boss arena center sigil
        if (dungeon_.isBossFloor && dungeon_.rooms.size() >= 2) {
            const sf::Vector2f bc = dungeon_.rooms[1].centerWorld();
            sf::CircleShape outer(76.f, 12);
            outer.setOrigin({76.f, 76.f});
            outer.setPosition(bc);
            outer.setRotation(sf::degrees(globalTime_ * 10.f));
            outer.setFillColor(sf::Color::Transparent);
            outer.setOutlineThickness(2.f);
            outer.setOutlineColor({255, 92, 42, 72});
            window_.draw(outer, sf::RenderStates(sf::BlendAdd));

            sf::CircleShape inner(52.f, 6);
            inner.setOrigin({52.f, 52.f});
            inner.setPosition(bc);
            inner.setRotation(sf::degrees(-globalTime_ * 16.f));
            inner.setFillColor(sf::Color::Transparent);
            inner.setOutlineThickness(1.5f);
            inner.setOutlineColor({255, 178, 62, 58});
            window_.draw(inner, sf::RenderStates(sf::BlendAdd));
        }
    }

    void drawProps() {
        // 1) Floor-themed Castle Furniture & Ambient Motion (Knights, Clocks, Banners, Tables, Bookshelves, Tombs)
        for (const auto& f : dungeon_.furniture) {
            if (f.awakened && f.kind == FurnitureKind::KnightStatue) continue;
            if (distSq(f.pos, camPos_) > 620.f * 620.f) continue;

            if (f.kind == FurnitureKind::Banner) {
                const float sway = std::sin(globalTime_ * 2.2f + f.phase) * 4.5f;
                sf::Sprite sp(assets_.bannerTex);
                sp.setOrigin({8.f, 2.f});
                sp.setPosition(f.pos + sf::Vector2f{0.f, -18.f});
                sp.setRotation(sf::degrees(sway));
                window_.draw(sp);
                continue;
            }
            if (f.kind == FurnitureKind::KnightStatue) {
                sf::CircleShape sh(11.f);
                sh.setScale({1.1f, 0.42f});
                sh.setOrigin({11.f, 11.f});
                sh.setPosition(f.pos + sf::Vector2f{0.f, 12.f});
                sh.setFillColor({0, 0, 0, 110});
                window_.draw(sh);
                sf::Sprite sp(assets_.knightStatueTex);
                const auto ksz = assets_.knightStatueTex.getSize();
                sp.setOrigin({ksz.x * 0.5f, ksz.y * 0.65f});
                sp.setScale({0.5f, 0.5f});
                sp.setPosition(f.pos);
                window_.draw(sp);
                // Animated flickering visor eyes (amber when close, crimson if about to awaken!)
                if (f.awakenGlow > 0.05f || hauntAlert_ >= 3) {
                    const float flick = 0.65f + 0.35f * std::sin(globalTime_ * 9.f + f.phase);
                    const sf::Color eyeCol = f.canAwaken
                        ? sf::Color{255, 68, 52, static_cast<std::uint8_t>(220.f * std::max(f.awakenGlow, hauntAlert_ >= 3 ? 0.9f : 0.f) * flick)}
                        : sf::Color{255, 198, 86, static_cast<std::uint8_t>(160.f * f.awakenGlow * flick)};
                    sf::RectangleShape visor({6.f, 2.f});
                    visor.setOrigin({3.f, 1.f});
                    visor.setPosition(f.pos + sf::Vector2f{0.f, -14.f});
                    visor.setFillColor(eyeCol);
                    window_.draw(visor, sf::RenderStates(sf::BlendAdd));
                }
                continue;
            }
            if (f.kind == FurnitureKind::GrandClock) {
                sf::Sprite sp(assets_.clockTex);
                sp.setOrigin({9.f, 20.f});
                sp.setPosition(f.pos);
                window_.draw(sp);
                // Live swinging brass pendulum!
                const float swing = std::sin(globalTime_ * 3.14f + f.phase) * 2.2f;
                sf::RectangleShape rod({1.f, 8.f});
                rod.setPosition(f.pos + sf::Vector2f{-0.5f, -5.f});
                rod.setRotation(sf::degrees(swing * 8.f));
                rod.setFillColor({218, 178, 82});
                window_.draw(rod);
                sf::CircleShape bob(2.f);
                bob.setOrigin({2.f, 2.f});
                bob.setPosition(f.pos + sf::Vector2f{swing, 3.f});
                bob.setFillColor({255, 224, 112});
                window_.draw(bob);
                continue;
            }
            if (f.kind == FurnitureKind::Table) {
                sf::Sprite sp(assets_.tableTex);
                sp.setOrigin({16.f, 10.f});
                sp.setPosition(f.pos);
                window_.draw(sp);
                // Flickering table candle flame!
                const float flick = 2.6f + std::sin(globalTime_ * 14.f + f.phase) * 0.7f;
                sf::CircleShape fl(flick);
                fl.setOrigin({flick, flick});
                fl.setPosition(f.pos + sf::Vector2f{0.f, -9.f});
                fl.setFillColor({255, 206, 98, 220});
                window_.draw(fl, sf::RenderStates(sf::BlendAdd));
                continue;
            }
            const sf::Texture& ft = (f.kind == FurnitureKind::Bookshelf) ? assets_.bookshelfTex : assets_.sarcophagusTex;
            sf::Sprite sp(ft);
            const auto fsz = ft.getSize();
            sp.setOrigin({fsz.x * 0.5f, fsz.y * 0.5f});
            sp.setPosition(f.pos);
            window_.draw(sp);
        }

        // 2) Glowing Manor Lore Chronicle Notes ([E] to read story!)
        const Player& localForLore = localOp();
        for (const auto& ln : dungeon_.loreNotes) {
            if (ln.read) continue;
            const float bob = std::sin(globalTime_ * 3.5f) * 2.5f;
            sf::CircleShape glow(11.f);
            glow.setOrigin({11.f, 11.f});
            glow.setPosition(ln.pos + sf::Vector2f{0.f, bob});
            glow.setFillColor({255, 214, 112, 65});
            window_.draw(glow, sf::RenderStates(sf::BlendAdd));
            sf::Sprite sp(assets_.loreNoteTex);
            sp.setOrigin({8.f, 8.f});
            sp.setPosition(ln.pos + sf::Vector2f{0.f, bob});
            window_.draw(sp);
            if (distSq(localForLore.pos, ln.pos) < 56.f * 56.f) {
                drawWorldText("[E] READ LORE", ln.pos + sf::Vector2f{0.f, -20.f}, {255, 232, 128}, 11);
            }
        }

        // Glowing Elemental / Magic Sword Pedestals!
        for (const auto& swp : dungeon_.swordPickups) {
            if (swp.collected) continue;
            const auto sid = static_cast<std::size_t>(std::clamp<int>(swp.swordId, 1, 4));
            const SwordDef sw = getSwords()[sid];
            const float bob = std::sin(globalTime_ * 3.8f + swp.pos.x * 0.05f) * 3.5f;
            sf::CircleShape halo(16.f + std::sin(globalTime_ * 4.5f) * 2.5f);
            halo.setOrigin({halo.getRadius(), halo.getRadius()});
            halo.setPosition(swp.pos);
            halo.setFillColor({sw.arcColor.r, sw.arcColor.g, sw.arcColor.b, 65});
            halo.setOutlineThickness(1.5f);
            halo.setOutlineColor({sw.arcColor.r, sw.arcColor.g, sw.arcColor.b, 175});
            window_.draw(halo, sf::RenderStates(sf::BlendAdd));

            sf::Sprite sp(assets_.swordTexSet[sid]);
            const auto sz = assets_.swordTexSet[sid].getSize();
            sp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
            sp.setPosition(swp.pos + sf::Vector2f{0.f, -6.f + bob});
            sp.setRotation(sf::degrees(-38.f + std::sin(globalTime_ * 2.2f) * 6.f));
            sp.setScale({0.62f, 0.62f});
            window_.draw(sp);

            if (distSq(localForLore.pos, swp.pos) < 62.f * 62.f) {
                drawWorldText("[E] TAKE " + sw.name, swp.pos + sf::Vector2f{0.f, -26.f}, sw.arcColor, 12);
            }
        }

        for (const auto& c : dungeon_.crates) {
            if (c.broken) continue;
            sf::CircleShape sh(10.f);
            sh.setScale({1.15f, 0.45f});
            sh.setOrigin({10.f, 10.f});
            sh.setPosition(c.pos + sf::Vector2f{0.f, 10.f});
            sh.setFillColor({0, 0, 0, 92});
            window_.draw(sh);

            sf::Sprite sp(assets_.crateTex);
            sp.setOrigin({12.f, 12.f});
            sp.setPosition(c.pos);
            window_.draw(sp);
        }

        for (const auto& ch : dungeon_.chests) {
            sf::CircleShape sh(12.f);
            sh.setScale({1.2f, 0.45f});
            sh.setOrigin({12.f, 12.f});
            sh.setPosition(ch.pos + sf::Vector2f{0.f, 10.f});
            sh.setFillColor({0, 0, 0, 96});
            window_.draw(sh);

            sf::Sprite sp(ch.opened ? assets_.chestOpenTex : assets_.chestClosedTex);
            sp.setOrigin({13.f, 11.f});
            sp.setPosition(ch.pos);
            window_.draw(sp);

            const Player& local = localOp();
            if (!ch.opened && distSq(local.pos, ch.pos) < 56.f * 56.f) {
                drawWorldText("[E] OPEN", ch.pos + sf::Vector2f{0.f, -22.f}, {255, 232, 128}, 12);
            } else if (!ch.opened && ch.hasKey) {
                const float bob = std::sin(globalTime_ * 4.5f) * 3.f;
                sf::Sprite k(assets_.keyTex);
                k.setOrigin({9.f, 9.f});
                k.setScale({0.78f, 0.78f});
                k.setPosition(ch.pos + sf::Vector2f{0.f, -20.f + bob});
                window_.draw(k);
            }
        }

        for (const auto& sh : dungeon_.shrines) {
            sf::CircleShape gsh(13.f);
            gsh.setScale({1.2f, 0.45f});
            gsh.setOrigin({13.f, 13.f});
            gsh.setPosition(sh.pos + sf::Vector2f{0.f, 11.f});
            gsh.setFillColor({0, 0, 0, 96});
            window_.draw(gsh);

            sf::Sprite sp(assets_.shrineTex);
            sp.setOrigin({14.f, 14.f});
            sp.setPosition(sh.pos);
            if (sh.used) sp.setColor({150, 150, 165});
            window_.draw(sp);

            const Player& local = localOp();
            if (!sh.used && distSq(local.pos, sh.pos) < 62.f * 62.f) {
                drawWorldText("[E] HEAL", sh.pos + sf::Vector2f{0.f, -24.f}, {126, 255, 214}, 12);
            }
        }

        // Shadow Closets / Wardrobes for stashing dead bodies!
        for (const auto& cl : dungeon_.closets) {
            sf::CircleShape gsh(13.f);
            gsh.setScale({1.25f, 0.45f});
            gsh.setOrigin({13.f, 13.f});
            gsh.setPosition(cl.pos + sf::Vector2f{0.f, 13.f});
            gsh.setFillColor({0, 0, 0, 108});
            window_.draw(gsh);

            sf::Sprite sp(assets_.closetTex);
            sp.setOrigin({14.f, 15.f});
            sp.setPosition(cl.pos);
            window_.draw(sp);

            const Player& local = localOp();
            if (local.carryingBody && distSq(local.pos, cl.pos) < 62.f * 62.f) {
                drawWorldText("[E] STASH BODY (+15G)", cl.pos + sf::Vector2f{0.f, -25.f}, {118, 255, 198}, 12);
            } else if (cl.storedBodies > 0 && distSq(local.pos, cl.pos) < 52.f * 52.f) {
                drawWorldText("STASHED x" + std::to_string(cl.storedBodies), cl.pos + sf::Vector2f{0.f, -24.f}, {168, 178, 198}, 11);
            }
        }

        // Manor Alarm Switch Panels (enemies sprint here when they spot a body!)
        for (const auto& al : dungeon_.alarms) {
            sf::Sprite sp(al.active ? assets_.alarmOnTex : assets_.alarmOffTex);
            sp.setOrigin({11.f, 12.f});
            sp.setPosition(al.pos);
            window_.draw(sp);

            if (al.active) {
                const float pulse = 0.5f + 0.5f * std::sin(globalTime_ * 12.f);
                sf::CircleShape beacon(18.f + pulse * 10.f);
                beacon.setOrigin({beacon.getRadius(), beacon.getRadius()});
                beacon.setPosition(al.pos + sf::Vector2f{0.f, -8.f});
                beacon.setFillColor({255, 42, 38, static_cast<std::uint8_t>(45 + pulse * 65)});
                window_.draw(beacon, sf::RenderStates(sf::BlendAdd));

                const Player& local = localOp();
                if (!local.carryingBody && distSq(local.pos, al.pos) < 64.f * 64.f) {
                    drawWorldText("[E] ALARM OFF (+20G)", al.pos + sf::Vector2f{0.f, -26.f}, {96, 255, 204}, 12);
                } else {
                    drawWorldText("ALARM!", al.pos + sf::Vector2f{0.f, -24.f}, {255, 72, 62}, 11);
                }
            }
        }
    }

    void drawBombs() {
        for (const auto& b : bombs_) {
            const float u = 1.f - std::clamp(b.fuse / b.maxFuse, 0.f, 1.f);
            // Subtle danger radius ring
            sf::CircleShape ring(122.f * (0.25f + 0.75f * u));
            ring.setOrigin({ring.getRadius(), ring.getRadius()});
            ring.setPosition(b.pos);
            ring.setFillColor({255, 62, 42, static_cast<std::uint8_t>(18 + 30 * u)});
            ring.setOutlineThickness(1.4f);
            ring.setOutlineColor({255, 118, 52, static_cast<std::uint8_t>(65 + 110 * u)});
            window_.draw(ring);

            sf::Sprite sp(assets_.bombTex);
            sp.setOrigin({8.f, 8.f});
            sp.setPosition(b.pos);
            window_.draw(sp);

            // Blinking red fuse LED
            if (std::sin(globalTime_ * (12.f + u * 28.f)) > 0.f) {
                sf::CircleShape led(3.5f);
                led.setOrigin({3.5f, 3.5f});
                led.setPosition(b.pos + sf::Vector2f{0.f, -2.f});
                led.setFillColor({255, 52, 42});
                window_.draw(led, sf::RenderStates(sf::BlendAdd));
            }
        }
    }

    void drawPickups() {
        for (const auto& p : pickups_) {
            const float bob = std::sin(globalTime_ * 6.f + p.pos.x * 0.1f) * 2.5f;
            if (p.kind == PickupKind::Xp) {
                sf::CircleShape orb(4.2f);
                orb.setOrigin({4.2f, 4.2f});
                orb.setPosition(p.pos + sf::Vector2f{0.f, bob});
                orb.setFillColor({108, 232, 255});
                orb.setOutlineThickness(1.f);
                orb.setOutlineColor({220, 255, 255});
                window_.draw(orb);
            } else {
                const sf::Texture& tex = (p.kind == PickupKind::Gold) ? assets_.coinTex
                                       : (p.kind == PickupKind::Potion) ? assets_.potionTex
                                       : (p.kind == PickupKind::Ammo) ? assets_.ammoTex
                                                                        : assets_.keyTex;
                sf::Sprite sp(tex);
                const auto sz = tex.getSize();
                sp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
                sp.setPosition(p.pos + sf::Vector2f{0.f, bob});
                window_.draw(sp);
            }
        }
    }

    void drawAfterImages() {
        for (const auto& ai : afterImages_) {
            sf::Sprite sp(assets_.playerTex);
            const auto sz = assets_.playerTex.getSize();
            sp.setOrigin({sz.x * 0.5f, sz.y * 0.58f});
            sp.setPosition(ai.pos);
            sp.setScale({ai.facingLeft ? -0.54f : 0.54f, 0.54f});
            const float a = (ai.life / ai.maxLife) * 145.f;
            sp.setColor({110, 230, 255, static_cast<std::uint8_t>(a)});
            window_.draw(sp);
        }
    }

    static float reloadAnimPhase(float timer, float duration) {
        if (duration <= 0.001f || timer <= 0.f) return 1.f;
        return 1.f - std::clamp(timer / duration, 0.f, 1.f);
    }

    void spawnEmptyMagDrop(const sf::Vector2f& pos, const sf::Vector2f& aimDir, bool facingLeft) {
        const sf::Vector2f side{-aimDir.y, aimDir.x};
        const float dropSign = facingLeft ? -1.f : 1.f;
        if (shells_.size() < 56) {
            shells_.push_back({pos + aimDir * 5.f + sf::Vector2f{0.f, 4.f},
                               side * (dropSign * 38.f) + sf::Vector2f{0.f, 52.f},
                               0.f, dropSign * 540.f, 1.15f});
        }
        spawnParticle(pos + aimDir * 7.f + sf::Vector2f{0.f, 5.f},
                      {rng_.rangeFloat(-20.f, 20.f), rng_.rangeFloat(14.f, 32.f)},
                      3.2f, 0.34f, {196, 178, 128, 185}, false);
    }

    void toggleWeaponMode() {
        Player& me = localOp();
        me.holdingSword = !me.holdingSword;
        audio_.play(Sfx::Swap, 50.f, me.holdingSword ? 1.22f : 0.94f, false);
        if (me.holdingSword) {
            const auto sw = getSwords()[static_cast<std::size_t>(std::clamp(me.currentSword, 0, 4))];
            addFloat(sw.name, me.pos + sf::Vector2f{0.f, -30.f}, sw.arcColor, 13);
        } else {
            const auto bw = getGuns()[static_cast<std::size_t>(std::clamp(me.currentGun, 0, 3))];
            addFloat(bw.name, me.pos + sf::Vector2f{0.f, -30.f}, bw.tracerColor, 13);
        }
    }

    void drawWeaponAndReloadAnim(const Player& p, bool ghost = false) {
        const bool swinging = (p.attackTimer > 0.f);
        const bool showSword = p.holdingSword || swinging;
        const auto swi = static_cast<std::size_t>(std::clamp(p.currentSword, 0, 4));
        const SwordDef sw = getSwords()[swi];
        const auto bwi = static_cast<std::size_t>(std::clamp(p.currentGun, 0, 3));
        const sf::Texture& btex = assets_.gunTexSet[bwi];
        const sf::Texture& stex = assets_.swordTexSet[swi];

        const sf::Vector2f aim = (length(p.aimDir) > 0.05f) ? normalize(p.aimDir) : sf::Vector2f{1.f, 0.f};
        const sf::Vector2f perp{-aim.y, aim.x};
        const float aimDeg = std::atan2(aim.y, aim.x) * (180.f / PI);
        const float flipSign = p.facingLeft ? -1.f : 1.f;
        const std::uint8_t ga = ghost ? std::uint8_t{115} : std::uint8_t{255};
        const float breathe = std::sin(p.animTime * 3.1f) * 0.9f;

        // Articulated 2-joint arm (upper sleeve -> elbow -> steel bracer forearm -> leather gauntleted fist)
        auto drawArmHand = [&](const sf::Vector2f& shoulder, const sf::Vector2f& hand, bool isFront) {
            const sf::Vector2f mid = (shoulder + hand) * 0.5f + perp * (flipSign * (isFront ? 2.2f : -2.6f));
            auto seg = [&](const sf::Vector2f& a, const sf::Vector2f& b, float thick, sf::Color col) {
                const sf::Vector2f d = b - a;
                const float len = std::max(1.f, length(d));
                const float deg = std::atan2(d.y, d.x) * (180.f / PI);
                sf::RectangleShape s({len, thick});
                s.setOrigin({0.f, thick * 0.5f});
                s.setPosition(a);
                s.setRotation(sf::degrees(deg));
                s.setFillColor(col);
                s.setOutlineThickness(0.65f);
                s.setOutlineColor({14, 14, 22, ga});
                window_.draw(s);
            };
            // Upper dark hunter sleeve
            seg(shoulder, mid, 4.0f, {38, 46, 66, ga});
            // Lower steel-bracer forearm
            seg(mid, hand, 3.6f, {92, 106, 134, ga});
            // Elbow joint shadow cap
            sf::CircleShape elbow(2.0f);
            elbow.setOrigin({2.0f, 2.0f});
            elbow.setPosition(mid);
            elbow.setFillColor({54, 62, 84, ga});
            window_.draw(elbow);
            // Shaded leather gauntleted hand gripping weapon
            sf::CircleShape fist(3.2f);
            fist.setOrigin({3.2f, 3.2f});
            fist.setPosition(hand);
            fist.setFillColor({124, 82, 48, ga});
            fist.setOutlineThickness(0.85f);
            fist.setOutlineColor({18, 14, 20, ga});
            window_.draw(fist);
            sf::CircleShape knuckle(1.2f);
            knuckle.setOrigin({1.2f, 1.2f});
            knuckle.setPosition(hand + sf::Vector2f{-0.6f, -0.7f});
            knuckle.setFillColor({178, 128, 78, ga});
            window_.draw(knuckle);
        };

        if (showSword) {
            // 3-phase realistic sword cleave (wind-up -> rapid slash -> recovery, alternating forehand/backhand!)
            float swingOffsetDeg = (12.f + std::sin(p.animTime * 2.8f) * 3.5f) * flipSign;
            float reachDist = 11.5f;
            if (swinging) {
                const float u = 1.f - std::clamp(p.attackTimer / 0.20f, 0.f, 1.f);
                const float dirAlt = (p.comboStep % 2 == 0) ? 1.f : -1.f;
                if (u < 0.22f) {
                    const float t = u / 0.22f;
                    swingOffsetDeg = (-68.f * t) * flipSign * dirAlt;
                    reachDist = 11.f - 2.f * t;
                } else if (u < 0.68f) {
                    const float t = (u - 0.22f) / 0.46f;
                    swingOffsetDeg = (-68.f + 148.f * t) * flipSign * dirAlt;
                    reachDist = 13.f + std::sin(t * PI) * 6.f;
                } else {
                    const float t = (u - 0.68f) / 0.32f;
                    swingOffsetDeg = (80.f * (1.f - t * 0.5f)) * flipSign * dirAlt;
                    reachDist = 14.f - 2.5f * t;
                }
            }
            const sf::Vector2f swordHand = p.pos + aim * reachDist + perp * (flipSign * -4.f) + sf::Vector2f{0.f, breathe};
            const sf::Vector2f frontShoulder = p.pos + sf::Vector2f{flipSign * 5.f, -9.f + breathe};
            const sf::Vector2f backShoulder = p.pos + sf::Vector2f{flipSign * -5.f, -8.f + breathe};
            drawArmHand(backShoulder, p.pos + aim * 4.f + perp * (flipSign * 8.f) + sf::Vector2f{0.f, breathe}, false);

            sf::Sprite sword(stex);
            const auto ssz = stex.getSize();
            sword.setOrigin({ssz.x * 0.20f, ssz.y * 0.5f});
            sword.setPosition(swordHand);
            sword.setRotation(sf::degrees(aimDeg + swingOffsetDeg));
            sword.setScale({0.58f, p.facingLeft ? -0.58f : 0.58f});
            sword.setColor({255, 255, 255, ga});
            window_.draw(sword);

            // Front gauntleted hand OVER sword hilt
            drawArmHand(frontShoulder, swordHand, true);

            // Soft elemental glow along blade tip
            if (sw.effect != SwordEffect::None && !ghost) {
                const float rad = swinging ? 14.f : 7.5f;
                sf::CircleShape sa(rad);
                sa.setOrigin({rad, rad});
                sa.setPosition(swordHand + aim * 16.f);
                sa.setFillColor({sw.arcColor.r, sw.arcColor.g, sw.arcColor.b, swinging ? std::uint8_t{105} : std::uint8_t{42}});
                window_.draw(sa, sf::RenderStates(sf::BlendAdd));
            }
            return;
        }

        // Bow mode: LIVE tensioned bowstring connecting limb tips to draw hand with twang recoil!
        const float drawPull = std::clamp(p.recoilKick * 0.65f, 0.f, 4.5f);
        const float twang = (p.recoilKick > 0.05f) ? std::sin(globalTime_ * 72.f) * p.recoilKick * 0.48f : 0.f;
        const sf::Vector2f bowPos = p.pos + aim * (13.5f - drawPull * 0.4f) + sf::Vector2f{0.f, breathe};
        const sf::Vector2f frontShoulder = p.pos + sf::Vector2f{flipSign * 5.f, -9.f + breathe};
        const sf::Vector2f backShoulder = p.pos + sf::Vector2f{flipSign * -4.f, -9.f + breathe};
        const sf::Vector2f stringHand = p.pos + aim * (0.5f - drawPull * 1.15f) + perp * (flipSign * -2.2f + twang) + sf::Vector2f{0.f, breathe};

        // Rear draw arm pulling bowstring
        drawArmHand(backShoulder, stringHand, false);

        // Live Bowstring drawn between curved limb tips and rear draw hand!
        const auto bsz = btex.getSize();
        const float halfLimb = static_cast<float>(bsz.y) * 0.22f; // world half-height at 0.52 scale
        const sf::Vector2f topTip = bowPos - aim * 5.5f - perp * halfLimb;
        const sf::Vector2f botTip = bowPos - aim * 5.5f + perp * halfLimb;
        sf::VertexArray bstring(sf::PrimitiveType::LineStrip, 3);
        bstring[0] = {topTip, {236, 234, 224, ga}};
        bstring[1] = {stringHand, {255, 248, 228, ga}};
        bstring[2] = {botTip, {236, 234, 224, ga}};
        window_.draw(bstring);

        // Bow sprite anchored at riser grip (2x HD smooth texture scaled cleanly to 0.52x!)
        sf::Sprite bow(btex);
        bow.setOrigin({static_cast<float>(bsz.x) * 0.62f, static_cast<float>(bsz.y) * 0.5f});
        bow.setPosition(bowPos);
        bow.setRotation(sf::degrees(aimDeg));
        bow.setScale({0.52f, p.facingLeft ? -0.52f : 0.52f});
        bow.setColor({255, 255, 255, ga});
        window_.draw(bow);

        // Nocked feathered arrow spanning stringHand -> past bow riser!
        if ((p.ammo + p.reserveAmmo) > 0 && !ghost) {
            const sf::Color arrowCol = getGuns()[bwi].tracerColor;
            const sf::Vector2f aTail = stringHand;
            const sf::Vector2f aTip = bowPos + aim * 12.f;
            const sf::Vector2f ad = aTip - aTail;
            const float aLen = std::max(1.f, length(ad));
            const float aDeg = std::atan2(ad.y, ad.x) * (180.f / PI);
            sf::RectangleShape shaft({aLen, 1.8f});
            shaft.setOrigin({0.f, 0.9f});
            shaft.setPosition(aTail);
            shaft.setRotation(sf::degrees(aDeg));
            shaft.setFillColor({186, 138, 82});
            window_.draw(shaft);

            sf::ConvexShape tip(3);
            tip.setPoint(0, {-3.f, -2.8f});
            tip.setPoint(1, {-3.f, 2.8f});
            tip.setPoint(2, {4.5f, 0.f});
            tip.setPosition(aTip);
            tip.setRotation(sf::degrees(aDeg));
            tip.setFillColor(arrowCol);
            window_.draw(tip);
        }

        // Front gauntleted hand OVER bow riser grip!
        drawArmHand(frontShoulder, bowPos + aim * 1.2f, true);
    }

    void drawPlayer() {
        // Multi-layered soft contact shadow (penumbra + dark core)
        sf::CircleShape shOuter(13.5f);
        shOuter.setScale({1.22f, 0.46f});
        shOuter.setOrigin({13.5f, 13.5f});
        shOuter.setPosition(player_.pos + sf::Vector2f{0.f, 19.f});
        shOuter.setFillColor({0, 0, 0, 62});
        window_.draw(shOuter);
        sf::CircleShape sh(9.5f);
        sh.setScale({1.12f, 0.40f});
        sh.setOrigin({9.5f, 9.5f});
        sh.setPosition(player_.pos + sf::Vector2f{0.f, 18.f});
        sh.setFillColor({0, 0, 0, 128});
        window_.draw(sh);

        const bool walking = (player_.state == EntityState::Walk);
        const float bob = walking ? std::abs(std::sin(player_.animTime * 14.f)) * 2.8f
                                  : std::sin(player_.animTime * 3.0f) * 1.1f;
        const float squash = walking ? std::sin(player_.animTime * 28.f) * 0.03f : 0.f;
        const float stride = walking ? std::sin(player_.animTime * 14.f) * 5.0f : 0.f;
        const float moveLean = walking ? std::clamp(player_.vel.x / 160.f, -1.f, 1.f) * 5.5f : 0.f;

        // Animated stride shadow ovals under boots while walking
        if (walking) {
            sf::CircleShape fL(3.2f), fR(3.2f);
            fL.setScale({1.2f, 0.55f}); fR.setScale({1.2f, 0.55f});
            fL.setOrigin({3.2f, 3.2f}); fR.setOrigin({3.2f, 3.2f});
            fL.setPosition(player_.pos + sf::Vector2f{-3.5f + stride * 0.7f, 16.5f - std::abs(stride) * 0.25f});
            fR.setPosition(player_.pos + sf::Vector2f{3.5f - stride * 0.7f, 16.5f - std::abs(stride) * 0.25f});
            fL.setFillColor({38, 28, 24, 210}); fR.setFillColor({38, 28, 24, 210});
            window_.draw(fL); window_.draw(fR);
        }

        // 2-segment flowing crimson scarf ribbon with secondary trailing wave physics!
        const float backX = player_.facingLeft ? 1.f : -1.f;
        const float wave1 = std::sin(globalTime_ * 10.f) * (walking ? 4.2f : 1.8f);
        const float wave2 = std::sin(globalTime_ * 10.f - 1.1f) * (walking ? 7.0f : 3.2f);
        sf::ConvexShape scarf(6);
        scarf.setPoint(0, player_.pos + sf::Vector2f{backX * 2.f, -13.f - bob});
        scarf.setPoint(1, player_.pos + sf::Vector2f{backX * 12.f, -10.f + wave1 * 0.45f - bob});
        scarf.setPoint(2, player_.pos + sf::Vector2f{backX * 24.f, -4.f + wave2 - bob * 0.4f});
        scarf.setPoint(3, player_.pos + sf::Vector2f{backX * 20.f, -1.f + wave2 * 0.8f - bob * 0.4f});
        scarf.setPoint(4, player_.pos + sf::Vector2f{backX * 10.f, -7.f + wave1 * 0.35f - bob});
        scarf.setPoint(5, player_.pos + sf::Vector2f{backX * 3.f, -9.f - bob});
        scarf.setFillColor(player_.sneaking ? sf::Color{126, 28, 42, 185} : sf::Color{192, 36, 52, 236});
        window_.draw(scarf);

        // Subtle elemental glow around hero when carrying an elemental/magic sword!
        const auto swi = static_cast<std::size_t>(std::clamp(player_.currentSword, 0, 4));
        if (swi > 0 && !player_.downed) {
            const sf::Color ec = getSwords()[swi].arcColor;
            sf::CircleShape aura(17.f + std::sin(globalTime_ * 4.f) * 2.f);
            aura.setOrigin({aura.getRadius(), aura.getRadius()});
            aura.setPosition(player_.pos + sf::Vector2f{0.f, -4.f});
            aura.setFillColor({ec.r, ec.g, ec.b, 26});
            window_.draw(aura, sf::RenderStates(sf::BlendAdd));
        }

        // Ultra-sharp 2x HD realistic smooth-shaded hunter sprite!
        sf::Sprite sp(assets_.playerTex);
        const auto psz = assets_.playerTex.getSize();
        sp.setOrigin({psz.x * 0.5f, psz.y * 0.59f});
        sp.setPosition(player_.pos + sf::Vector2f{0.f, -bob + (player_.sneaking ? 3.0f : 0.f)});
        sp.setRotation(sf::degrees(moveLean));
        const float crouchY = player_.sneaking ? 0.87f : 1.0f;
        constexpr float HERO_SCALE = 0.54f; // 56x92 HD texture -> ~30x50 crisp hero!
        sp.setScale({(player_.facingLeft ? -HERO_SCALE : HERO_SCALE) * (1.f + squash), HERO_SCALE * crouchY * (1.f - squash)});
        if (player_.hurtTimer > 0.f) sp.setColor({255, 110, 110});
        else if (player_.invulnTimer > 0.f && static_cast<int>(globalTime_ * 20.f) % 2 == 0) sp.setColor({255, 255, 255, 165});
        else if (player_.sneaking) sp.setColor({150, 198, 204, 215});
        else if (player_.lightExposure < 0.36f) sp.setColor({186, 202, 222});
        window_.draw(sp);

        // Draw carried dead body slung over shoulder when carrying!
        if (player_.carryingBody) {
            const sf::Texture& ctex = (player_.carriedKind == EnemyKind::Slime) ? assets_.slimeTex
                                    : (player_.carriedKind == EnemyKind::Skeleton) ? assets_.skeletonTex
                                    : (player_.carriedKind == EnemyKind::Imp) ? assets_.impTex
                                                                              : assets_.bruteTex;
            sf::Sprite csp(ctex);
            const auto sz = ctex.getSize();
            csp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
            csp.setPosition(player_.pos + sf::Vector2f{player_.facingLeft ? 7.f : -7.f, -5.f});
            csp.setRotation(sf::degrees(player_.facingLeft ? 76.f : -76.f));
            csp.setScale({0.42f, 0.38f});
            csp.setColor({156, 148, 158, 235});
            window_.draw(csp);
            return;
        }

        if (player_.downed) {
            sp.setColor({255, 92, 92, 115});
            sp.setRotation(sf::degrees(player_.facingLeft ? -72.f : 72.f));
            window_.draw(sp);
            drawWorldText("DOWNED", player_.pos + sf::Vector2f{0.f, -24.f}, {255, 118, 96}, 12);
            return;
        }
        // Held Gun (distinct per-weapon design + 3-phase tactical reload animation!) or Knife stab flash
        drawWeaponAndReloadAnim(player_, false);

        if (player_.muzzleFlash > 0.1f) {
            const sf::Vector2f muzzle = player_.pos + player_.aimDir * 24.f;
            sf::CircleShape fl(5.5f * player_.muzzleFlash);
            fl.setOrigin({fl.getRadius(), fl.getRadius()});
            fl.setPosition(muzzle);
            fl.setFillColor({255, 238, 152, static_cast<std::uint8_t>(player_.muzzleFlash * 235.f)});
            window_.draw(fl, sf::RenderStates(sf::BlendAdd));
        }
    }

    void drawEnemies() {
        for (const auto& ep : enemies_) {
            const Enemy& e = *ep;
            const sf::Texture& tex = (e.kind == EnemyKind::Slime) ? assets_.slimeTex
                                   : (e.kind == EnemyKind::Skeleton) ? assets_.skeletonTex
                                   : (e.kind == EnemyKind::Imp) ? assets_.impTex
                                   : (e.kind == EnemyKind::Brute) ? assets_.bruteTex
                                                                  : assets_.wardenTex;
            // Soft multi-layered contact shadow
            const float sr = e.halfSize.x * 1.15f;
            sf::CircleShape shOuter(sr * 1.25f);
            shOuter.setScale({1.15f, 0.45f});
            shOuter.setOrigin({sr * 1.25f, sr * 1.25f});
            shOuter.setPosition(e.pos + sf::Vector2f{0.f, e.halfSize.y + 2.f});
            shOuter.setFillColor({0, 0, 0, 58});
            window_.draw(shOuter);
            sf::CircleShape sh(sr);
            sh.setScale({1.08f, 0.42f});
            sh.setOrigin({sr, sr});
            sh.setPosition(e.pos + sf::Vector2f{0.f, e.halfSize.y + 1.f});
            sh.setFillColor({0, 0, 0, 122});
            window_.draw(sh);

            // Warden enraged orbiting fire orbs with soft glowing halos
            if (e.kind == EnemyKind::Warden) {
                const int orbs = e.enraged ? 4 : 2;
                for (int i = 0; i < orbs; ++i) {
                    const float a = globalTime_ * (e.enraged ? 4.2f : 2.6f) + (2.f * PI * i) / orbs;
                    const sf::Vector2f op = e.pos + sf::Vector2f{std::cos(a) * 34.f, std::sin(a) * 20.f};
                    sf::CircleShape halo(9.5f);
                    halo.setOrigin({9.5f, 9.5f});
                    halo.setPosition(op);
                    halo.setFillColor(e.enraged ? sf::Color{255, 78, 42, 72} : sf::Color{255, 198, 72, 68});
                    window_.draw(halo, sf::RenderStates(sf::BlendAdd));
                    sf::CircleShape orb(4.2f);
                    orb.setOrigin({4.2f, 4.2f});
                    orb.setPosition(op);
                    orb.setFillColor(e.enraged ? sf::Color{255, 118, 62} : sf::Color{255, 224, 112});
                    window_.draw(orb, sf::RenderStates(sf::BlendAdd));
                }
            }

            // Telegraph ring before enemy attacks
            if (e.state == EntityState::Attack && !e.didAttackEffect) {
                const float r = e.kind == EnemyKind::Warden ? 38.f : (e.kind == EnemyKind::Brute ? 26.f : 18.f);
                sf::CircleShape tele(r);
                tele.setOrigin({r, r});
                tele.setPosition(e.pos);
                tele.setFillColor({255, 68, 48, 56});
                tele.setOutlineThickness(2.f);
                tele.setOutlineColor({255, 118, 62, 220});
                window_.draw(tele);
            }

            // Lifelike per-species animation: elastic slime wobble, imp hover flap, brute heavy stomp, skeleton lean!
            const float faceDir = e.facingLeft ? -1.f : 1.f;
            float hop = 0.f, squashX = 1.f, squashY = 1.f, tiltDeg = 0.f;
            if (e.kind == EnemyKind::Slime) {
                hop = std::abs(std::sin(e.animTime * 7.2f)) * 5.2f;
                const float w = std::sin(e.animTime * 7.2f);
                squashX = 1.f + w * 0.12f;
                squashY = 1.f - w * 0.10f;
            } else if (e.kind == EnemyKind::Imp) {
                hop = 5.5f + std::sin(e.animTime * 8.5f) * 3.8f; // true airborne hover
                squashX = 1.f + std::cos(e.animTime * 16.f) * 0.08f; // rhythmic wingbeat flap!
                tiltDeg = (e.alerted ? 8.f : 4.f) * faceDir;
                // Animated charging ember sphere right before fireball spit
                if (e.state == EntityState::Attack && !e.didAttackEffect) {
                    sf::CircleShape chg(4.5f + std::sin(globalTime_ * 30.f) * 1.4f);
                    chg.setOrigin({chg.getRadius(), chg.getRadius()});
                    chg.setPosition(e.pos + e.attackDir * 14.f + sf::Vector2f{0.f, -hop});
                    chg.setFillColor({255, 158, 48, 220});
                    window_.draw(chg, sf::RenderStates(sf::BlendAdd));
                }
            } else if (e.kind == EnemyKind::Skeleton) {
                hop = std::abs(std::sin(e.animTime * 10.f)) * 1.8f;
                tiltDeg = std::sin(e.animTime * 10.f) * 4.5f + (e.alerted ? 6.f * faceDir : 0.f);
            } else if (e.kind == EnemyKind::Brute) {
                hop = std::abs(std::sin(e.animTime * 5.5f)) * 1.6f;
                tiltDeg = std::sin(e.animTime * 5.5f) * 5.5f;
                if (e.state == EntityState::Attack && !e.didAttackEffect) tiltDeg += -12.f * faceDir; // axe windup!
            } else {
                hop = std::sin(e.animTime * 3.8f) * 2.2f; // menacing boss float
                squashY = 1.f + std::sin(e.animTime * 3.8f) * 0.025f;
                if (e.state == EntityState::Attack && !e.didAttackEffect) tiltDeg += -9.f * faceDir;
            }

            // Ultra-sharp 2x HD realistic smooth-shaded enemy sprite!
            sf::Sprite sp(tex);
            const auto sz = tex.getSize();
            sp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
            sp.setPosition(e.pos + sf::Vector2f{0.f, -hop});
            sp.setRotation(sf::degrees(tiltDeg));
            const float baseScale = (e.kind == EnemyKind::Warden) ? 0.64f : 0.56f;
            sp.setScale({(e.facingLeft ? -baseScale : baseScale) * squashX, baseScale * squashY});
            if (e.flashTimer > 0.f) sp.setColor({255, 255, 255});
            else if (e.chillTimer > 0.f) sp.setColor({148, 224, 255});
            else if (e.burnTimer > 0.f) sp.setColor({255, 168, 96});
            else if (e.enraged) sp.setColor({255, 192, 178});
            else if (e.state == EntityState::Attack && !e.didAttackEffect) sp.setColor({255, 168, 128});
            window_.draw(sp);

            // Live metallic sword/axe glint on Skeleton/Brute/Warden wind-up attacks!
            if ((e.kind == EnemyKind::Skeleton || e.kind == EnemyKind::Brute || e.kind == EnemyKind::Warden) &&
                e.state == EntityState::Attack && !e.didAttackEffect) {
                sf::CircleShape glint(e.kind == EnemyKind::Warden ? 7.f : 4.5f);
                glint.setOrigin({glint.getRadius(), glint.getRadius()});
                glint.setPosition(e.pos + sf::Vector2f{faceDir * 14.f, -14.f - hop});
                glint.setFillColor({255, 232, 168, 220});
                window_.draw(glint, sf::RenderStates(sf::BlendAdd));
            }

            // Bright white hit-flash additive pass
            if (e.flashTimer > 0.f) {
                window_.draw(sp, sf::RenderStates(sf::BlendAdd));
            }

            if (e.kind != EnemyKind::Warden && e.hp < e.maxHp) {
                const float bw = 24.f;
                const float frac = std::max(0.f, static_cast<float>(e.hp) / static_cast<float>(e.maxHp));
                sf::RectangleShape bg({bw, 4.f});
                bg.setPosition({e.pos.x - bw * 0.5f, e.pos.y - e.halfSize.y - 10.f});
                bg.setFillColor({20, 16, 22, 215});
                window_.draw(bg);
                sf::RectangleShape fg({bw * frac, 4.f});
                fg.setPosition(bg.getPosition());
                fg.setFillColor({236, 68, 72});
                window_.draw(fg);
            }
        }
    }

    void drawSlashes() {
        for (const auto& s : slashes_) {
            const float alpha = std::clamp(s.life / s.maxLife, 0.f, 1.f);
            constexpr int segs = 16;
            sf::VertexArray va(sf::PrimitiveType::Triangles);
            const float innerR = s.radius * (s.heavy ? 0.30f : 0.45f);
            const float outerR = s.radius;
            sf::Color cOuter = s.color;
            cOuter.a = static_cast<std::uint8_t>(alpha * 240.f);
            sf::Color cInner = s.color;
            cInner.a = 0;

            for (int i = 0; i < segs; ++i) {
                const float t0 = static_cast<float>(i) / segs - 0.5f;
                const float t1 = static_cast<float>(i + 1) / segs - 0.5f;
                const float a0 = s.angle + t0 * s.spread;
                const float a1 = s.angle + t1 * s.spread;
                const sf::Vector2f p0i = s.origin + sf::Vector2f{std::cos(a0) * innerR, std::sin(a0) * innerR};
                const sf::Vector2f p0o = s.origin + sf::Vector2f{std::cos(a0) * outerR, std::sin(a0) * outerR};
                const sf::Vector2f p1i = s.origin + sf::Vector2f{std::cos(a1) * innerR, std::sin(a1) * innerR};
                const sf::Vector2f p1o = s.origin + sf::Vector2f{std::cos(a1) * outerR, std::sin(a1) * outerR};

                va.append({p0i, cInner});
                va.append({p0o, cOuter});
                va.append({p1o, cOuter});
                va.append({p0i, cInner});
                va.append({p1o, cOuter});
                va.append({p1i, cInner});
            }
            window_.draw(va, sf::RenderStates(sf::BlendAdd));
        }
    }

    void drawShellCasings() {
        for (const auto& sh : shells_) {
            const float a = std::min(1.f, sh.life);
            sf::RectangleShape c({4.f, 1.8f});
            c.setOrigin({2.f, 0.9f});
            c.setPosition(sh.pos);
            c.setRotation(sf::degrees(sh.angle));
            c.setFillColor({228, 186, 78, static_cast<std::uint8_t>(a * 235.f)});
            window_.draw(c);
        }
    }

    void drawProjectiles() {
        for (const auto& p : projectiles_) {
            if (p.fromPlayer) {
                const sf::Vector2f dir = normalize(p.vel);
                const float lenDir = length(dir);
                const sf::Vector2f fwd = (lenDir > 0.1f) ? dir : sf::Vector2f{1.f, 0.f};
                const sf::Vector2f side{-fwd.y, fwd.x};
                const float angDeg = std::atan2(fwd.y, fwd.x) * (180.f / PI);

                // Smooth volumetric tapered motion trail (works identically at high res on PC & mobile!)
                sf::VertexArray trail(sf::PrimitiveType::Triangles);
                const sf::Vector2f back = p.pos - fwd * 30.f;
                const sf::Vector2f mid  = p.pos - fwd * 12.f;
                const sf::Vector2f head = p.pos - fwd * 2.f;
                const sf::Color cFade{p.color.r, p.color.g, p.color.b, 0};
                const sf::Color cMid{p.color.r, p.color.g, p.color.b, 130};
                const sf::Color cHot{255, 244, 196, 220};

                trail.append({back, cFade});
                trail.append({mid + side * 2.2f, cMid});
                trail.append({mid - side * 2.2f, cMid});

                trail.append({mid + side * 2.2f, cMid});
                trail.append({head + side * 1.1f, cHot});
                trail.append({head - side * 1.1f, cHot});

                trail.append({mid + side * 2.2f, cMid});
                trail.append({head - side * 1.1f, cHot});
                trail.append({mid - side * 2.2f, cMid});
                window_.draw(trail, sf::RenderStates(sf::BlendAdd));

                // Faint white-hot core streak
                sf::VertexArray coreLine(sf::PrimitiveType::Lines);
                coreLine.append({p.pos - fwd * 18.f, {255, 244, 204, 0}});
                coreLine.append({head, {255, 255, 242, 235}});
                window_.draw(coreLine, sf::RenderStates(sf::BlendAdd));

                // Cylindrical brass jacket -> Detailed Flying Arrow!
                // Arrow Shaft (dark ash / obsidian / bronze per class)
                const sf::Color shaftCol = (p.arrowClass == 2) ? sf::Color{76, 56, 112}
                                         : (p.arrowClass == 3) ? sf::Color{122, 58, 32}
                                                               : sf::Color{186, 138, 82};
                sf::RectangleShape body({17.f, 2.0f});
                body.setOrigin({13.5f, 1.0f});
                body.setPosition(p.pos);
                body.setRotation(sf::degrees(angDeg));
                body.setFillColor(shaftCol);
                body.setOutlineThickness(0.5f);
                body.setOutlineColor({20, 16, 12});
                window_.draw(body);

                // Angled 3-feather Fletching tinted by Arrow Class
                sf::ConvexShape fletchL(3), fletchR(3);
                fletchL.setPoint(0, {-13.5f, -0.8f});
                fletchL.setPoint(1, {-8.0f, -0.8f});
                fletchL.setPoint(2, {-14.5f, -4.4f});
                fletchL.setPosition(p.pos);
                fletchL.setRotation(sf::degrees(angDeg));
                fletchL.setFillColor(p.color);
                window_.draw(fletchL);

                fletchR.setPoint(0, {-13.5f, 0.8f});
                fletchR.setPoint(1, {-8.0f, 0.8f});
                fletchR.setPoint(2, {-14.5f, 4.4f});
                fletchR.setPosition(p.pos);
                fletchR.setRotation(sf::degrees(angDeg));
                fletchR.setFillColor(p.color);
                window_.draw(fletchR);

                // Gleaming triangular Broadhead Arrowhead
                sf::ConvexShape nose(3);
                nose.setPoint(0, {2.8f, -3.2f});
                nose.setPoint(1, {2.8f, 3.2f});
                nose.setPoint(2, {10.0f, 0.f});
                nose.setPosition(p.pos);
                nose.setRotation(sf::degrees(angDeg));
                nose.setFillColor((p.arrowClass == 3) ? sf::Color{255, 224, 96} : sf::Color{228, 238, 250});
                nose.setOutlineThickness(0.7f);
                nose.setOutlineColor({26, 20, 14});
                window_.draw(nose);

                // Glowing tip spark for special arrow classes (Broadhead, Voidfang, Blaze)
                if (p.arrowClass > 0) {
                    sf::CircleShape tipGlow(4.2f);
                    tipGlow.setOrigin({4.2f, 4.2f});
                    tipGlow.setPosition(p.pos + fwd * 6.f);
                    tipGlow.setFillColor({p.color.r, p.color.g, p.color.b, 145});
                    window_.draw(tipGlow, sf::RenderStates(sf::BlendAdd));
                }

                // Crisp top-edge specular gleam
                sf::RectangleShape glint({5.0f, 0.9f});
                glint.setOrigin({3.2f, 1.15f});
                glint.setPosition(p.pos);
                glint.setRotation(sf::degrees(angDeg));
                glint.setFillColor({255, 252, 238});
                window_.draw(glint);
            } else {
                // Spectral enemy projectile (fireball)
                sf::CircleShape outer(p.radius + 4.f);
                outer.setOrigin({p.radius + 4.f, p.radius + 4.f});
                outer.setPosition(p.pos);
                outer.setFillColor({p.color.r, p.color.g, p.color.b, 105});
                window_.draw(outer, sf::RenderStates(sf::BlendAdd));

                sf::CircleShape core(p.radius);
                core.setOrigin({p.radius, p.radius});
                core.setPosition(p.pos);
                core.setFillColor({255, 246, 206});
                core.setOutlineThickness(2.f);
                core.setOutlineColor(p.color);
                window_.draw(core);
            }
        }
    }

    void drawShockwaves() {
        for (const auto& sw : shockwaves_) {
            const float a = std::clamp(sw.life / sw.maxLife, 0.f, 1.f);
            sf::CircleShape ring(sw.radius);
            ring.setOrigin({sw.radius, sw.radius});
            ring.setPosition(sw.pos);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(4.f * a + 1.f);
            sf::Color c = sw.color;
            c.a = static_cast<std::uint8_t>(a * 225.f);
            ring.setOutlineColor(c);
            window_.draw(ring, sf::RenderStates(sf::BlendAdd));
        }
        // Jagged chain-lightning arcs for Stormreaver Magic Sword!
        for (const auto& b : bolts_) {
            const float alpha = std::clamp(b.life / b.maxLife, 0.f, 1.f);
            const sf::Vector2f d = b.b - b.a;
            const sf::Vector2f perp = normalize({-d.y, d.x});
            constexpr int SEGS = 6;
            sf::VertexArray va(sf::PrimitiveType::LineStrip, SEGS + 1);
            for (int i = 0; i <= SEGS; ++i) {
                const float t = static_cast<float>(i) / SEGS;
                const float jag = (i == 0 || i == SEGS) ? 0.f : std::sin(globalTime_ * 95.f + i * 2.7f) * 10.f;
                va[static_cast<std::size_t>(i)].position = b.a + d * t + perp * jag;
                va[static_cast<std::size_t>(i)].color = {b.color.r, b.color.g, b.color.b, static_cast<std::uint8_t>(alpha * 255.f)};
            }
            window_.draw(va, sf::RenderStates(sf::BlendAdd));
        }
    }

    void drawParticles() {
        for (const auto& p : particles_) {
            const float a = std::clamp(p.life / p.maxLife, 0.f, 1.f);
            sf::RectangleShape r({p.size * a + 1.f, p.size * a + 1.f});
            r.setOrigin({r.getSize().x * 0.5f, r.getSize().y * 0.5f});
            r.setPosition(p.pos);
            sf::Color c = p.color;
            c.a = static_cast<std::uint8_t>(static_cast<float>(p.color.a) * a);
            r.setFillColor(c);
            window_.draw(r, p.additive ? sf::RenderStates(sf::BlendAdd) : sf::RenderStates::Default);
        }
    }

    void drawAmbientMotes() {
        const sf::Color mc = (floor_ % 4 == 0) ? sf::Color{178, 152, 255, 115}
                           : (floor_ % 4 == 3) ? sf::Color{255, 148, 72, 130}
                                               : sf::Color{255, 224, 158, 92};
        for (const auto& m : motes_) {
            const float pulse = 0.65f + 0.35f * std::sin(globalTime_ * 3.f + m.phase);
            sf::CircleShape dot(m.size * 0.5f);
            dot.setOrigin({m.size * 0.5f, m.size * 0.5f});
            dot.setPosition(m.pos);
            sf::Color c = mc;
            c.a = static_cast<std::uint8_t>(static_cast<float>(mc.a) * pulse);
            dot.setFillColor(c);
            window_.draw(dot, sf::RenderStates(sf::BlendAdd));
        }
    }

    // Half-res multiplicative dynamic lightmap for moody dungeon lighting
    void drawDynamicLightmap() {
        const sf::Vector2f topLeft = worldView_.getCenter() - worldView_.getSize() * 0.5f;
        // Moodier, darker haunted-manor ambient darkness so lamps & shadows truly matter!
        const sf::Color ambient = ((floor_ - 1) % 4 == 0) ? sf::Color{66, 62, 76}
                                : ((floor_ - 1) % 4 == 1) ? sf::Color{68, 60, 68}
                                : ((floor_ - 1) % 4 == 2) ? sf::Color{56, 66, 72}
                                                          : sf::Color{52, 50, 82};
        lightMap_.clear(ambient);

        auto stamp = [&](const sf::Vector2f& worldPos, float radius, sf::Color col) {
            sf::Sprite g(assets_.glowTex);
            g.setOrigin({64.f, 64.f});
            g.setPosition((worldPos - topLeft) * 0.5f);
            const float sc = (radius * 0.5f) / 64.f;
            g.setScale({sc, sc});
            g.setColor(col);
            lightMap_.draw(g, sf::RenderStates(sf::BlendAdd));
        };

        // Player warm lantern (and partner lantern in co-op!)
        stamp(player_.pos, player_.sneaking ? 128.f : 195.f,
              player_.sneaking ? sf::Color{132, 192, 198, 150} : sf::Color{255, 224, 178, 220});
        if (net_.role != NetRole::Solo) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                const bool on = (net_.role == NetRole::Host) ? net_.isSlotConnected(s) : ((activeMask_ & (1u << s)) != 0u && s != mySlot());
                if (on) {
                    const Player& rp = remoteAt(s);
                    const sf::Color sc = slotColor(s);
                    stamp(rp.pos, rp.sneaking ? 128.f : 185.f, {sc.r, sc.g, sc.b, 190});
                }
            }
            if (net_.role == NetRole::Client) {
                const Player& me = localOp();
                const sf::Color mc = slotColor(mySlot());
                stamp(me.pos, me.sneaking ? 128.f : 185.f, {mc.r, mc.g, mc.b, 200});
            }
        }

        // Flickering wall torches (only lit ones!)
        for (const auto& t : dungeon_.torches) {
            if (t.lit && distSq(t.pos, worldView_.getCenter()) < 620.f * 620.f) {
                const float pulse = 1.f + std::sin(globalTime_ * 10.f + t.phase) * 0.14f;
                stamp(t.pos, 145.f * pulse, {t.color.r, t.color.g, t.color.b, 205});
            }
        }

        // Healing shrines
        for (const auto& sh : dungeon_.shrines) {
            if (!sh.used) stamp(sh.pos, 115.f, {92, 248, 196, 175});
        }

        // Fireballs
        for (const auto& p : projectiles_) {
            stamp(p.pos, 64.f, {255, 132, 56, 195});
        }

        // Active Alarm Panel flashing crimson sirens
        for (const auto& al : dungeon_.alarms) {
            if (al.active) {
                const float pulse = 0.5f + 0.5f * std::sin(globalTime_ * 12.f);
                stamp(al.pos, 150.f + pulse * 45.f, {255, 38, 32, static_cast<std::uint8_t>(120 + pulse * 110)});
            }
        }

        // Open stairs portal
        if (dungeon_.stairsUnlocked) {
            stamp(dungeon_.stairsWorld, 130.f, {96, 236, 255, 210});
        }

        // Boss ember glow
        for (const auto& ep : enemies_) {
            if (ep->kind == EnemyKind::Warden) {
                stamp(ep->pos, 155.f, ep->enraged ? sf::Color{255, 72, 42, 220} : sf::Color{255, 128, 56, 185});
            }
        }

        lightMap_.display();
        sf::Sprite lm(lightMap_.getTexture());
        lm.setPosition(topLeft);
        lm.setScale({2.f, 2.f});
        window_.draw(lm, sf::RenderStates(sf::BlendMultiply));
    }

    void drawBloomPass() {
        auto bloom = [&](const sf::Vector2f& pos, float radius, sf::Color col) {
            sf::Sprite g(assets_.glowTex);
            g.setOrigin({64.f, 64.f});
            g.setPosition(pos);
            const float sc = radius / 64.f;
            g.setScale({sc, sc});
            g.setColor(col);
            window_.draw(g, sf::RenderStates(sf::BlendAdd));
        };

        for (const auto& t : dungeon_.torches) {
            if (t.lit && distSq(t.pos, worldView_.getCenter()) < 540.f * 540.f) {
                const float pulse = 1.f + std::sin(globalTime_ * 11.f + t.phase) * 0.14f;
                bloom(t.pos + sf::Vector2f{0.f, -5.f}, 54.f * pulse, {t.color.r, t.color.g, t.color.b, 56});
            }
        }
        for (const auto& ch : dungeon_.chests) {
            if (!ch.opened && ch.hasKey) {
                bloom(ch.pos + sf::Vector2f{0.f, -8.f}, 48.f + std::sin(globalTime_ * 4.f) * 8.f, {255, 224, 72, 44});
            }
        }
        for (const auto& sh : dungeon_.shrines) {
            if (!sh.used) {
                bloom(sh.pos + sf::Vector2f{0.f, -4.f}, 52.f + std::sin(globalTime_ * 3.5f) * 8.f, {92, 248, 196, 48});
            }
        }
        if (dungeon_.stairsUnlocked) {
            bloom(dungeon_.stairsWorld, 76.f + std::sin(globalTime_ * 5.f) * 10.f, {96, 236, 255, 62});
        }
    }

    void drawFloatingTexts() {
        if (!assets_.hasFont) return;
        for (const auto& ft : floats_) {
            const float a = std::clamp(ft.life / ft.maxLife, 0.f, 1.f);
            sf::Color c = ft.color;
            c.a = static_cast<std::uint8_t>(a * 255.f);
            drawWorldText(ft.text, ft.pos, c, ft.size);
        }
    }

    void drawGoalIndicator() {
        std::optional<sf::Vector2f> target;
        sf::Color col{255, 224, 72};

        if (dungeon_.stairsUnlocked) {
            target = dungeon_.stairsWorld;
            col = {96, 242, 255};
        } else {
            for (const auto& p : pickups_) {
                if (p.kind == PickupKind::Key) { target = p.pos; break; }
            }
            if (!target) {
                for (const auto& ch : dungeon_.chests) {
                    if (!ch.opened && ch.hasKey) { target = ch.pos; break; }
                }
            }
            if (!target) {
                for (const auto& ep : enemies_) {
                    if (ep->dropsKey) { target = ep->pos; col = {255, 96, 72}; break; }
                }
            }
        }

        if (!target) return;
        const sf::Vector2f d = *target - player_.pos;
        if (length(d) < 140.f) return;

        const sf::Vector2f dir = normalize(d);
        const float angDeg = std::atan2(dir.y, dir.x) * (180.f / PI);
        const float pulse = std::sin(globalTime_ * 5.5f) * 2.f;
        const sf::Vector2f markerPos = player_.pos + dir * (40.f + pulse);

        // Compact single Boomerang Chevron Arrow (small, sleek, clear direction!)
        sf::ConvexShape boom(4);
        boom.setPoint(0, {7.5f, 0.f});   // Sharp forward tip
        boom.setPoint(1, {-4.8f, -5.8f}); // Left swept wing
        boom.setPoint(2, {-1.2f, 0.f});   // Notched inner tail
        boom.setPoint(3, {-4.8f, 5.8f});  // Right swept wing
        boom.setPosition(markerPos);
        boom.setRotation(sf::degrees(angDeg));
        boom.setFillColor({col.r, col.g, col.b, 235});
        boom.setOutlineThickness(1.0f);
        boom.setOutlineColor({16, 14, 24});
        window_.draw(boom);
    }

    void drawCrosshair() {
        const sf::Vector2i mp = sf::Mouse::getPosition(window_);
        if (mp.x < 0 || mp.y < 0 || mp.x >= static_cast<int>(window_.getSize().x) ||
            mp.y >= static_cast<int>(window_.getSize().y)) return;
        const sf::Vector2f pos = window_.mapPixelToCoords(mp, uiView_);
        const float r = 8.f + reticlePulse_ * 5.f;
        const sf::Color col = (mode_ == GameMode::Playing) ? sf::Color{255, 232, 148, 220} : sf::Color{140, 236, 255, 220};

        sf::CircleShape diamond(r, 4);
        diamond.setOrigin({r, r});
        diamond.setPosition(pos);
        diamond.setFillColor(sf::Color::Transparent);
        diamond.setOutlineThickness(1.8f);
        diamond.setOutlineColor(col);
        window_.draw(diamond);

        sf::CircleShape center(2.2f);
        center.setOrigin({2.2f, 2.2f});
        center.setPosition(pos);
        center.setFillColor(col);
        window_.draw(center);
    }

    void drawWorldText(const std::string& s, const sf::Vector2f& pos, sf::Color c, unsigned int size) {
        if (!assets_.hasFont) return;
        sf::Text txt(assets_.font, s, size);
        txt.setFillColor(c);
        txt.setOutlineColor({12, 10, 18, c.a});
        txt.setOutlineThickness(1.5f);
        const auto b = txt.getLocalBounds();
        txt.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        txt.setPosition(pos);
        window_.draw(txt);
    }

    void drawUiText(const std::string& s, const sf::Vector2f& pos, sf::Color c, unsigned int size, bool centered = false) {
        if (!assets_.hasFont) return;
        sf::Text txt(assets_.font, s, size);
        txt.setFillColor(c);
        txt.setOutlineColor({10, 10, 16, c.a});
        txt.setOutlineThickness(2.f);
        if (centered) {
            const auto b = txt.getLocalBounds();
            txt.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        }
        txt.setPosition(pos);
        window_.draw(txt);
    }

    static std::string formatTime(float sec) {
        const int total = static_cast<int>(sec);
        const int m = total / 60;
        const int s = total % 60;
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(2) << m << ":" << std::setw(2) << s;
        return oss.str();
    }

    void drawHud() {
        sf::RectangleShape panel({286.f, 122.f});
        panel.setPosition({16.f, 16.f});
        panel.setFillColor({14, 14, 22, 205});
        panel.setOutlineThickness(2.f);
        panel.setOutlineColor({82, 78, 102, 220});
        window_.draw(panel);

        const float barX = 28.f;
        const float barY = 28.f;
        const float barW = 262.f;

        const Player& local = localOp();
        // HP Bar (always shows YOUR OWN health on both Host and Client!)
        sf::RectangleShape hpBg({barW, 20.f});
        hpBg.setPosition({barX, barY});
        hpBg.setFillColor({38, 18, 22});
        hpBg.setOutlineThickness(1.f);
        hpBg.setOutlineColor({104, 62, 68});
        window_.draw(hpBg);

        const float trailFrac = std::clamp(local.displayHp / static_cast<float>(std::max(1, local.maxHp)), 0.f, 1.f);
        sf::RectangleShape hpTrail({barW * trailFrac, 20.f});
        hpTrail.setPosition({barX, barY});
        hpTrail.setFillColor({255, 232, 210, 215});
        window_.draw(hpTrail);

        const float hpFrac = std::clamp(static_cast<float>(local.hp) / static_cast<float>(std::max(1, local.maxHp)), 0.f, 1.f);
        sf::RectangleShape hpFill({barW * hpFrac, 20.f});
        hpFill.setPosition({barX, barY});
        const std::string myTag = (net_.role == NetRole::Client) ? ("P" + std::to_string(mySlot() + 1) + " HP ") : "HP ";
        hpFill.setFillColor(net_.role == NetRole::Client ? slotColor(mySlot()) : sf::Color{218, 48, 68});
        window_.draw(hpFill);
        drawUiText(myTag + std::to_string(local.hp) + "/" + std::to_string(local.maxHp),
                   {barX + barW * 0.5f, barY + 10.f}, {255, 250, 248}, 14, true);

        // Compact Squad HP Bars (all other connected teammates P1..P4!)
        if (net_.role != NetRole::Solo) {
            int row = 0;
            for (int s = 0; s < MAX_PLAYERS; ++s) {
                if (s == mySlot()) continue;
                const bool active = (net_.role == NetRole::Host)
                    ? (s >= 1 && net_.isSlotConnected(s))
                    : ((activeMask_ & (1u << s)) != 0u);
                if (!active) continue;
                const Player& other = (s == 0) ? player_ : remoteAt(s);
                const float py = 146.f + static_cast<float>(row++) * 28.f;
                sf::RectangleShape oPanel({286.f, 24.f});
                oPanel.setPosition({16.f, py});
                oPanel.setFillColor({14, 14, 22, 205});
                oPanel.setOutlineThickness(1.4f);
                oPanel.setOutlineColor({slotColor(s).r, slotColor(s).g, slotColor(s).b, 190});
                window_.draw(oPanel);

                sf::RectangleShape oBg({190.f, 10.f});
                oBg.setPosition({98.f, py + 7.f});
                oBg.setFillColor({28, 22, 30});
                window_.draw(oBg);

                const float oFrac = std::clamp(static_cast<float>(other.hp) / static_cast<float>(std::max(1, other.maxHp)), 0.f, 1.f);
                sf::RectangleShape oFill({190.f * oFrac, 10.f});
                oFill.setPosition({98.f, py + 7.f});
                oFill.setFillColor(other.downed ? sf::Color{255, 76, 72} : slotColor(s));
                window_.draw(oFill);

                drawUiText("P" + std::to_string(s + 1) + (other.downed ? " DOWN" : (" " + std::to_string(other.hp) + "/" + std::to_string(other.maxHp))),
                           {24.f, py + 4.f}, other.downed ? sf::Color{255, 108, 96} : slotColor(s), 11);
            }
        }

        // Ember Nova Fury Bar ([F])
        sf::RectangleShape fBg({barW, 9.f});
        fBg.setPosition({barX, barY + 26.f});
        fBg.setFillColor({34, 18, 14});
        window_.draw(fBg);
        const float fFrac = std::clamp(player_.fury / 100.f, 0.f, 1.f);
        sf::RectangleShape fFill({barW * fFrac, 9.f});
        fFill.setPosition({barX, barY + 26.f});
        fFill.setFillColor(fFrac >= 0.99f
            ? sf::Color{255, static_cast<std::uint8_t>(175 + std::sin(globalTime_ * 12.f) * 60), 48}
            : sf::Color{236, 118, 42});
        window_.draw(fFill);

        // XP Bar (shows YOUR OWN XP on both Host and Client!)
        sf::RectangleShape xpBg({barW, 8.f});
        xpBg.setPosition({barX, barY + 40.f});
        xpBg.setFillColor({18, 28, 38});
        window_.draw(xpBg);
        const float xpFrac = std::clamp(static_cast<float>(local.xp) / static_cast<float>(std::max(1, local.xpNext)), 0.f, 1.f);
        sf::RectangleShape xpFill({barW * xpFrac, 8.f});
        xpFill.setPosition({barX, barY + 40.f});
        xpFill.setFillColor({78, 218, 255});
        window_.draw(xpFill);

        // Dash charge + Nova hint
        const float dashReady = std::clamp(1.f - (player_.dashCooldown / player_.dashMaxCooldown), 0.f, 1.f);
        sf::RectangleShape dBg({96.f, 7.f});
        dBg.setPosition({barX, barY + 56.f});
        dBg.setFillColor({22, 24, 34});
        window_.draw(dBg);
        sf::RectangleShape dFill({96.f * dashReady, 7.f});
        dFill.setPosition({barX, barY + 56.f});
        dFill.setFillColor(dashReady >= 0.99f ? sf::Color{124, 246, 255} : sf::Color{110, 146, 178});
        window_.draw(dFill);
        drawUiText("DASH   " + std::string(player_.fury >= 100.f ? "[F] NOVA READY!" : "[F] NOVA"),
                   {barX + 104.f, barY + 51.f},
                   player_.fury >= 100.f ? sf::Color{255, 214, 72} : sf::Color{178, 192, 212}, 12);

        // Stats row (shows YOUR OWN level, attack & gold on both Host and Client!)
        drawUiText("LV " + std::to_string(local.level) +
                   "  ATK " + std::to_string(local.attack) +
                   "  GOLD " + std::to_string(local.gold),
                   {barX, barY + 74.f}, {255, 224, 128}, 14);

        // Bottom-left pixel-icon quick bar (Potions, Bombs, Active Bow+Arrows, Equipped Sword, Key, Light-Gem, Shop)
        sf::RectangleShape slot({688.f, 44.f});
        slot.setPosition({16.f, static_cast<float>(WIN_H - 60)});
        slot.setFillColor({14, 14, 22, 208});
        slot.setOutlineThickness(2.f);
        slot.setOutlineColor({82, 78, 102, 220});
        window_.draw(slot);

        sf::Sprite potIcon(assets_.potionTex);
        potIcon.setPosition({26.f, static_cast<float>(WIN_H - 50)});
        potIcon.setScale({1.3f, 1.3f});
        window_.draw(potIcon);
        drawUiText("[Q]" + std::to_string(local.potions), {50.f, static_cast<float>(WIN_H - 46)}, {255, 218, 224}, 13);

        sf::Sprite bombIcon(assets_.bombTex);
        bombIcon.setPosition({88.f, static_cast<float>(WIN_H - 50)});
        bombIcon.setScale({1.35f, 1.35f});
        window_.draw(bombIcon);
        drawUiText("[G]" + std::to_string(local.bombs), {114.f, static_cast<float>(WIN_H - 46)}, {255, 168, 92}, 13);

        const GunDef activeGun = getGuns()[static_cast<std::size_t>(std::clamp(local.currentGun, 0, 3))];
        const int curTotalArrows = (net_.role == NetRole::Client)
            ? (local.ammo + local.reserveAmmo)
            : (player_.gunAmmo[static_cast<std::size_t>(player_.currentGun)] + player_.gunReserve[static_cast<std::size_t>(player_.currentGun)]);
        sf::Sprite ammoIcon(assets_.ammoTex);
        ammoIcon.setPosition({154.f, static_cast<float>(WIN_H - 50)});
        ammoIcon.setScale({1.35f, 1.35f});
        window_.draw(ammoIcon);
        const std::string ammoTxt = std::to_string(curTotalArrows) + " " + activeGun.arrowName + "  [" + activeGun.name + "]";
        drawUiText(ammoTxt, {178.f, static_cast<float>(WIN_H - 46)},
                   curTotalArrows == 0 ? sf::Color{255, 92, 82}
                   : (local.holdingSword ? sf::Color{140, 148, 168} : activeGun.tracerColor), 11);

        const auto activeSwi = static_cast<std::size_t>(std::clamp(local.currentSword, 0, 4));
        const SwordDef activeSw = getSwords()[activeSwi];
        sf::Sprite swIcon(assets_.swordTexSet[activeSwi]);
        swIcon.setPosition({358.f, static_cast<float>(WIN_H - 46)});
        swIcon.setScale({0.48f, 0.48f});
        window_.draw(swIcon);
        // Subtle holding mode hint on HUD quick bar
        drawUiText((local.holdingSword ? "* " : "") + activeSw.name, {392.f, static_cast<float>(WIN_H - 46)},
                   local.holdingSword ? activeSw.arcColor : sf::Color{148, 158, 178}, 11);

        sf::Sprite keyIcon(assets_.keyTex);
        keyIcon.setPosition({488.f, static_cast<float>(WIN_H - 50)});
        keyIcon.setScale({1.2f, 1.2f});
        keyIcon.setColor(local.hasKey ? sf::Color::White : sf::Color{90, 90, 100, 160});
        window_.draw(keyIcon);

        // Splinter Cell–inspired Shadow / Light-Gem indicator
        const bool isHidden = local.lightExposure < 0.36f;
        const bool isDim = local.lightExposure < 0.68f;
        const sf::Color gemCol = isHidden ? sf::Color{82, 246, 178}
                               : isDim ? sf::Color{255, 206, 86}
                                       : sf::Color{255, 246, 206};
        sf::CircleShape gem(9.f, 4);
        gem.setOrigin({9.f, 9.f});
        gem.setPosition({526.f, static_cast<float>(WIN_H - 38)});
        gem.setFillColor({gemCol.r, gemCol.g, gemCol.b, static_cast<std::uint8_t>(isHidden ? 130 : 230)});
        gem.setOutlineThickness(2.f);
        gem.setOutlineColor(gemCol);
        window_.draw(gem);
        drawUiText(isHidden ? "SHADOW" : (isDim ? "DIM" : "LIT"),
                   {542.f, static_cast<float>(WIN_H - 46)}, gemCol, 13);

        drawUiText("[B] SHOP", {616.f, static_cast<float>(WIN_H - 46)}, {118, 242, 255}, 13);

        if (player_.carryingBody) {
            drawUiText("CARRYING BODY — [E] CLOSET (+15G) OR DARK SHADOW (+10G)",
                       {WIN_W * 0.5f, static_cast<float>(WIN_H - 96)}, {255, 224, 112}, 15, true);
        }

        // Top-center floor badge + Manor Alarm Curse level
        const std::string floorText = "FLOOR " + std::to_string(floor_) + " - " + dungeon_.biome.name +
                                      (dungeon_.isBossFloor ? " (LORD)" : "");
        drawUiText(floorText, {WIN_W * 0.5f, 26.f}, {244, 232, 204}, 18, true);

        const std::string alarmTxt = (hauntAlert_ == 0) ? "MANOR: CALM"
                                   : (hauntAlert_ < 3) ? ("HUNTED  " + std::to_string(hauntAlert_) + "/3")
                                                       : "LOCKDOWN! ENEMIES ENRAGED";
        const sf::Color alarmCol = (hauntAlert_ == 0) ? sf::Color{116, 240, 186}
                                 : (hauntAlert_ < 3) ? sf::Color{255, 206, 76}
                                                     : sf::Color{255, 68, 62};
        drawUiText(alarmTxt, {WIN_W * 0.5f, 52.f}, alarmCol, 15, true);

        if (localOp().downed && (anyPlayerAlive() || net_.role == NetRole::Client)) {
            drawUiText("DOWNED — SPECTATING SQUAD (CLEAR FLOOR TO REVIVE!)",
                       {WIN_W * 0.5f, 82.f}, {255, 196, 86}, 17, true);
        }

        if (net_.role == NetRole::Client && (hostLeftGame_ || net_.timeSincePeerPkt > PEER_STALE_SEC)) {
            const std::string netBanner = hostLeftGame_
                ? "HOST CLOSED SESSION — PRESS PAUSE [||] FOR MENU"
                : ("RECONNECTING TO HOST... (" + std::to_string(static_cast<int>(net_.timeSincePeerPkt)) + "s)");
            drawUiText(netBanner, {WIN_W * 0.5f, 108.f},
                       hostLeftGame_ ? sf::Color{255, 86, 72} : sf::Color{255, 196, 86}, 18, true);
        } else if (net_.role == NetRole::Host && anyRemoteSaved() && !net_.peerConnected) {
            drawUiText("SQUAD DISCONNECTED — WAITING TO RECONNECT",
                       {WIN_W * 0.5f, 108.f}, {255, 196, 86}, 15, true);
        } else if (reconnectToastTimer_ > 0.f && !reconnectToast_.empty()) {
            const float a = std::min(1.f, reconnectToastTimer_);
            drawUiText(reconnectToast_, {WIN_W * 0.5f, 108.f},
                       {118, 255, 224, static_cast<std::uint8_t>(a * 255.f)}, 17, true);
        }

        if (player_.comboHits >= 2) {
            drawUiText(std::to_string(player_.comboHits) + "x STREAK!",
                       {WIN_W * 0.5f, 76.f}, {255, 196, 76}, 17, true);
        }

        if (floorBannerTimer_ > 0.f) {
            const float a = std::min(1.f, floorBannerTimer_);
            drawUiText(dungeon_.isBossFloor ? "THE MANOR LORD AWAKENS" : ("ENTERING " + dungeon_.biome.name),
                       {WIN_W * 0.5f, WIN_H * 0.24f},
                       {255, 228, 168, static_cast<std::uint8_t>(a * 255.f)}, 28, true);
        }

        for (const auto& ep : enemies_) {
            if (ep->kind == EnemyKind::Warden) {
                const float bw = 480.f;
                const float bx = (WIN_W - bw) * 0.5f;
                const float by = static_cast<float>(WIN_H - 68);
                sf::RectangleShape bg({bw, 18.f});
                bg.setPosition({bx, by});
                bg.setFillColor({26, 12, 18, 220});
                bg.setOutlineThickness(2.f);
                bg.setOutlineColor(ep->enraged ? sf::Color{255, 78, 52} : sf::Color{224, 168, 56});
                window_.draw(bg);
                const float f = std::clamp(static_cast<float>(ep->hp) / static_cast<float>(ep->maxHp), 0.f, 1.f);
                sf::RectangleShape fg({bw * f, 18.f});
                fg.setPosition({bx, by});
                fg.setFillColor(ep->enraged ? sf::Color{242, 42, 36} : sf::Color{214, 58, 42});
                window_.draw(fg);
                drawUiText(std::string(ep->enraged ? "ENRAGED MANOR LORD  " : "LORD OF THE MANOR  ") +
                           std::to_string(ep->hp) + "/" + std::to_string(ep->maxHp),
                           {WIN_W * 0.5f, by - 14.f}, {255, 214, 112}, 16, true);
                break;
            }
        }
    }

    void drawMinimap() {
        constexpr float cell = 3.5f;
        const float mw = MAP_W * cell;
        const float mh = MAP_H * cell;
        const float ox = WIN_W - mw - 18.f;
        const float oy = 16.f;

        sf::RectangleShape bg({mw + 8.f, mh + 8.f});
        bg.setPosition({ox - 4.f, oy - 4.f});
        bg.setFillColor({10, 10, 16, 205});
        bg.setOutlineThickness(2.f);
        bg.setOutlineColor({82, 78, 102, 220});
        window_.draw(bg);

        sf::RectangleShape px({cell, cell});
        for (int y = 0; y < MAP_H; ++y) {
            for (int x = 0; x < MAP_W; ++x) {
                if (!dungeon_.isExplored(x, y)) continue;
                const TileType t = dungeon_.getTile(x, y);
                if (t == TileType::Void) continue;
                px.setPosition({ox + x * cell, oy + y * cell});
                if (t == TileType::StairsOpen) px.setFillColor({96, 240, 255});
                else if (t == TileType::StairsLocked) px.setFillColor({224, 152, 58});
                else if (isSolidTile(t)) px.setFillColor({88, 86, 112});
                else px.setFillColor({44, 48, 62});
                window_.draw(px);
            }
        }

        for (const auto& sh : dungeon_.shrines) {
            if (sh.used) continue;
            const int tx = static_cast<int>(sh.pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(sh.pos.y) / TILE_SIZE;
            if (!dungeon_.isExplored(tx, ty)) continue;
            sf::RectangleShape dot({cell + 1.f, cell + 1.f});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor({92, 248, 196});
            window_.draw(dot);
        }

        for (const auto& ch : dungeon_.chests) {
            if (ch.opened) continue;
            const int tx = static_cast<int>(ch.pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(ch.pos.y) / TILE_SIZE;
            if (!ch.hasKey && !dungeon_.isExplored(tx, ty)) continue;
            sf::RectangleShape dot({cell + 1.5f, cell + 1.5f});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor(ch.hasKey ? sf::Color{255, 224, 68} : sf::Color{216, 148, 62});
            window_.draw(dot);
        }

        for (const auto& ep : enemies_) {
            const int tx = static_cast<int>(ep->pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(ep->pos.y) / TILE_SIZE;
            if (!dungeon_.isExplored(tx, ty) && ep->kind != EnemyKind::Warden) continue;
            sf::RectangleShape dot({cell + 1.f, cell + 1.f});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor(ep->kind == EnemyKind::Warden ? sf::Color{255, 52, 52}
                           : ep->runningToAlarm ? sf::Color{255, 224, 68}
                                                : sf::Color{224, 72, 72});
            window_.draw(dot);
        }

        // Shadow closets (purple-teal) & dead bodies (dim gray)
        for (const auto& cl : dungeon_.closets) {
            const int tx = static_cast<int>(cl.pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(cl.pos.y) / TILE_SIZE;
            if (!dungeon_.isExplored(tx, ty)) continue;
            sf::RectangleShape dot({cell, cell});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor({126, 98, 178});
            window_.draw(dot);
        }
        for (const auto& co : dungeon_.corpses) {
            if (co.hidden) continue;
            const int tx = static_cast<int>(co.pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(co.pos.y) / TILE_SIZE;
            if (!dungeon_.isExplored(tx, ty)) continue;
            sf::RectangleShape dot({cell, cell});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor({178, 168, 168});
            window_.draw(dot);
        }
        // Alarm Panels (amber idle, flashing red active)
        for (const auto& al : dungeon_.alarms) {
            const int tx = static_cast<int>(al.pos.x) / TILE_SIZE;
            const int ty = static_cast<int>(al.pos.y) / TILE_SIZE;
            if (!al.active && !dungeon_.isExplored(tx, ty)) continue;
            sf::RectangleShape dot({cell + 1.5f, cell + 1.5f});
            dot.setPosition({ox + tx * cell, oy + ty * cell});
            dot.setFillColor(al.active
                ? (static_cast<int>(globalTime_ * 8.f) % 2 == 0 ? sf::Color{255, 42, 38} : sf::Color{255, 224, 96})
                : sf::Color{218, 162, 56});
            window_.draw(dot);
        }

        // Player marker (+ partner marker + Co-Op PING / LAG display!)
        const int ptx = static_cast<int>(player_.pos.x) / TILE_SIZE;
        const int pty = static_cast<int>(player_.pos.y) / TILE_SIZE;
        sf::RectangleShape pd({cell + 2.f, cell + 2.f});
        pd.setPosition({ox + ptx * cell - 1.f, oy + pty * cell - 1.f});
        pd.setFillColor({110, 255, 168});
        window_.draw(pd);

        if (net_.role != NetRole::Solo && (net_.peerConnected || anyRemoteSaved())) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                const bool on = (net_.role == NetRole::Host)
                    ? (net_.isSlotConnected(s) || hasSavedRemote_[static_cast<std::size_t>(s - 1)])
                    : ((activeMask_ & (1u << s)) != 0u);
                if (!on) continue;
                const Player& rp = remoteAt(s);
                const int qtx = static_cast<int>(rp.pos.x) / TILE_SIZE;
                const int qty = static_cast<int>(rp.pos.y) / TILE_SIZE;
                sf::RectangleShape qd({cell + 2.f, cell + 2.f});
                qd.setPosition({ox + qtx * cell - 1.f, oy + qty * cell - 1.f});
                qd.setFillColor(slotColor(s));
                window_.draw(qd);
            }
            const int squadCnt = (net_.role == NetRole::Host)
                ? (1 + net_.connectedClientCount())
                : static_cast<int>((activeMask_ & 1u) + ((activeMask_ >> 1) & 1u) + ((activeMask_ >> 2) & 1u) + ((activeMask_ >> 3) & 1u));
            const bool offline = !net_.peerConnected;
            const bool lost = (net_.timeSincePeerPkt > PEER_STALE_SEC);
            const std::string pingTxt = offline ? "WAIT"
                                      : lost ? "RECONNECTING..."
                                      : (net_.pingMs < 0) ? "PING: -- ms"
                                                          : ("PING: " + std::to_string(net_.pingMs) + " ms");
            const sf::Color pingCol = offline ? sf::Color{255, 196, 86}
                                    : lost ? sf::Color{255, 86, 68}
                                    : (net_.pingMs < 0) ? sf::Color{198, 208, 228}
                                    : (net_.pingMs < 60) ? sf::Color{96, 255, 178}
                                    : (net_.pingMs < 140) ? sf::Color{255, 214, 72}
                                                          : sf::Color{255, 86, 68};
            const std::string roleTag = (net_.role == NetRole::Host)
                ? ("HOST " + std::to_string(squadCnt) + "/4  ·  ")
                : ("P" + std::to_string(mySlot() + 1) + " " + std::to_string(squadCnt) + "/4  ·  ");
            drawUiText(roleTag + pingTxt, {ox + mw * 0.5f, oy + mh + 18.f}, pingCol, 13, true);
            drawUiText("MAP #" + std::to_string(net_.floorSeed) + "  (RUN " + std::to_string(runId_) + ")",
                       {ox + mw * 0.5f, oy + mh + 34.f}, {168, 178, 198}, 11, true);
        }
    }

    void handleTitleClick(const sf::Vector2f& mp) {
        if (menuSubPage_ == 1 || menuSubPage_ == 2) {
            menuSubPage_ = 0;
            audio_.play(Sfx::Swap, 44.f);
        } else if (menuSubPage_ == 3) {
            // Host Co-Op Lobby: [0] READY toggle, [1] START MATCH (gated until ALL ready!), [2] ROOM CODE, [3] CANCEL
            if (keypadRects_.size() >= 1 && keypadRects_[0].contains(mp)) {
                readyMask_ ^= 1u;
                audio_.play(Sfx::Swap, 46.f);
            } else if (keypadRects_.size() >= 2 && keypadRects_[1].contains(mp)) {
                tryStartLobbyMatch();
            } else if (keypadRects_.size() >= 3 && keypadRects_[2].contains(mp)) {
                net_.startRelayHost();
                readyMask_ = 0;
                audio_.play(Sfx::Swap, 48.f);
            } else if (keypadRects_.size() >= 4 && keypadRects_[3].contains(mp)) {
                net_.close();
                readyMask_ = 0;
                lobbyStarted_ = false;
                menuSubPage_ = 0;
            }
        } else if (menuSubPage_ == 5) {
            // Client Pre-Match Ready-Up Lobby: [0] READY toggle, [1] LEAVE
            if (keypadRects_.size() >= 1 && keypadRects_[0].contains(mp)) {
                const bool next = ((readyMask_ & (1u << mySlot())) == 0u);
                if (next) readyMask_ |= static_cast<std::uint8_t>(1u << mySlot());
                else readyMask_ &= static_cast<std::uint8_t>(~(1u << mySlot()));
                net_.sendReady(next);
                audio_.play(Sfx::Swap, 46.f);
            } else if (keypadRects_.size() >= 2 && keypadRects_[1].contains(mp)) {
                net_.close();
                readyMask_ = 0;
                lobbyStarted_ = false;
                menuSubPage_ = 0;
            }
        } else if (menuSubPage_ == 4) {
            // [0] = ROOM CODE tab, [1] = LAN IP tab
            if (keypadRects_.size() >= 2 && keypadRects_[0].contains(mp)) {
                joinCodeMode_ = true;
                audio_.play(Sfx::Swap, 42.f);
                return;
            }
            if (keypadRects_.size() >= 2 && keypadRects_[1].contains(mp)) {
                joinCodeMode_ = false;
                audio_.play(Sfx::Swap, 42.f);
                return;
            }
            if (joinCodeMode_) {
                // [2..33] = 32 chars (ABCDEFGHJKLMNPQRSTUVWXYZ23456789), [34]=DEL, [35]=JOIN, [36]=BACK
                static constexpr const char* ALPHA = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
                for (std::size_t i = 2; i < keypadRects_.size() && i < 37; ++i) {
                    if (!keypadRects_[i].contains(mp)) continue;
                    audio_.play(Sfx::Swap, 38.f);
                    if (i == 34) { if (!joinCode_.empty()) joinCode_.pop_back(); }
                    else if (i == 35) { net_.startRelayClient(joinCode_); }
                    else if (i == 36) { net_.close(); menuSubPage_ = 0; }
                    else if (joinCode_.size() < 4) { joinCode_.push_back(ALPHA[i - 2]); }
                    break;
                }
            } else {
                // [2..13] = 1..9,.,0,DEL, [14]=JOIN, [15]=BACK
                const char* keys[] = {"1","2","3","4","5","6","7","8","9",".","0","DEL"};
                for (std::size_t i = 2; i < keypadRects_.size() && i < 16; ++i) {
                    if (!keypadRects_[i].contains(mp)) continue;
                    audio_.play(Sfx::Swap, 38.f);
                    if (i == 13) { if (!joinIp_.empty()) joinIp_.pop_back(); }
                    else if (i == 14) { net_.startClient(joinIp_); }
                    else if (i == 15) { net_.close(); menuSubPage_ = 0; }
                    else if (joinIp_.size() < 20) { joinIp_ += keys[i - 2]; }
                    break;
                }
            }
        } else {
            for (std::size_t i = 0; i < menuBtnRects_.size(); ++i) {
                if (menuBtnRects_[i].contains(mp)) {
                    activateMenuItem(static_cast<int>(i));
                    break;
                }
            }
        }
    }

    void tryStartLobbyMatch() {
        // Solo host (0 clients) can start anytime; with clients, ALL connected players MUST be READY!
        if (net_.connectedClientCount() > 0 && !allConnectedPlayersReady()) {
            reconnectToast_ = "WAITING FOR ALL PLAYERS TO PRESS READY!";
            reconnectToastTimer_ = 2.0f;
            audio_.play(Sfx::EmptyClick, 56.f);
            return;
        }
        lobbyStarted_ = true;
        forceFullSync_ = true;
        readyMask_ = 0;
        mode_ = GameMode::Playing;
        audio_.play(Sfx::Stairs, 64.f, 1.15f);
        if (net_.peerConnected) {
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s)) {
                    const Player& rp = remoteAt(s);
                    net_.sendWelcome(s, runId_, net_.floorSeed, floor_, false, true,
                                     player_.pos.x, player_.pos.y, rp.pos.x, rp.pos.y);
                }
            }
            net_.sendSnapshot(buildSnapshot());
        }
    }

    void handleHostJoin(int slot, std::uint32_t joinToken, bool isRejoinHint) {
        if (slot < 1 || slot > MAX_REMOTE_PLAYERS) return;
        const auto idx = static_cast<std::size_t>(slot - 1);
        Player& rp = remoteAt(slot);
        const bool isRejoin = isRejoinHint || (hasSavedRemote_[idx] && joinToken != 0u && joinToken == savedRemoteTokens_[idx]);
        if (isRejoin) {
            if (dungeon_.rectCollidesSolid(rp.bounds())) {
                rp.pos = dungeon_.findSafeSpawnNear(player_.pos, rp.halfSize, slotSpawnOffset(slot));
            }
            rp.vel = {0.f, 0.f};
            rp.invulnTimer = 1.6f;
            reconnectToast_ = "P" + std::to_string(slot + 1) + " RECONNECTED!";
            reconnectToastTimer_ = 2.4f;
            addFloat(reconnectToast_, rp.pos + sf::Vector2f{0.f, -26.f}, slotColor(slot), 15);
            audio_.play(Sfx::Buy, 60.f, 1.15f);
        } else {
            if (hasSavedRemote_[idx]) rp = Player{};
            rp.pos = dungeon_.findSafeSpawnNear(player_.pos, rp.halfSize, slotSpawnOffset(slot));
            rp.vel = {0.f, 0.f};
            rp.hp = rp.maxHp;
            rp.displayHp = static_cast<float>(rp.maxHp);
            rp.carryingBody = false;
            rp.invulnTimer = 1.6f;
            savedRemoteTokens_[idx] = joinToken;
            hasSavedRemote_[idx] = true;
            // New player joining lobby starts NOT READY so everyone must click READY!
            if (!lobbyStarted_) readyMask_ &= static_cast<std::uint8_t>(~(1u << slot));
            reconnectToast_ = "P" + std::to_string(slot + 1) + " JOINED!";
            reconnectToastTimer_ = 2.2f;
            addFloat(reconnectToast_, rp.pos + sf::Vector2f{0.f, -26.f}, slotColor(slot), 15);
            audio_.play(Sfx::Buy, 66.f);
        }
        remoteIns_[idx] = RemoteInput{};
        remoteLatches_[idx] = 0;
        activeMask_ = computeActiveMask();
        forceFullSync_ = true;
        spawnBurst(rp.pos, slotColor(slot), 18, 130.f, true);
        net_.sendWelcome(slot, runId_, net_.floorSeed, floor_, isRejoin, true,
                         player_.pos.x, player_.pos.y, rp.pos.x, rp.pos.y);
        net_.sendSnapshot(buildSnapshot());
    }

    void pollLobbyNet(float dt) {
        if (net_.role == NetRole::Solo) return;
        net_.tickTimers(dt);
        const auto res = net_.poll();
        if (net_.role == NetRole::Host) {
            for (const auto& ev : res.hostEvents) {
                if (ev.type == PktType::Join) handleHostJoin(ev.slot, ev.token, ev.isReconnect);
                else if (ev.type == PktType::Ready) {
                    if (ev.value != 0) readyMask_ |= static_cast<std::uint8_t>(1u << ev.slot);
                    else readyMask_ &= static_cast<std::uint8_t>(~(1u << ev.slot));
                    audio_.play(Sfx::Swap, 46.f, ev.value ? 1.15f : 0.9f);
                } else if (ev.type == PktType::Leave) {
                    readyMask_ &= static_cast<std::uint8_t>(~(1u << ev.slot));
                }
            }
            for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
                if (net_.isSlotConnected(s) && net_.peers[static_cast<std::size_t>(s - 1)].timeSincePkt >= PEER_TIMEOUT_SEC) {
                    net_.markPeerTimedOut(s);
                    readyMask_ &= static_cast<std::uint8_t>(~(1u << s));
                }
            }
            // Stream live squad & READY status to all lobby clients (~10 Hz)
            lobbySnapTimer_ += dt;
            if (lobbySnapTimer_ >= 0.1f && net_.peerConnected) {
                lobbySnapTimer_ = 0.f;
                net_.sendSnapshot(buildSnapshot());
            }
        } else if (net_.role == NetRole::Client) {
            if (res.gotWelcome) {
                applyWelcome(res);
                if (lobbyStarted_ || res.welcomeReconnect) {
                    mode_ = GameMode::Playing;
                    audio_.play(Sfx::Stairs, 62.f, 1.15f);
                } else {
                    menuSubPage_ = 5; // Pre-Match Ready-Up Lobby!
                    audio_.play(Sfx::Buy, 60.f, 1.1f);
                }
            }
            if (res.gotSnapshot) {
                activeMask_ = res.snapshot.activeMask;
                readyMask_ = res.snapshot.readyMask;
                if ((res.snapshot.gameMode & 2u) != 0u) {
                    lobbyStarted_ = true;
                    applySnapshot(res.snapshot);
                    mode_ = GameMode::Playing;
                    audio_.play(Sfx::Stairs, 62.f, 1.15f);
                }
            } else if (!net_.peerConnected && !net_.usingRelay) {
                joinRetryTimer_ += dt;
                if (joinRetryTimer_ >= RECONNECT_RETRY_SEC) {
                    joinRetryTimer_ = 0.f;
                    net_.sendJoin();
                }
            }
        }
    }

    void applyWelcome(const NetSession::PollResult& res) {
        hostLeftGame_ = false;
        const bool isNewRunOrMap = (res.welcomeRunId != runId_ || res.welcomeFloor != floor_ || res.welcomeSeed != net_.floorSeed);
        lastRxRunId_ = res.welcomeRunId;
        runId_ = res.welcomeRunId;
        lastRxSnapSeq_ = 0;
        snapNextPartnerPos_ = true;
        snapNextPlayerPos_ = true;
        pendingTouch_ = InputState{};
        if (!res.welcomeReconnect || isNewRunOrMap) {
            if (isNewRunOrMap) runTimer_ = 0.f;
            loadFloor(res.welcomeFloor, false, res.welcomeSeed);
        }
        if (res.hasSpawnPos) {
            player_.pos = {res.welcomeP1X, res.welcomeP1Y};
            Player& me = localOp();
            me.pos = {res.welcomeMyX, res.welcomeMyY};
            player_.vel = {0.f, 0.f};
            me.vel = {0.f, 0.f};
            camPos_ = me.pos;
            dungeon_.updateExplored(player_.pos, 6);
            dungeon_.updateExplored(me.pos, 6);
        }
        reconnectToast_ = res.welcomeReconnect ? "RECONNECTED TO HOST!" : ("JOINED AS P" + std::to_string(mySlot() + 1) + "!");
        reconnectToastTimer_ = 2.2f;
    }

    void requestCoopRestart() {
        if (net_.role == NetRole::Client) {
            const std::uint8_t bit = static_cast<std::uint8_t>(1u << mySlot());
            if (mode_ == GameMode::GameOver && (readyMask_ & bit) != 0u) return;
            readyMask_ |= bit;
            net_.sendRestartRequest();
            addFloat(mode_ == GameMode::GameOver ? "OK SENT — WAITING FOR SQUAD" : "WAITING FOR HOST...",
                     localOp().pos, {118, 255, 214}, 15);
            return;
        }
        if (mode_ == GameMode::GameOver && net_.role == NetRole::Host && net_.peerConnected) {
            readyMask_ |= 1u;
            if (!allConnectedPlayersReady()) {
                audio_.play(Sfx::Swap, 54.f, 1.1f);
                net_.sendSnapshot(buildSnapshot());
                return;
            }
        }
        readyMask_ = 0;
        lobbyStarted_ = true;
        ++runId_;
        txSnapSeq_ = 0;
        forceFullSync_ = true;
        startNewRun(false);
        if (net_.role == NetRole::Host && net_.peerConnected) {
            net_.sendSnapshot(buildSnapshot());
        }
    }

    void updateHostNet(float dt) {
        net_.tickTimers(dt);
        const std::uint32_t nowMs = static_cast<std::uint32_t>(pingClock_.getElapsedTime().asMilliseconds());
        const auto res = net_.poll(nowMs);
        for (const auto& ev : res.hostEvents) {
            const auto idx = static_cast<std::size_t>(std::clamp(ev.slot, 1, MAX_REMOTE_PLAYERS) - 1);
            if (ev.type == PktType::Leave) {
                remoteIns_[idx] = RemoteInput{};
                remoteLatches_[idx] = 0;
                readyMask_ &= static_cast<std::uint8_t>(~(1u << ev.slot));
                reconnectToast_ = "P" + std::to_string(ev.slot + 1) + " LEFT — CAN REJOIN";
                reconnectToastTimer_ = 2.4f;
                addFloat("P" + std::to_string(ev.slot + 1) + " LEFT", remoteAt(ev.slot).pos + sf::Vector2f{0.f, -24.f}, {255, 196, 86}, 14);
            } else if (ev.type == PktType::Join) {
                handleHostJoin(ev.slot, ev.token, ev.isReconnect);
            } else if (ev.type == PktType::Ready) {
                if (ev.value != 0) readyMask_ |= static_cast<std::uint8_t>(1u << ev.slot);
                else readyMask_ &= static_cast<std::uint8_t>(~(1u << ev.slot));
            } else if (ev.type == PktType::Restart) {
                if (mode_ == GameMode::GameOver) {
                    readyMask_ |= static_cast<std::uint8_t>(1u << ev.slot);
                    audio_.play(Sfx::Swap, 54.f, 1.2f);
                    if (!allConnectedPlayersReady()) {
                        net_.sendSnapshot(buildSnapshot());
                        continue;
                    }
                }
                readyMask_ = 0;
                lobbyStarted_ = true;
                ++runId_;
                txSnapSeq_ = 0;
                forceFullSync_ = true;
                startNewRun(false);
                net_.sendSnapshot(buildSnapshot());
                return;
            } else if (ev.type == PktType::LevelUpPick) {
                applyUpgradeToPlayer(remoteAt(ev.slot), static_cast<int>(ev.value));
                spawnBurst(remoteAt(ev.slot).pos, slotColor(ev.slot), 20, 140.f, true);
            } else if (ev.type == PktType::ShopBuy) {
                applyShopAction(remoteAt(ev.slot), static_cast<int>(ev.value), true);
                if (net_.peerConnected) net_.sendSnapshot(buildSnapshot());
            } else if (ev.type == PktType::Input && mode_ == GameMode::Playing) {
                if (ev.isReconnect) {
                    remoteAt(ev.slot).invulnTimer = std::max(remoteAt(ev.slot).invulnTimer, 1.0f);
                    forceFullSync_ = true;
                    addFloat("P" + std::to_string(ev.slot + 1) + " BACK!", remoteAt(ev.slot).pos + sf::Vector2f{0.f, -24.f}, slotColor(ev.slot), 14);
                }
                remoteIns_[idx] = ev.input;
                remoteLatches_[idx] |= (ev.input.mask & 0x17eu);
            }
        }
        for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
            const auto idx = static_cast<std::size_t>(s - 1);
            if (net_.isSlotConnected(s) && net_.peers[idx].timeSincePkt >= PEER_TIMEOUT_SEC) {
                net_.markPeerTimedOut(s);
                remoteIns_[idx] = RemoteInput{};
                remoteLatches_[idx] = 0;
                readyMask_ &= static_cast<std::uint8_t>(~(1u << s));
                reconnectToast_ = "P" + std::to_string(s + 1) + " DISCONNECTED";
                reconnectToastTimer_ = 2.4f;
                addFloat("P" + std::to_string(s + 1) + " OFFLINE", remoteAt(s).pos + sf::Vector2f{0.f, -24.f}, {255, 118, 96}, 14);
            }
        }
        pingTimer_ += dt;
        if (pingTimer_ >= 0.5f && net_.peerConnected) {
            pingTimer_ = 0.f;
            net_.sendPing(nowMs);
        }
        netSendTimer_ += dt;
        if (netSendTimer_ >= 0.033f && net_.peerConnected) {
            netSendTimer_ = 0.f;
            net_.sendSnapshot(buildSnapshot());
        }
    }

    void applyRemoteInputToSlot(int slot, float dt) {
        const auto idx = static_cast<std::size_t>(std::clamp(slot, 1, MAX_REMOTE_PLAYERS) - 1);
        Player& partner_ = remotes_[idx];
        const RemoteInput& remoteIn_ = remoteIns_[idx];
        std::uint16_t& remoteActionLatch_ = remoteLatches_[idx];
        float& partnerInteractCd_ = remoteInteractCds_[idx];
        const std::string pTag = "P" + std::to_string(slot + 1) + " ";
        if (partner_.gunCooldown > 0.f) partner_.gunCooldown -= dt;
        if (partner_.knifeCooldown > 0.f) partner_.knifeCooldown -= dt;
        if (partner_.bombCooldown > 0.f) partner_.bombCooldown -= dt;
        if (partner_.dashCooldown > 0.f) partner_.dashCooldown -= dt;
        if (partner_.invulnTimer > 0.f) partner_.invulnTimer -= dt;
        if (partnerInteractCd_ > 0.f) partnerInteractCd_ -= dt;
        if (partner_.muzzleFlash > 0.f) partner_.muzzleFlash = std::max(0.f, partner_.muzzleFlash - dt * 10.f);
        if (partner_.attackTimer > 0.f) partner_.attackTimer -= dt;
        if (partner_.reloadTimer > 0.f) {
            partner_.reloadTimer -= dt;
            if (partner_.reloadTimer <= 0.f) {
                partner_.reloadTimer = 0.f;
                const auto gi = static_cast<std::size_t>(std::clamp(partner_.currentGun, 0, 3));
                const GunDef gun = getGuns()[gi];
                const int take = std::min(gun.maxMag - partner_.ammo, partner_.reserveAmmo);
                if (take > 0) {
                    partner_.ammo += take;
                    partner_.reserveAmmo -= take;
                    audio_.play(Sfx::Ammo, 56.f, 1.24f);
                }
            }
        }

        // Compute partner shadow exposure for hiding bodies in dark corners
        float pExp = partner_.sneaking ? 0.14f : 0.30f;
        for (const auto& t : dungeon_.torches) {
            if (!t.lit) continue;
            const float d = length(partner_.pos - t.pos);
            if (d < 135.f) pExp = std::max(pExp, (1.f - d / 135.f) * (partner_.sneaking ? 0.65f : 0.88f));
        }
        partner_.lightExposure = pExp;

        partner_.sneaking = (remoteIn_.mask & 1u) != 0;
        const sf::Vector2f mv = normalize({remoteIn_.moveX, remoteIn_.moveY});
        float spd = partner_.sneaking ? partner_.moveSpeed * 0.56f : partner_.moveSpeed;
        if (partner_.carryingBody) spd *= 0.72f;
        dungeon_.moveAndCollide(partner_.pos, partner_.halfSize, mv * spd * dt);
        dungeon_.updateExplored(partner_.pos, 6);
        partner_.aimDir = normalize({remoteIn_.aimX, remoteIn_.aimY});
        if (length(partner_.aimDir) < 0.1f) partner_.aimDir = {1.f, 0.f};
        partner_.facingLeft = partner_.aimDir.x < -0.1f;

        const std::uint16_t act = remoteActionLatch_;
        remoteActionLatch_ = 0;

        if ((act & (1u << 8)) && !partner_.carryingBody) {
            cycleSwordFor(partner_, true);
        }
        if ((act & (1u << 1)) && partner_.gunCooldown <= 0.f && !partner_.carryingBody) {
            int totalA = partner_.ammo + partner_.reserveAmmo;
            if (totalA <= 0) {
                audio_.play(Sfx::EmptyClick, 46.f);
                partner_.gunCooldown = 0.25f;
            } else {
                const auto gi = static_cast<std::size_t>(std::clamp(partner_.currentGun, 0, 3));
                const GunDef gun = getGuns()[gi];
                totalA -= 1;
                partner_.ammo = std::min(gun.maxMag, totalA);
                partner_.reserveAmmo = std::max(0, totalA - partner_.ammo);
                partner_.gunAmmo[gi] = partner_.ammo;
                partner_.gunReserve[gi] = partner_.reserveAmmo;
                partner_.gunCooldown = gun.fireCd;
                partner_.holdingSword = false;
                partner_.muzzleFlash = 1.f;
                const sf::Vector2f spawn = partner_.pos + partner_.aimDir * 14.f;
                const int baseDmg = std::max(1, static_cast<int>(partner_.attack * gun.dmgMult));
                const float baseAng = std::atan2(partner_.aimDir.y, partner_.aimDir.x);
                const int pierce = (gun.arrowClass == 1) ? 2 : 0;
                for (int p = 0; p < gun.pellets; ++p) {
                    const float off = (gun.pellets > 1)
                        ? (static_cast<float>(p) / static_cast<float>(gun.pellets - 1) - 0.5f) * gun.spread
                        : rng_.rangeFloat(-gun.spread * 0.5f, gun.spread * 0.5f);
                    const float a = baseAng + off;
                    const sf::Vector2f dir{std::cos(a), std::sin(a)};
                    projectiles_.push_back({spawn, dir * gun.speed, 3.8f, baseDmg, 1.8f, gun.tracerColor, true,
                                            spawn, gun.optRange, gun.maxRange, gun.arrowClass, pierce});
                }
                audio_.play(Sfx::SilentShot, 52.f, 1.05f);
                emitSound(partner_.pos, gun.noiseRadius, gun.arrowClass == 3, gun.tracerColor);
            }
        }
        if ((act & (1u << 2)) && partner_.knifeCooldown <= 0.f && !partner_.carryingBody) {
            partner_.knifeCooldown = 0.30f;
            partner_.attackTimer = 0.18f;
            partner_.holdingSword = true;
            partner_.comboStep = (partner_.comboStep + 1) % 2;
            const auto swi = static_cast<std::size_t>(std::clamp(partner_.currentSword, 0, 4));
            const SwordDef sw = getSwords()[swi];
            const float ang = std::atan2(partner_.aimDir.y, partner_.aimDir.x);
            slashes_.push_back({partner_.pos, ang, 1.48f, (partner_.knifeReach + sw.reachBonus) * 0.92f, 0.15f, 0.15f, sw.arcColor, sw.effect != SwordEffect::None});
            bool hit = false;
            for (auto it = enemies_.begin(); it != enemies_.end();) {
                Enemy& e = **it;
                // Slightly forgiving hit radius (76px) for smooth high-ping Wi-Fi backstabs!
                if (distSq(e.pos, partner_.pos) <= 76.f * 76.f) {
                    hit = true;
                    const bool back = isBehindEnemy(partner_.pos, e);
                    const int dmg = back ? std::max(e.hp, static_cast<int>(partner_.attack * sw.dmgMult * sw.backstabMult))
                                         : std::max(1, static_cast<int>(partner_.attack * sw.dmgMult));
                    e.hp -= dmg;
                    e.flashTimer = 0.14f;
                    e.alerted = true;
                    e.suspicion = 1.f;
                    if (sw.effect == SwordEffect::Fire) { e.burnTimer = 3.5f; e.burnTick = 0.45f; }
                    else if (sw.effect == SwordEffect::Frost) { e.chillTimer = 3.6f; }
                    else if (sw.effect == SwordEffect::Shadow) { partner_.hp = std::min(partner_.maxHp, partner_.hp + (back ? 10 : 6)); }
                    audio_.play(back ? Sfx::Backstab : Sfx::Hit, 62.f);
                    addFloat(back ? "P2 EXECUTED!" : std::to_string(dmg), e.pos + sf::Vector2f{0.f, -22.f},
                             sw.arcColor, back ? 16 : 14);
                    if (e.hp <= 0) { onEnemyKilled(e); it = enemies_.erase(it); continue; }
                    break;
                }
                ++it;
            }
            if (!hit) audio_.play(Sfx::Swing, 38.f, 1.3f);
        }
        if ((act & (1u << 3)) && partner_.bombCooldown <= 0.f && partner_.bombs > 0 && !partner_.carryingBody) {
            partner_.bombs -= 1;
            partner_.bombCooldown = 0.55f;
            bombs_.push_back({partner_.pos + partner_.aimDir * 12.f, partner_.aimDir * 240.f, 1.65f, 1.65f, 0.36f});
            audio_.play(Sfx::BombThrow, 55.f);
        }
        if ((act & (1u << 4)) && partner_.dashCooldown <= 0.f) {
            partner_.dashCooldown = partner_.dashMaxCooldown;
            dungeon_.moveAndCollide(partner_.pos, partner_.halfSize, (length(mv) > 0.1f ? mv : partner_.aimDir) * 52.f);
            audio_.play(Sfx::Dash, 45.f);
        }
        if ((act & (1u << 6)) && partner_.potions > 0 && partner_.hp < partner_.maxHp) {
            partner_.potions -= 1;
            partner_.hp = std::min(partner_.maxHp, partner_.hp + std::max(30, partner_.maxHp / 2));
            audio_.play(Sfx::Potion, 56.f);
        }
        if ((act & (1u << 5)) && partnerInteractCd_ <= 0.f) {
            partnerInteractCd_ = 0.38f;
            // 1) Turn OFF active Alarm Switch
            for (auto& al : dungeon_.alarms) {
                if (al.active && distSq(partner_.pos, al.pos) < 58.f * 58.f) {
                    al.active = false;
                    hauntAlert_ = 0;
                    audio_.play(Sfx::AlarmOff, 72.f);
                    addFloat("P2 ALARM OFF!", al.pos + sf::Vector2f{0.f, -24.f}, {118, 255, 224}, 15);
                    return;
                }
            }
            // 2) Drop / Stash carried dead body (Closet +15G or Shadow +10G)
            if (partner_.carryingBody) {
                for (auto& cl : dungeon_.closets) {
                    if (distSq(partner_.pos, cl.pos) < 60.f * 60.f) {
                        cl.storedBodies += 1;
                        partner_.carryingBody = false;
                        player_.bodiesHidden += 1;
                        partner_.gold += 15;
                        audio_.play(Sfx::BodyHide, 64.f);
                        addFloat("P2 STASHED +15G", cl.pos + sf::Vector2f{0.f, -24.f}, {118, 255, 198}, 14);
                        return;
                    }
                }
                const bool inShadow = (partner_.lightExposure < 0.36f);
                dungeon_.corpses.push_back({partner_.carriedKind, partner_.pos, rng_.rangeFloat(-20.f, 20.f),
                                            partner_.carriedFacingLeft, inShadow, false, 0.f});
                partner_.carryingBody = false;
                if (inShadow) {
                    player_.bodiesHidden += 1;
                    partner_.gold += 10;
                    audio_.play(Sfx::BodyHide, 56.f);
                    addFloat("P2 HID BODY +10G", partner_.pos + sf::Vector2f{0.f, -22.f}, {118, 246, 198}, 13);
                } else {
                    audio_.play(Sfx::Crate, 40.f, 0.85f);
                }
                return;
            }
            // 3) Pick up dead body!
            for (auto it = dungeon_.corpses.begin(); it != dungeon_.corpses.end(); ++it) {
                if (!it->hidden && distSq(partner_.pos, it->pos) < 52.f * 52.f) {
                    partner_.carryingBody = true;
                    partner_.carriedKind = it->kind;
                    partner_.carriedFacingLeft = it->facingLeft;
                    dungeon_.corpses.erase(it);
                    audio_.play(Sfx::BodyHide, 44.f, 1.25f);
                    addFloat("P2 CARRYING BODY", partner_.pos + sf::Vector2f{0.f, -24.f}, {255, 224, 148}, 13);
                    return;
                }
            }
            // 4) Open Chest
            for (auto& ch : dungeon_.chests) {
                if (!ch.opened && distSq(partner_.pos, ch.pos) < 52.f * 52.f) {
                    ch.opened = true;
                    audio_.play(Sfx::Chest, 62.f);
                    if (ch.hasKey) { player_.hasKey = true; dungeon_.unlockStairs(); }
                    return;
                }
            }
            // 5) Take Elemental/Magic Sword pedestal, Lore Note, or Healing Shrine for Partner!
            for (auto& swp : dungeon_.swordPickups) {
                if (!swp.collected && distSq(partner_.pos, swp.pos) < 62.f * 62.f) {
                    swp.collected = true;
                    const auto sid = static_cast<std::size_t>(std::clamp<int>(swp.swordId, 1, 4));
                    const auto sw = getSwords()[sid];
                    partner_.swordUnlocked[sid] = true;
                    partner_.currentSword = static_cast<int>(sid);
                    audio_.play(Sfx::Shrine, 70.f, 1.15f);
                    addFloat("P2 FOUND " + sw.name + "!", swp.pos + sf::Vector2f{0.f, -28.f}, sw.arcColor, 15);
                    return;
                }
            }
            for (auto& ln : dungeon_.loreNotes) {
            if (!ln.read && distSq(player_.pos, ln.pos) < 52.f * 52.f) {
                ln.read = true;
                player_.gold += 25;
                player_.xp += 15;
                audio_.play(Sfx::Key, 58.f, 1.35f);
                spawnBurst(ln.pos, {255, 224, 148}, 16, 110.f, true);
                addFloat(Dungeon::loreChapterTitle(ln.chapter), ln.pos + sf::Vector2f{0.f, -34.f}, {255, 224, 112}, 14);
                addFloat(Dungeon::loreChapterText(ln.chapter), ln.pos + sf::Vector2f{0.f, -18.f}, {238, 228, 206}, 12);
                reconnectToast_ = std::string(Dungeon::loreChapterTitle(ln.chapter)) + " — " + Dungeon::loreChapterText(ln.chapter);
                reconnectToastTimer_ = 4.6f;
                return;
            }
        }

        for (auto& sh : dungeon_.shrines) {
                if (!sh.used && distSq(partner_.pos, sh.pos) < 66.f * 66.f) {
                    sh.used = true;
                    const int heal = std::max(35, partner_.maxHp / 2);
                    partner_.hp = std::min(partner_.maxHp, partner_.hp + heal);
                    audio_.play(Sfx::Shrine, 72.f);
                    shockwaves_.push_back({sh.pos, 4.f, 72.f, 0.36f, 0.36f, {92, 248, 196}});
                    spawnBurst(sh.pos, {126, 255, 214}, 20, 130.f, true);
                    addFloat("P2 +" + std::to_string(heal) + " HP", sh.pos + sf::Vector2f{0.f, -26.f}, {126, 255, 214}, 15);
                    return;
                }
            }
        }
    }

    NetSnapshot buildSnapshot() {
        NetSnapshot s;
        s.runId = runId_;
        s.seq = ++txSnapSeq_;
        s.seed = net_.floorSeed;
        s.floorNum = floor_;
        s.hauntAlert = hauntAlert_;
        s.stairsOpen = dungeon_.stairsUnlocked ? 1 : 0;
        s.gameMode = static_cast<std::uint8_t>(
            ((mode_ == GameMode::GameOver) ? 1u : 0u) |
            (lobbyStarted_ ? 2u : 0u));
        s.activeMask = computeActiveMask();
        s.readyMask = readyMask_;

        auto packP = [](const Player& p) {
            NetPlayerState np;
            np.x = p.pos.x; np.y = p.pos.y; np.aimX = p.aimDir.x; np.aimY = p.aimDir.y;
            np.hp = p.hp; np.maxHp = p.maxHp;
            np.gold = p.gold; np.kills = p.kills;
            np.xp = p.xp; np.xpNext = p.xpNext;
            np.ammo = static_cast<std::uint8_t>(std::clamp(p.ammo, 0, 255));
            np.reserveAmmo = static_cast<std::uint8_t>(std::clamp(p.reserveAmmo, 0, 255));
            np.gun = static_cast<std::uint8_t>(p.currentGun);
            np.bombs = static_cast<std::uint8_t>(p.bombs);
            np.potions = static_cast<std::uint8_t>(p.potions);
            np.level = static_cast<std::uint8_t>(p.level);
            np.flags = static_cast<std::uint8_t>(
                (p.sneaking ? 1 : 0) | (p.carryingBody ? 2 : 0) | (p.hasKey ? 4 : 0) |
                (p.muzzleFlash > 0.1f ? 8 : 0) | (p.attackTimer > 0.f ? 16 : 0) |
                (p.facingLeft ? 32 : 0) | (p.reloadTimer > 0.f ? 64 : 0) | (p.downed ? 128 : 0));
            np.unlockedMask = static_cast<std::uint8_t>(
                (p.gunUnlocked[0] ? 1u : 0u) | (p.gunUnlocked[1] ? 2u : 0u) |
                (p.gunUnlocked[2] ? 4u : 0u) | (p.gunUnlocked[3] ? 8u : 0u));
            np.carriedKind = static_cast<std::uint8_t>(p.carriedKind);
            np.currentSword = static_cast<std::uint8_t>(std::clamp(p.currentSword, 0, 4));
            np.swordMask = static_cast<std::uint8_t>(
                (p.swordUnlocked[0] ? 1u : 0u) | (p.swordUnlocked[1] ? 2u : 0u) |
                (p.swordUnlocked[2] ? 4u : 0u) | (p.swordUnlocked[3] ? 8u : 0u) |
                (p.swordUnlocked[4] ? 16u : 0u));
            return np;
        };
        s.players[0] = packP(player_);
        for (int i = 1; i <= MAX_REMOTE_PLAYERS; ++i) {
            if ((s.activeMask & (1u << i)) != 0u) {
                s.players[static_cast<std::size_t>(i)] = packP(remoteAt(i));
            }
        }
        for (const auto& t : dungeon_.torches) s.torchLit.push_back(t.lit ? 1 : 0);
        for (const auto& a : dungeon_.alarms) s.alarmOn.push_back(a.active ? 1 : 0);
        for (const auto& c : dungeon_.crates) s.crateBroken.push_back(c.broken ? 1 : 0);
        for (const auto& c : dungeon_.chests) s.chestOpen.push_back(c.opened ? 1 : 0);
        for (const auto& sh : dungeon_.shrines) s.shrineUsed.push_back(sh.used ? 1 : 0);
        // Send full minimap bitset every 4th snapshot (~5 Hz) or immediately after reconnect/restart!
        if (forceFullSync_ || (s.seq % 6u) == 0u) {
            s.exploredBits = dungeon_.exportExploredBits();
            forceFullSync_ = false;
        }
        s.sfxEvents = audio_.drainNetEvents();
        for (const auto& ep : enemies_) {
            NetEnemyState ne;
            ne.kind = static_cast<std::uint8_t>(ep->kind);
            ne.x = ep->pos.x; ne.y = ep->pos.y; ne.facingAngle = ep->facingAngle;
            ne.hp = ep->hp; ne.maxHp = ep->maxHp; ne.suspicion = ep->suspicion;
            ne.flags = static_cast<std::uint8_t>(
                (ep->alerted ? 1 : 0) | (ep->enraged ? 2 : 0) | (ep->runningToAlarm ? 4 : 0) |
                (ep->facingLeft ? 8 : 0) | (ep->investigating ? 16 : 0));
            s.enemies.push_back(ne);
        }
        for (const auto& co : dungeon_.corpses) {
            NetCorpseState nc;
            nc.kind = static_cast<std::uint8_t>(co.kind);
            nc.x = co.pos.x; nc.y = co.pos.y;
            nc.flags = static_cast<std::uint8_t>((co.hidden ? 1 : 0) | (co.discovered ? 2 : 0) | (co.facingLeft ? 4 : 0));
            s.corpses.push_back(nc);
        }
        for (const auto& pr : projectiles_) {
            s.projs.push_back({pr.pos.x, pr.pos.y, pr.vel.x, pr.vel.y,
                               pr.color.r, pr.color.g, pr.color.b, pr.radius, pr.fromPlayer ? std::uint8_t{1} : std::uint8_t{0}, pr.arrowClass});
        }
        for (const auto& bm : bombs_) {
            s.bombs.push_back({bm.pos.x, bm.pos.y, bm.fuse});
        }
        for (const auto& pk : pickups_) {
            s.pickups.push_back({static_cast<std::uint8_t>(pk.kind), pk.pos.x, pk.pos.y});
        }
        return s;
    }

    void updateClientNet(float dt) {
        Player& partner_ = localOp();
        net_.tickTimers(dt);
        const std::uint32_t nowMs = static_cast<std::uint32_t>(pingClock_.getElapsedTime().asMilliseconds());
        pingTimer_ += dt;
        if (pingTimer_ >= 0.5f && net_.peerConnected) {
            pingTimer_ = 0.f;
            net_.sendPing(nowMs);
        }

        // Instant local input gathering + CLIENT-SIDE PREDICTION for zero-lag phone movement!
        sf::Vector2f mv{0.f, 0.f};
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) mv.y -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) mv.y += 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) mv.x -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) mv.x += 1.f;
        mv += touch_.moveVector();
        const sf::Vector2f mvNorm = normalize(mv);

        const bool sneakNow = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C) ||
                              sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                              touch_.isSneaking();
        if (mode_ == GameMode::Playing && !hostLeftGame_) {
            partner_.sneaking = sneakNow;
            float spd = sneakNow ? partner_.moveSpeed * 0.56f : partner_.moveSpeed;
            if (partner_.carryingBody) spd *= 0.72f;
            if (net_.timeSincePeerPkt < PEER_TIMEOUT_SEC) {
                dungeon_.moveAndCollide(partner_.pos, partner_.halfSize, mvNorm * spd * dt);
                dungeon_.updateExplored(partner_.pos, 6);
            }

            if (TouchControls::enabled() && touch_.hasAim()) {
                partner_.aimDir = touch_.aimVector();
            } else if (TouchControls::enabled() && length(mvNorm) > 0.15f) {
                partner_.aimDir = mvNorm;
            } else {
                const sf::Vector2i mpx = sf::Mouse::getPosition(window_);
                const sf::Vector2f mw = window_.mapPixelToCoords(mpx, worldView_);
                const sf::Vector2f d = mw - partner_.pos;
                if (length(d) > 8.f) partner_.aimDir = normalize(d);
            }
            partner_.facingLeft = partner_.aimDir.x < -0.1f;
        }

        // Handle Client-side UI buttons (SHOP & SWAP GUN) immediately so APK buttons always respond!
        if (mode_ == GameMode::Playing && pendingTouch_.shop) {
            pendingTouch_.shop = false;
            mode_ = GameMode::Shop;
            audio_.play(Sfx::Swap, 46.f, 1.f, false);
        }
        if (mode_ == GameMode::Playing && pendingTouch_.swapGun) {
            pendingTouch_.swapGun = false;
            cycleGun();
        }

        // Play INSTANT local visual & audio feedback on Client for PUBG-style responsiveness!
        if (mode_ == GameMode::Playing) {
            if (pendingTouch_.knife) {
                const auto swi = static_cast<std::size_t>(std::clamp(partner_.currentSword, 0, 4));
                const SwordDef sw = getSwords()[swi];
                partner_.holdingSword = true;
                partner_.comboStep = (partner_.comboStep + 1) % 2;
                const float ang = std::atan2(partner_.aimDir.y, partner_.aimDir.x);
                slashes_.push_back({partner_.pos, ang, 1.48f, (partner_.knifeReach + sw.reachBonus) * 0.92f,
                                    0.15f, 0.15f, sw.arcColor, sw.effect != SwordEffect::None});
                partner_.attackTimer = 0.18f;
                audio_.play(Sfx::Swing, 58.f, 1.25f, false);
            }
            if (pendingTouch_.reload && !partner_.carryingBody) {
                pendingTouch_.reload = false;
                cycleSword();
            }
            if (pendingTouch_.fire) {
                if ((partner_.ammo + partner_.reserveAmmo) > 0) {
                    partner_.holdingSword = false;
                    partner_.muzzleFlash = 1.f;
                    audio_.play(Sfx::SilentShot, 60.f, 1.05f, false);
                }
            }
        }

        const bool hasUrgentAction = pendingTouch_.fire || pendingTouch_.knife || pendingTouch_.bomb ||
                                     pendingTouch_.dash || pendingTouch_.interact || pendingTouch_.potion ||
                                     pendingTouch_.reload;
        netSendTimer_ += dt;
        // Send IMMEDIATELY on any button tap (0ms wait!), otherwise 30 Hz stream!
        if (mode_ == GameMode::Playing && !partner_.downed && (hasUrgentAction || netSendTimer_ >= 0.033f)) {
            netSendTimer_ = 0.f;
            RemoteInput in;
            in.moveX = mvNorm.x; in.moveY = mvNorm.y;
            in.aimX = partner_.aimDir.x; in.aimY = partner_.aimDir.y;

            std::uint16_t mask = 0;
            if (sneakNow) mask |= 1u;
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) || touch_.wantsFire() || pendingTouch_.fire) mask |= (1u << 1);
            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::K) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X) || pendingTouch_.knife) mask |= (1u << 2);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::G) || pendingTouch_.bomb) mask |= (1u << 3);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) || pendingTouch_.dash) mask |= (1u << 4);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E) || pendingTouch_.interact) mask |= (1u << 5);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q) || pendingTouch_.potion) mask |= (1u << 6);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R) || pendingTouch_.reload) mask |= (1u << 8);
            in.mask = mask;
            pendingTouch_ = InputState{};
            net_.sendInput(in);
        }

        // Auto-reconnect mid-game if Host stopped answering (handles Wi-Fi drops, NAT changes & Host restart!)
        if (!hostLeftGame_ && net_.timeSincePeerPkt >= PEER_STALE_SEC) {
            if (net_.timeSincePeerPkt >= PEER_TIMEOUT_SEC && net_.peerConnected) {
                net_.markPeerTimedOut();
            }
            joinRetryTimer_ += dt;
            if (joinRetryTimer_ >= RECONNECT_RETRY_SEC) {
                joinRetryTimer_ = 0.f;
                net_.sendJoin();
            }
        } else {
            joinRetryTimer_ = 0.f;
        }

        const auto res = net_.poll(nowMs);
        if (res.gotLeave) {
            hostLeftGame_ = true;
            reconnectToast_ = "HOST CLOSED SESSION";
            reconnectToastTimer_ = 4.0f;
        }
        if (res.gotWelcome) {
            applyWelcome(res);
            audio_.play(Sfx::Buy, 60.f, 1.15f, false);
        }
        if (res.gotLevelUpOffer) {
            const auto pool = upgradePool();
            currentUpgrades_.clear();
            for (int i = 0; i < 3; ++i) {
                const auto idx = static_cast<std::size_t>(res.offerIds[i] % pool.size());
                currentUpgrades_.push_back(pool[idx]);
            }
            audio_.play(Sfx::LevelUp, 72.f, 1.f, false);
            mode_ = GameMode::LevelUp;
        }
        if (res.gotSnapshot) applySnapshot(res.snapshot);
    }

    void applySnapshot(const NetSnapshot& s) {
        // Strict runId + seq ordering: stale packets from an old dead run can NEVER revert the map!
        if (s.runId < lastRxRunId_) return;
        bool snappedRespawn = false;
        if (s.runId > lastRxRunId_) {
            lastRxRunId_ = s.runId;
            runId_ = s.runId;
            lastRxSnapSeq_ = 0;
            runTimer_ = 0.f;
            snapNextPlayerPos_ = true;
            snapNextPartnerPos_ = true;
            pendingTouch_ = InputState{};
            snappedRespawn = true;
            loadFloor(s.floorNum, false, s.seed);
        } else if (s.seq != 0 && s.seq < lastRxSnapSeq_) {
            return;
        }
        lastRxSnapSeq_ = s.seq;

        if (s.floorNum != floor_ || s.seed != net_.floorSeed) {
            snapNextPlayerPos_ = true;
            snapNextPartnerPos_ = true;
            pendingTouch_ = InputState{};
            snappedRespawn = true;
            loadFloor(s.floorNum, true, s.seed);
        }
        const bool isGameOver = (s.gameMode & 1u) != 0u;
        lobbyStarted_ = (s.gameMode & 2u) != 0u;
        activeMask_ = s.activeMask;
        readyMask_ = s.readyMask;
        if (isGameOver) {
            mode_ = GameMode::GameOver;
        } else if (mode_ == GameMode::GameOver) {
            mode_ = GameMode::Playing;
            readyMask_ = 0;
            snapNextPlayerPos_ = true;
            snapNextPartnerPos_ = true;
            pendingTouch_ = InputState{};
            snappedRespawn = true;
        }
        hauntAlert_ = s.hauntAlert;
        if (s.stairsOpen && !dungeon_.stairsUnlocked) dungeon_.unlockStairs();

        // Play ALL Host-triggered SFX events loudly on Client speakers (no duplicates for local knife/shot)!
        for (std::uint8_t ev : s.sfxEvents) {
            if (ev < static_cast<std::uint8_t>(Sfx::Count)) {
                const Sfx sfx = static_cast<Sfx>(ev);
                if (sfx != Sfx::Swing && sfx != Sfx::SilentShot) {
                    audio_.play(sfx, 68.f, 1.f, false);
                }
            }
        }

        auto unpackP = [this](Player& p, const NetPlayerState& np, bool isLocalPredicted) {
            const sf::Vector2f target{np.x, np.y};
            const float d2 = distSq(p.pos, target);
            if (isLocalPredicted) {
                // Snap cleanly right after respawn/reconnect; otherwise keep predicted movement silky-smooth!
                if (snapNextPartnerPos_ || d2 > 96.f * 96.f) {
                    p.pos = target;
                    p.vel = {0.f, 0.f};
                    snapNextPartnerPos_ = false;
                } else if (d2 > 18.f * 18.f) {
                    p.pos += (target - p.pos) * 0.16f;
                }
            } else {
                // Remote player interpolation (snap on respawn/floor change!)
                if (snapNextPlayerPos_ || d2 > 96.f * 96.f) {
                    p.pos = target;
                    p.vel = {0.f, 0.f};
                    snapNextPlayerPos_ = false;
                } else {
                    p.pos += (target - p.pos) * 0.45f;
                }
                p.aimDir = {np.aimX, np.aimY};
                p.sneaking = (np.flags & 1) != 0;
                p.facingLeft = (np.flags & 32) != 0;
            }
            p.hp = np.hp; p.maxHp = std::max(1, np.maxHp);
            p.displayHp += (static_cast<float>(p.hp) - p.displayHp) * 0.35f;
            p.gold = np.gold; p.kills = np.kills; p.level = np.level;
            p.xp = np.xp; p.xpNext = std::max(1, np.xpNext);
            p.ammo = np.ammo; p.reserveAmmo = np.reserveAmmo;
            p.currentGun = np.gun; p.bombs = np.bombs; p.potions = np.potions;
            p.carryingBody = (np.flags & 2) != 0;
            p.hasKey = (np.flags & 4) != 0; p.muzzleFlash = (np.flags & 8) ? 1.f : 0.f;
            p.attackTimer = (np.flags & 16) ? 0.12f : 0.f;
            const bool remoteReloading = (np.flags & 64) != 0;
            if (remoteReloading) {
                if (p.reloadTimer <= 0.f) {
                    const auto rgi = static_cast<std::size_t>(std::clamp(static_cast<int>(np.gun), 0, 3));
                    const float rd = getGuns()[rgi].reloadTime;
                    p.reloadTimer = rd;
                    p.reloadDuration = rd;
                    spawnEmptyMagDrop(p.pos, p.aimDir, p.facingLeft);
                }
            } else {
                p.reloadTimer = 0.f;
            }
            p.downed = (np.flags & 128) != 0;
            for (std::size_t gi = 0; gi < 4; ++gi) {
                p.gunUnlocked[gi] = ((np.unlockedMask & (1u << gi)) != 0u);
            }
            p.carriedKind = static_cast<EnemyKind>(np.carriedKind);
            p.currentSword = std::clamp<int>(np.currentSword, 0, 4);
            for (std::size_t si = 0; si < 5; ++si) {
                p.swordUnlocked[si] = ((np.swordMask & (1u << si)) != 0u) || (si == 0);
            }
        };
        unpackP(player_, s.players[0], false);
        for (int i = 1; i <= MAX_REMOTE_PLAYERS; ++i) {
            if ((s.activeMask & (1u << i)) != 0u) {
                unpackP(remoteAt(i), s.players[static_cast<std::size_t>(i)], i == mySlot());
                dungeon_.updateExplored(remoteAt(i).pos, 6);
            }
        }
        if (snappedRespawn) {
            camPos_ = localOp().pos;
        }
        dungeon_.updateExplored(player_.pos, 6);
        if (!s.exploredBits.empty()) dungeon_.mergeExploredBits(s.exploredBits);

        for (std::size_t i = 0; i < s.torchLit.size() && i < dungeon_.torches.size(); ++i) dungeon_.torches[i].lit = s.torchLit[i] != 0;
        for (std::size_t i = 0; i < s.alarmOn.size() && i < dungeon_.alarms.size(); ++i) dungeon_.alarms[i].active = s.alarmOn[i] != 0;
        for (std::size_t i = 0; i < s.crateBroken.size() && i < dungeon_.crates.size(); ++i) dungeon_.crates[i].broken = s.crateBroken[i] != 0;
        for (std::size_t i = 0; i < s.chestOpen.size() && i < dungeon_.chests.size(); ++i) dungeon_.chests[i].opened = s.chestOpen[i] != 0;
        for (std::size_t i = 0; i < s.shrineUsed.size() && i < dungeon_.shrines.size(); ++i) dungeon_.shrines[i].used = s.shrineUsed[i] != 0;

        enemies_.clear();
        enemies_.reserve(s.enemies.size());
        for (const auto& ne : s.enemies) {
            auto e = std::make_unique<Enemy>();
            e->kind = static_cast<EnemyKind>(ne.kind);
            e->pos = {ne.x, ne.y};
            e->facingAngle = ne.facingAngle;
            e->hp = ne.hp;
            e->maxHp = std::max(1, ne.maxHp);
            e->suspicion = ne.suspicion;
            e->halfSize = (e->kind == EnemyKind::Warden) ? sf::Vector2f{18.f, 18.f}
                        : (e->kind == EnemyKind::Brute) ? sf::Vector2f{13.f, 13.f}
                                                        : sf::Vector2f{9.f, 9.f};
            e->visionRange = (e->kind == EnemyKind::Imp) ? 230.f : (e->kind == EnemyKind::Skeleton ? 205.f : 165.f);
            e->alerted = (ne.flags & 1) != 0; e->enraged = (ne.flags & 2) != 0;
            e->runningToAlarm = (ne.flags & 4) != 0; e->facingLeft = (ne.flags & 8) != 0;
            e->investigating = (ne.flags & 16) != 0;
            enemies_.push_back(std::move(e));
        }
        dungeon_.corpses.clear();
        for (const auto& nc : s.corpses) {
            dungeon_.corpses.push_back({static_cast<EnemyKind>(nc.kind), {nc.x, nc.y}, 0.f,
                                        (nc.flags & 4) != 0, (nc.flags & 1) != 0, (nc.flags & 2) != 0, 0.f});
        }
        projectiles_.clear();
        for (const auto& pr : s.projs) {
            projectiles_.push_back({{pr.x, pr.y}, {pr.vx, pr.vy}, pr.radius, 0, 1.f,
                                    {pr.colorR, pr.colorG, pr.colorB}, pr.fromPlayer != 0,
                                    {pr.x, pr.y}, 180.f, 320.f, pr.arrowClass});
        }
        bombs_.clear();
        for (const auto& bm : s.bombs) {
            bombs_.push_back({{bm.x, bm.y}, {0.f, 0.f}, bm.fuse, 1.65f, 0.2f});
        }
        pickups_.clear();
        for (const auto& pk : s.pickups) {
            pickups_.push_back({static_cast<PickupKind>(pk.kind), {pk.x, pk.y}, {0.f, 0.f}, 1, 0.2f});
        }
    }

    void drawPartners() {
        for (int s = 1; s <= MAX_REMOTE_PLAYERS; ++s) {
            const auto idx = static_cast<std::size_t>(s - 1);
            const bool isConnected = (net_.role == NetRole::Host)
                ? net_.isSlotConnected(s)
                : ((activeMask_ & (1u << s)) != 0u);
            const bool isOfflineGhost = (net_.role == NetRole::Host && !isConnected && hasSavedRemote_[idx]);
            if (!isConnected && !isOfflineGhost) continue;

            const Player& rp = remoteAt(s);
            const sf::Color sc = slotColor(s);
            sf::CircleShape sh(14.f);
            sh.setScale({1.15f, 0.44f});
            sh.setOrigin({14.f, 14.f});
            sh.setPosition(rp.pos + sf::Vector2f{0.f, 15.f});
            sh.setFillColor({0, 0, 0, isOfflineGhost ? std::uint8_t{56} : std::uint8_t{120}});
            window_.draw(sh);

            sf::Sprite sp(assets_.playerTex);
            const auto psz = assets_.playerTex.getSize();
            sp.setOrigin({psz.x * 0.5f, psz.y * 0.59f});
            sp.setPosition(rp.pos + sf::Vector2f{0.f, rp.sneaking ? 3.0f : 0.f});
            sp.setScale({rp.facingLeft ? -0.54f : 0.54f, rp.sneaking ? 0.47f : 0.54f});
            sp.setColor(isOfflineGhost ? sf::Color{sc.r, sc.g, sc.b, 115} : sc);
            window_.draw(sp);

            if (rp.carryingBody) {
                const sf::Texture& ctex = (rp.carriedKind == EnemyKind::Slime) ? assets_.slimeTex
                                        : (rp.carriedKind == EnemyKind::Skeleton) ? assets_.skeletonTex
                                        : (rp.carriedKind == EnemyKind::Imp) ? assets_.impTex
                                                                              : assets_.bruteTex;
                sf::Sprite csp(ctex);
                const auto sz = ctex.getSize();
                csp.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
                csp.setPosition(rp.pos + sf::Vector2f{rp.facingLeft ? 7.f : -7.f, -5.f});
                csp.setRotation(sf::degrees(rp.facingLeft ? 76.f : -76.f));
                csp.setScale({0.42f, 0.38f});
                csp.setColor({156, 148, 158, isOfflineGhost ? std::uint8_t{110} : std::uint8_t{235}});
                window_.draw(csp);
            } else {
                drawWeaponAndReloadAnim(rp, isOfflineGhost);
            }
            const std::string lbl = "P" + std::to_string(s + 1) +
                (isOfflineGhost ? " OFFLINE" : (rp.downed ? " DOWN" : (rp.reloadTimer > 0.f ? " RLD" : "")));
            drawWorldText(lbl, rp.pos + sf::Vector2f{0.f, -24.f},
                          isOfflineGhost ? sf::Color{255, 196, 86} : (rp.downed ? sf::Color{255, 96, 92} : sc), 12);
        }
    }

    void activateMenuItem(int idx) {
        if (idx == 0) {
            net_.close();
            mode_ = GameMode::Playing;
            audio_.play(Sfx::Stairs, 60.f, 1.15f);
        } else if (idx == 1) {
            net_.startHost();
            net_.queryStun(); // Auto-discover public IP:port via free Google STUN!
            menuSubPage_ = 3;
            audio_.play(Sfx::Swap, 48.f);
        } else if (idx == 2) {
            menuSubPage_ = 4;
            audio_.play(Sfx::Swap, 48.f);
        } else if (idx == 3) {
            menuSubPage_ = 1;
            audio_.play(Sfx::Swap, 48.f);
        } else if (idx == 4) {
            menuSubPage_ = 2;
            audio_.play(Sfx::Swap, 48.f);
        } else if (idx == 5) {
            window_.close();
        }
    }

    void drawTitleOverlay() {
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({8, 8, 16, 152});
        window_.draw(dim);

        if (menuSubPage_ == 1) {
            sf::RectangleShape panel({760.f, 440.f});
            panel.setPosition({(WIN_W - 760.f) * 0.5f, 140.f});
            panel.setFillColor({16, 16, 26, 240});
            panel.setOutlineThickness(3.f);
            panel.setOutlineColor({118, 242, 255});
            window_.draw(panel);

            drawUiText("HOW TO PLAY", {WIN_W * 0.5f, 184.f}, {255, 224, 112}, 30, true);
            const char* lines[] = {
                "WASD / Arrows  —  Move    |    C / Ctrl  —  Silent Sneak",
                "Mouse Aim      —  Color-coded Aim Line (Opt / Falloff Range)",
                "LMB / Space    —  Fire Gun (Shoot Lamps & Detonate Bombs!)",
                "RMB / K        —  Knife (1x Front Slash  |  4.5x BACKSTAB!)",
                "G              —  Throw Frag Bomb (1.65s fuse, loud blast)",
                "E              —  Carry/Hide Body · Alarm OFF · Chest · Shrine",
                "B              —  Gun Armory Shop (Spend Gold)  |  1-4/Tab Swap",
                "Shift: Dash    ·    Q: Tonic    ·    F: Soul Nova    ·    M: Mute"
            };
            for (int i = 0; i < 8; ++i) {
                drawUiText(lines[i], {WIN_W * 0.5f, 242.f + i * 34.f},
                           (i == 3) ? sf::Color{92, 255, 224} : sf::Color{224, 228, 240}, 16, true);
            }
            drawUiText("CLICK / ENTER / ESC TO RETURN", {WIN_W * 0.5f, 540.f}, {255, 214, 96}, 16, true);
            return;
        }

        if (menuSubPage_ == 2) {
            sf::RectangleShape panel({760.f, 420.f});
            panel.setPosition({(WIN_W - 760.f) * 0.5f, 150.f});
            panel.setFillColor({16, 16, 26, 240});
            panel.setOutlineThickness(3.f);
            panel.setOutlineColor({255, 214, 72});
            window_.draw(panel);

            drawUiText("MANOR ARMORY GUIDE", {WIN_W * 0.5f, 194.f}, {255, 224, 112}, 30, true);
            const auto guns = getGuns();
            for (std::size_t i = 0; i < guns.size(); ++i) {
                const float y = 258.f + static_cast<float>(i) * 58.f;
                drawUiText("[" + std::to_string(i + 1) + "] " + guns[i].name +
                           "   (" + (guns[i].price == 0 ? "FREE" : (std::to_string(guns[i].price) + "G")) + ")",
                           {320.f, y}, guns[i].tracerColor, 18);
                drawUiText("Mag " + std::to_string(guns[i].maxMag) +
                           "  ·  Opt " + std::to_string(static_cast<int>(guns[i].optRange)) +
                           " / Max " + std::to_string(static_cast<int>(guns[i].maxRange)) +
                           "  ·  Noise " + std::to_string(static_cast<int>(guns[i].noiseRadius)),
                           {320.f, y + 24.f}, {204, 212, 232}, 14);
            }
            drawUiText("PRESS [B] IN-GAME TO BUY BOWS, SWORDS, ARROWS & BOMBS",
                       {WIN_W * 0.5f, 496.f}, {118, 248, 224}, 15, true);
            drawUiText("CLICK / ENTER / ESC TO RETURN", {WIN_W * 0.5f, 534.f}, {255, 214, 96}, 16, true);
            return;
        }

        if (menuSubPage_ == 3 || menuSubPage_ == 5) {
            // 4-Player Pre-Match Ready-Up Lobby (Host = page 3, Joined Client = page 5)
            const bool isHost = (menuSubPage_ == 3);
            sf::RectangleShape panel({780.f, 470.f});
            panel.setPosition({(WIN_W - 780.f) * 0.5f, 126.f});
            panel.setFillColor({16, 16, 26, 244});
            panel.setOutlineThickness(3.f);
            panel.setOutlineColor({118, 248, 224});
            window_.draw(panel);

            drawUiText(isHost ? "CO-OP SQUAD LOBBY (UP TO 4 PLAYERS)" : ("SQUAD LOBBY — YOU ARE P" + std::to_string(mySlot() + 1)),
                       {WIN_W * 0.5f, 168.f}, {255, 224, 112}, 26, true);
            drawUiText(net_.statusMsg, {WIN_W * 0.5f, 204.f}, {118, 248, 224}, 17, true);
            if (!net_.roomCode.empty()) {
                drawUiText("ROOM CODE: " + net_.roomCode + "   ·   Relay: " + net_.relayHost,
                           {WIN_W * 0.5f, 232.f}, {96, 255, 196}, 18, true);
            } else if (!net_.stunPublicEndpoint.empty()) {
                drawUiText("STUN PUBLIC: " + net_.stunPublicEndpoint,
                           {WIN_W * 0.5f, 232.f}, {255, 214, 96}, 14, true);
            } else {
                drawUiText("Share LAN IP (Wi-Fi) or tap CREATE ROOM CODE (Internet)",
                           {WIN_W * 0.5f, 232.f}, {184, 196, 218}, 14, true);
            }

            // 4 Squad Slots: P1..P4 showing READY / NOT READY / OPEN
            const std::uint8_t actMask = computeActiveMask();
            const float cw = 166.f, ch = 128.f, cg = 16.f;
            const float sx = (WIN_W - (cw * 4.f + cg * 3.f)) * 0.5f;
            for (int s = 0; s < MAX_PLAYERS; ++s) {
                const bool active = (actMask & (1u << s)) != 0u;
                const bool ready = active && ((readyMask_ & (1u << s)) != 0u);
                const float x = sx + static_cast<float>(s) * (cw + cg);
                sf::RectangleShape card({cw, ch});
                card.setPosition({x, 268.f});
                card.setFillColor(ready ? sf::Color{22, 68, 58, 240} : (active ? sf::Color{36, 32, 48, 240} : sf::Color{18, 18, 26, 180}));
                card.setOutlineThickness(2.5f);
                card.setOutlineColor(ready ? sf::Color{96, 255, 196} : (active ? slotColor(s) : sf::Color{68, 72, 92}));
                window_.draw(card);

                drawUiText("P" + std::to_string(s + 1) + (s == 0 ? " (HOST)" : ""),
                           {x + cw * 0.5f, 298.f}, active ? slotColor(s) : sf::Color{110, 114, 132}, 16, true);
                drawUiText(!active ? "OPEN SLOT" : (ready ? "READY!" : "NOT READY"),
                           {x + cw * 0.5f, 344.f},
                           !active ? sf::Color{110, 114, 132} : (ready ? sf::Color{96, 255, 196} : sf::Color{255, 196, 86}), 16, true);
                if (s == mySlot()) {
                    drawUiText("YOU", {x + cw * 0.5f, 374.f}, {255, 250, 224}, 12, true);
                }
            }

            const bool myReady = ((readyMask_ & (1u << mySlot())) != 0u);
            const bool canStart = (net_.connectedClientCount() == 0 || allConnectedPlayersReady());
            drawUiText(isHost ? (canStart ? "ALL READY! Press START MATCH" : "All connected players must click READY before start")
                              : (myReady ? "Waiting for squad / Host to start..." : "Click READY when set!"),
                       {WIN_W * 0.5f, 434.f}, canStart ? sf::Color{96, 255, 196} : sf::Color{255, 214, 112}, 15, true);

            keypadRects_.clear();
            if (isHost) {
                const char* lbls[] = {myReady ? "UNREADY" : "READY", net_.connectedClientCount() == 0 ? "START SOLO" : "START MATCH", "CREATE ROOM CODE", "CANCEL"};
                const float bw = 172.f, bg = 14.f;
                const float bx0 = (WIN_W - (bw * 4.f + bg * 3.f)) * 0.5f;
                for (int i = 0; i < 4; ++i) {
                    const float x = bx0 + i * (bw + bg);
                    keypadRects_.push_back({{x, 476.f}, {bw, 52.f}});
                    sf::RectangleShape b({bw, 52.f});
                    b.setPosition({x, 476.f});
                    b.setFillColor((i == 1 && !canStart) ? sf::Color{30, 28, 36, 180} : sf::Color{34, 34, 52, 238});
                    b.setOutlineThickness(2.2f);
                    b.setOutlineColor(i == 0 ? (myReady ? sf::Color{96, 255, 196} : sf::Color{255, 214, 96})
                                    : i == 1 ? (canStart ? sf::Color{96, 255, 196} : sf::Color{92, 92, 112})
                                    : i == 2 ? sf::Color{118, 214, 255}
                                             : sf::Color{255, 118, 96});
                    window_.draw(b);
                    drawUiText(lbls[i], {x + bw * 0.5f, 502.f}, {255, 248, 238}, 13, true);
                }
            } else {
                const char* lbls[] = {myReady ? "UNREADY" : "READY", "LEAVE LOBBY"};
                const float bw = 230.f, bg = 24.f;
                const float bx0 = (WIN_W - (bw * 2.f + bg)) * 0.5f;
                for (int i = 0; i < 2; ++i) {
                    const float x = bx0 + i * (bw + bg);
                    keypadRects_.push_back({{x, 476.f}, {bw, 52.f}});
                    sf::RectangleShape b({bw, 52.f});
                    b.setPosition({x, 476.f});
                    b.setFillColor(i == 0 && myReady ? sf::Color{28, 76, 66} : sf::Color{34, 34, 52, 238});
                    b.setOutlineThickness(2.2f);
                    b.setOutlineColor(i == 0 ? (myReady ? sf::Color{96, 255, 196} : sf::Color{255, 214, 96}) : sf::Color{255, 118, 96});
                    window_.draw(b);
                    drawUiText(lbls[i], {x + bw * 0.5f, 502.f}, {255, 248, 238}, 16, true);
                }
            }
            return;
        }

        if (menuSubPage_ == 4) {
            // Join Co-Op: Toggle between 4-Char Online Room Code (letter keypad) & LAN IP!
            sf::RectangleShape panel({640.f, 520.f});
            panel.setPosition({(WIN_W - 640.f) * 0.5f, 100.f});
            panel.setFillColor({16, 16, 26, 244});
            panel.setOutlineThickness(3.f);
            panel.setOutlineColor({255, 214, 72});
            window_.draw(panel);

            drawUiText("JOIN CO-OP", {WIN_W * 0.5f, 134.f}, {255, 224, 112}, 26, true);

            keypadRects_.clear();
            // [0] ROOM CODE tab, [1] LAN IP tab
            const char* tabs[] = {"ONLINE CODE", "LAN IP"};
            for (int t = 0; t < 2; ++t) {
                const bool active = (t == 0 ? joinCodeMode_ : !joinCodeMode_);
                const float tx = WIN_W * 0.5f - 210.f + t * 218.f;
                keypadRects_.push_back({{tx, 158.f}, {202.f, 36.f}});
                sf::RectangleShape tb({202.f, 36.f});
                tb.setPosition({tx, 158.f});
                tb.setFillColor(active ? sf::Color{36, 72, 68, 245} : sf::Color{28, 30, 42, 230});
                tb.setOutlineThickness(2.f);
                tb.setOutlineColor(active ? sf::Color{96, 255, 214} : sf::Color{92, 98, 122});
                window_.draw(tb);
                drawUiText(tabs[t], {tx + 101.f, 176.f}, active ? sf::Color{118, 255, 224} : sf::Color{190, 198, 216}, 14, true);
            }

            sf::RectangleShape box({440.f, 48.f});
            box.setPosition({(WIN_W - 440.f) * 0.5f, 206.f});
            box.setFillColor({10, 12, 18});
            box.setOutlineThickness(2.f);
            box.setOutlineColor({118, 242, 255});
            window_.draw(box);
            const std::string displayVal = joinCodeMode_ ? joinCode_ : joinIp_;
            drawUiText(displayVal + "_", {WIN_W * 0.5f, 230.f}, {255, 252, 240}, joinCodeMode_ ? 28 : 23, true);

            const std::string subMsg = !net_.statusMsg.empty()
                ? net_.statusMsg
                : (joinCodeMode_ ? ("Relay: " + net_.relayHost + ":" + std::to_string(net_.relayPort)) : "Direct UDP 54000 (Wi-Fi / Hotspot)");
            drawUiText(subMsg, {WIN_W * 0.5f, 270.f}, {118, 248, 224}, 13, true);

            if (joinCodeMode_) {
                static constexpr const char* ALPHA = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
                const float kw = 58.f, kh = 46.f, kg = 8.f;
                const float kx0 = (WIN_W - (kw * 8.f + kg * 7.f)) * 0.5f;
                const float ky0 = 292.f;
                for (int i = 0; i < 32; ++i) {
                    const float x = kx0 + (i % 8) * (kw + kg);
                    const float y = ky0 + (i / 8) * (kh + kg);
                    keypadRects_.push_back({{x, y}, {kw, kh}});
                    sf::RectangleShape b({kw, kh});
                    b.setPosition({x, y});
                    b.setFillColor({32, 34, 48, 240});
                    b.setOutlineThickness(2.f);
                    b.setOutlineColor({96, 104, 132});
                    window_.draw(b);
                    std::string ch(1, ALPHA[i]);
                    drawUiText(ch, {x + kw * 0.5f, y + kh * 0.5f}, {255, 248, 238}, 18, true);
                }
                const float ay = ky0 + 4.f * (kh + kg) + 12.f;
                const char* act[] = {"DEL", "JOIN", "BACK"};
                const float aw[] = {132.f, 220.f, 132.f};
                float ax = (WIN_W - (aw[0] + aw[1] + aw[2] + 24.f)) * 0.5f;
                for (int i = 0; i < 3; ++i) {
                    keypadRects_.push_back({{ax, ay}, {aw[i], 48.f}});
                    sf::RectangleShape b({aw[i], 48.f});
                    b.setPosition({ax, ay});
                    b.setFillColor(i == 1 ? sf::Color{32, 72, 66} : (i == 0 ? sf::Color{44, 40, 56} : sf::Color{56, 32, 38}));
                    b.setOutlineThickness(2.f);
                    b.setOutlineColor(i == 1 ? sf::Color{92, 255, 214} : (i == 0 ? sf::Color{255, 214, 96} : sf::Color{255, 118, 96}));
                    window_.draw(b);
                    drawUiText(act[i], {ax + aw[i] * 0.5f, ay + 24.f}, {255, 250, 240}, 18, true);
                    ax += aw[i] + 12.f;
                }
            } else {
                const char* keys[] = {"1","2","3","4","5","6","7","8","9",".","0","DEL"};
                const float kw = 112.f, kh = 50.f, kg = 12.f;
                const float kx0 = (WIN_W - (kw * 3.f + kg * 2.f)) * 0.5f;
                const float ky0 = 294.f;
                for (int i = 0; i < 12; ++i) {
                    const float x = kx0 + (i % 3) * (kw + kg);
                    const float y = ky0 + (i / 3) * (kh + kg);
                    keypadRects_.push_back({{x, y}, {kw, kh}});
                    sf::RectangleShape b({kw, kh});
                    b.setPosition({x, y});
                    b.setFillColor({32, 34, 48, 240});
                    b.setOutlineThickness(2.f);
                    b.setOutlineColor({96, 104, 132});
                    window_.draw(b);
                    drawUiText(keys[i], {x + kw * 0.5f, y + kh * 0.5f}, {255, 248, 238}, 18, true);
                }
                const char* act[] = {"JOIN", "BACK"};
                for (int i = 0; i < 2; ++i) {
                    const float x = kx0 + i * 186.f;
                    const float y = ky0 + 4.f * (kh + kg) + 4.f;
                    keypadRects_.push_back({{x, y}, {174.f, 48.f}});
                    sf::RectangleShape b({174.f, 48.f});
                    b.setPosition({x, y});
                    b.setFillColor(i == 0 ? sf::Color{32, 72, 66} : sf::Color{56, 32, 38});
                    b.setOutlineThickness(2.f);
                    b.setOutlineColor(i == 0 ? sf::Color{92, 255, 214} : sf::Color{255, 118, 96});
                    window_.draw(b);
                    drawUiText(act[i], {x + 87.f, y + 24.f}, {255, 250, 240}, 18, true);
                }
            }
            return;
        }

        // Main Menu Page
        const float pulse = 1.f + std::sin(globalTime_ * 3.f) * 0.03f;
        drawUiText("HOLLOW MANOR", {WIN_W * 0.5f, 128.f}, {236, 178, 86}, static_cast<unsigned>(68 * pulse), true);
        drawUiText("STEALTH  ·  SURVIVAL  ·  CO-OP", {WIN_W * 0.5f, 192.f}, {218, 216, 236}, 17, true);

        const std::string soloLabel = hasCheckpoint_
            ? ("CONTINUE (FL " + std::to_string(saveData_.savedFloor) + ")")
            : "PLAY SOLO";
        const char* labels[] = {soloLabel.c_str(), "HOST CO-OP", "JOIN CO-OP", "CONTROLS", "ARMORY GUIDE", "QUIT"};
        menuBtnRects_.clear();
        const sf::Vector2i mpx = sf::Mouse::getPosition(window_);
        const sf::Vector2f mp = window_.mapPixelToCoords(mpx, uiView_);

        const float bw = 310.f;
        const float bh = 48.f;
        const float startX = (WIN_W - bw) * 0.5f;
        const float startY = 236.f;
        const float gap = 14.f;

        for (int i = 0; i < 6; ++i) {
            const float y = startY + static_cast<float>(i) * (bh + gap);
            sf::FloatRect r{{startX, y}, {bw, bh}};
            menuBtnRects_.push_back(r);
            if (r.contains(mp)) menuIndex_ = i;

            const bool sel = (menuIndex_ == i);
            sf::RectangleShape btn({bw, bh});
            btn.setPosition({startX, y});
            btn.setFillColor(sel ? sf::Color{44, 42, 62, 240} : sf::Color{18, 18, 28, 215});
            btn.setOutlineThickness(sel ? 3.f : 2.f);
            btn.setOutlineColor(sel ? sf::Color{118, 248, 224} : sf::Color{96, 92, 118});
            window_.draw(btn);

            drawUiText(labels[i], {WIN_W * 0.5f, y + bh * 0.5f},
                       sel ? sf::Color{255, 238, 178} : sf::Color{214, 220, 238}, 20, true);
        }

        drawUiText(hasCheckpoint_
                       ? ("Saved Level: Floor " + std::to_string(saveData_.savedFloor) + "  ·  [N] New Run (Fl 1)  ·  Best Floor: " + std::to_string(bestFloor_))
                       : ("W/S, Mouse or Touch  ·  Best Floor: " + std::to_string(bestFloor_)),
                   {WIN_W * 0.5f, 650.f}, {168, 178, 198}, 15, true);
    }

    void drawLevelUpOverlay() {
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({8, 8, 18, 180});
        window_.draw(dim);

        drawUiText("LEVEL UP!  CHOOSE AN UPGRADE", {WIN_W * 0.5f, 150.f}, {255, 224, 96}, 32, true);
        upgradeCardRects_.clear();

        const float cw = 270.f;
        const float ch = 220.f;
        const float gap = 34.f;
        const float startX = (WIN_W - (cw * 3.f + gap * 2.f)) * 0.5f;
        const float y = 240.f;

        for (std::size_t i = 0; i < currentUpgrades_.size(); ++i) {
            const auto& u = currentUpgrades_[i];
            const float x = startX + static_cast<float>(i) * (cw + gap);
            sf::FloatRect r{{x, y}, {cw, ch}};
            upgradeCardRects_.push_back(r);

            sf::RectangleShape card({cw, ch});
            card.setPosition({x, y});
            card.setFillColor({22, 22, 34, 240});
            card.setOutlineThickness(3.f);
            card.setOutlineColor(u.accent);
            window_.draw(card);

            drawUiText("[" + std::to_string(i + 1) + "]", {x + cw * 0.5f, y + 36.f}, u.accent, 22, true);
            drawUiText(u.title, {x + cw * 0.5f, y + 84.f}, {255, 250, 240}, 22, true);
            drawUiText(u.desc, {x + cw * 0.5f, y + 148.f}, {204, 212, 232}, 16, true);
        }
    }

    void drawShopOverlay() {
        const Player& local = localOp();
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({8, 8, 16, 204});
        window_.draw(dim);

        drawUiText("MANOR ARMORY   —   GOLD: " + std::to_string(local.gold),
                   {WIN_W * 0.5f, 64.f}, {255, 224, 96}, 30, true);
        drawUiText("Tap card / [1]-[8] Bows & Swords · [9] Arrows · [0] Tonic · [-] Bomb · [B]/[ESC] Close",
                   {WIN_W * 0.5f, 98.f}, {198, 212, 232}, 14, true);

        shopCardRects_.clear();
        const auto guns = getGuns();
        const auto swords = getSwords();

        const float cw = 266.f;
        const float ch = 188.f;
        const float gx = 20.f;
        const float startX = (WIN_W - (cw * 4.f + gx * 3.f)) * 0.5f;
        const float row1Y = 148.f;
        const float row2Y = 368.f;

        drawUiText("BOWS & ARROWS (NO RELOAD — each bow has a unique arrow power!)", {WIN_W * 0.5f, 128.f}, {255, 224, 148}, 15, true);
        for (int i = 0; i < 4; ++i) {
            const auto ui = static_cast<std::size_t>(i);
            const float x = startX + static_cast<float>(i) * (cw + gx);
            shopCardRects_.push_back({{x, row1Y}, {cw, ch}});
            const bool owned = local.gunUnlocked[ui];
            const bool eq = (local.currentGun == i);
            const bool canBuy = (local.gold >= guns[ui].price);
            const std::string st = eq ? "EQUIPPED"
                                 : owned ? "EQUIP"
                                         : (std::to_string(guns[ui].price) + " GOLD");
            const sf::Color bc = eq ? sf::Color{92, 255, 214}
                               : owned ? sf::Color{118, 218, 255}
                               : canBuy ? sf::Color{255, 214, 72}
                                        : sf::Color{96, 86, 98};

            sf::RectangleShape card({cw, ch});
            card.setPosition({x, row1Y});
            card.setFillColor({20, 20, 32, 244});
            card.setOutlineThickness(3.f);
            card.setOutlineColor(bc);
            window_.draw(card);

            drawUiText("[" + std::to_string(i + 1) + "] " + guns[ui].name, {x + cw * 0.5f, row1Y + 24.f}, {255, 248, 238}, 17, true);
            const sf::Texture& bt = assets_.gunTexSet[ui];
            sf::Sprite bs(bt);
            const auto bsz = bt.getSize();
            bs.setOrigin({bsz.x * 0.5f, bsz.y * 0.5f});
            bs.setPosition({x + cw * 0.5f, row1Y + 70.f});
            bs.setRotation(sf::degrees(-25.f));
            bs.setScale({1.05f, 1.05f});
            window_.draw(bs);
            drawUiText(guns[ui].arrowName, {x + cw * 0.5f, row1Y + 112.f}, guns[ui].tracerColor, 13, true);
            drawUiText(guns[ui].desc, {x + cw * 0.5f, row1Y + 138.f}, {204, 212, 232}, 12, true);
            drawUiText(st, {x + cw * 0.5f, row1Y + 168.f}, bc, 15, true);
        }

        drawUiText("ELEMENTAL & MAGIC SWORDS (Also found on dungeon floors!)", {WIN_W * 0.5f, 348.f}, {152, 238, 255}, 15, true);
        for (int s = 1; s <= 4; ++s) {
            const auto ui = static_cast<std::size_t>(s);
            const float x = startX + static_cast<float>(s - 1) * (cw + gx);
            shopCardRects_.push_back({{x, row2Y}, {cw, ch}});
            const bool owned = local.swordUnlocked[ui];
            const bool eq = (local.currentSword == s);
            const bool canBuy = (local.gold >= swords[ui].price);
            const std::string st = eq ? "EQUIPPED"
                                 : owned ? "EQUIP"
                                         : (std::to_string(swords[ui].price) + " GOLD");
            const sf::Color bc = eq ? sf::Color{92, 255, 214}
                               : owned ? swords[ui].arcColor
                               : canBuy ? sf::Color{255, 214, 72}
                                        : sf::Color{96, 86, 98};

            sf::RectangleShape card({cw, ch});
            card.setPosition({x, row2Y});
            card.setFillColor({22, 18, 34, 244});
            card.setOutlineThickness(3.f);
            card.setOutlineColor(bc);
            window_.draw(card);

            drawUiText("[" + std::to_string(s + 4) + "] " + swords[ui].name, {x + cw * 0.5f, row2Y + 24.f}, swords[ui].arcColor, 17, true);
            const sf::Texture& stex = assets_.swordTexSet[ui];
            sf::Sprite ss(stex);
            const auto ssz = stex.getSize();
            ss.setOrigin({ssz.x * 0.5f, ssz.y * 0.5f});
            ss.setPosition({x + cw * 0.5f, row2Y + 72.f});
            ss.setRotation(sf::degrees(-18.f));
            ss.setScale({1.8f, 1.8f});
            window_.draw(ss);
            drawUiText(swords[ui].desc, {x + cw * 0.5f, row2Y + 124.f}, {204, 212, 232}, 13, true);
            drawUiText(st, {x + cw * 0.5f, row2Y + 164.f}, bc, 15, true);
        }

        // Bottom supply bar: [9] Arrows, [0] Health Tonic, [-] Frag Bomb
        const float sw = (cw * 4.f + gx * 3.f - gx * 2.f) / 3.f;
        const float sy = 592.f;
        const float sh = 74.f;
        const char* sTitles[3] = {"[9] ARROWS REFILL", "[0] HEALTH TONIC", "[-] FRAG BOMB"};
        const std::string sDescs[3] = {
            "Refill quiver + reserve — 20G",
            "+1 Tonic (50% HP) — 30G",
            std::to_string(local.bombs) + "/" + std::to_string(local.maxBombs) + " owned — 35G"
        };
        const bool sCan[3] = {local.gold >= 20, local.gold >= 30, local.gold >= 35 && local.bombs < local.maxBombs};
        const sf::Color sCol[3] = {{255, 214, 72}, {126, 255, 198}, {255, 148, 72}};
        for (int k = 0; k < 3; ++k) {
            const float x = startX + static_cast<float>(k) * (sw + gx);
            shopCardRects_.push_back({{x, sy}, {sw, sh}});
            sf::RectangleShape b({sw, sh});
            b.setPosition({x, sy});
            b.setFillColor({22, 18, 28, 244});
            b.setOutlineThickness(2.5f);
            b.setOutlineColor(sCan[k] ? sCol[k] : sf::Color{96, 86, 98});
            window_.draw(b);
            drawUiText(sTitles[k], {x + sw * 0.5f, sy + 24.f}, sCan[k] ? sCol[k] : sf::Color{168, 160, 168}, 16, true);
            drawUiText(sDescs[k], {x + sw * 0.5f, sy + 50.f}, {204, 212, 232}, 13, true);
        }
    }

    void goToMainMenu() {
        net_.close();
        touch_.reset();
        remoteIns_ = {};
        remoteLatches_ = {};
        hasSavedRemote_ = {};
        savedRemoteTokens_ = {};
        activeMask_ = 1u;
        readyMask_ = 0;
        lobbyStarted_ = false;
        txSnapSeq_ = 0;
        lastRxSnapSeq_ = 0;
        lastRxRunId_ = 0;
        forceFullSync_ = false;
        snapNextPartnerPos_ = false;
        snapNextPlayerPos_ = false;
        hostLeftGame_ = false;
        reconnectToastTimer_ = 0.f;
        menuSubPage_ = 0;
        menuIndex_ = 0;
        mode_ = GameMode::Title;
        audio_.play(Sfx::Swap, 48.f);
    }

    bool handleLayoutClick(const sf::Vector2f& mp) {
        if (layoutBtnRects_.size() < 4) return false;
        if (layoutBtnRects_[0].contains(mp)) {
            touch_.setAimRadius(touch_.aimRadius() - 10.f);
            audio_.play(Sfx::Swap, 42.f, 0.9f, false);
            return true;
        }
        if (layoutBtnRects_[1].contains(mp)) {
            touch_.setAimRadius(touch_.aimRadius() + 10.f);
            audio_.play(Sfx::Swap, 42.f, 1.15f, false);
            return true;
        }
        if (layoutBtnRects_[2].contains(mp)) {
            touch_.resetLayout();
            audio_.play(Sfx::Swap, 48.f, 1.f, false);
            return true;
        }
        if (layoutBtnRects_[3].contains(mp)) {
            (void)touch_.saveLayout();
            mouseLayoutDrag_ = false;
            touch_.endEditDrag();
            audio_.play(Sfx::Buy, 60.f, 1.1f, false);
            mode_ = GameMode::Playing;
            return true;
        }
        return false;
    }

    void drawTouchLayoutOverlay() {
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({8, 10, 18, 175});
        window_.draw(dim);

        // Top toolbar: AIM -, AIM +, RESET, SAVE
        sf::RectangleShape bar({WIN_W - 80.f, 62.f});
        bar.setPosition({40.f, 14.f});
        bar.setFillColor({18, 20, 32, 240});
        bar.setOutlineThickness(2.f);
        bar.setOutlineColor({118, 242, 255});
        window_.draw(bar);

        drawUiText("DRAG CONTROLS TO FIT YOUR HANDS  ·  AIM: " +
                   std::to_string(static_cast<int>(touch_.aimRadius())) + "px",
                   {330.f, 45.f}, {255, 232, 152}, 15, true);

        layoutBtnRects_.clear();
        const char* labels[] = {"AIM -", "AIM +", "RESET", "SAVE"};
        const float xs[] = {640.f, 756.f, 890.f, 1044.f};
        const float ws[] = {104.f, 104.f, 132.f, 156.f};
        const sf::Color cols[] = {{255, 198, 92}, {255, 198, 92}, {255, 118, 96}, {96, 255, 196}};
        for (int i = 0; i < 4; ++i) {
            sf::FloatRect r{{xs[i], 24.f}, {ws[i], 42.f}};
            layoutBtnRects_.push_back(r);
            sf::RectangleShape b(r.size);
            b.setPosition(r.position);
            b.setFillColor({32, 34, 52, 245});
            b.setOutlineThickness(2.f);
            b.setOutlineColor(cols[i]);
            window_.draw(b);
            drawUiText(labels[i], {xs[i] + ws[i] * 0.5f, 45.f}, cols[i], 15, true);
        }

        touch_.draw(window_, assets_.hasFont ? &assets_.font : nullptr, true);
    }

    void activatePauseItem(int idx) {
        if (idx == 0) {
            mode_ = GameMode::Playing;
            audio_.play(Sfx::Swap, 44.f);
        } else if (idx == 1) {
            mode_ = GameMode::TouchLayout;
            audio_.play(Sfx::Swap, 48.f);
        } else if (idx == 2) {
            requestCoopRestart();
        } else if (idx == 3) {
            goToMainMenu();
        } else if (idx == 4) {
            window_.close();
        }
    }

    void drawPausedOverlay() {
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({8, 8, 16, 188});
        window_.draw(dim);
        drawUiText("PAUSED", {WIN_W * 0.5f, 168.f}, {255, 224, 128}, 46, true);

        const char* labels[] = {"RESUME", "CONTROLS LAYOUT", "RESTART RUN", "MAIN MENU", "QUIT"};
        pauseBtnRects_.clear();
        const sf::Vector2f mp = window_.mapPixelToCoords(sf::Mouse::getPosition(window_), uiView_);
        const float bw = 300.f, bh = 48.f, sx = (WIN_W - bw) * 0.5f, sy = 236.f, gap = 14.f;

        for (int i = 0; i < 5; ++i) {
            const float y = sy + i * (bh + gap);
            sf::FloatRect r{{sx, y}, {bw, bh}};
            pauseBtnRects_.push_back(r);
            const bool hov = r.contains(mp);
            sf::RectangleShape btn({bw, bh});
            btn.setPosition({sx, y});
            btn.setFillColor(hov ? sf::Color{44, 42, 66, 244} : sf::Color{20, 20, 32, 232});
            btn.setOutlineThickness(hov ? 3.f : 2.f);
            btn.setOutlineColor(i == 1 ? sf::Color{96, 248, 198}
                              : i == 3 ? sf::Color{255, 214, 72}
                              : hov ? sf::Color{118, 248, 224}
                                    : sf::Color{96, 92, 118});
            window_.draw(btn);
            drawUiText(labels[i], {WIN_W * 0.5f, y + bh * 0.5f},
                       hov ? sf::Color{255, 244, 198} : sf::Color{224, 228, 240}, 19, true);
        }
        drawUiText("ESC/P: Resume  ·  R: Restart  ·  Backspace: Main Menu", {WIN_W * 0.5f, 592.f}, {168, 178, 198}, 14, true);
    }

    void drawGameOverOverlay() {
        sf::RectangleShape dim({static_cast<float>(WIN_W), static_cast<float>(WIN_H)});
        dim.setFillColor({22, 6, 10, 195});
        window_.draw(dim);
        drawUiText("CLAIMED BY THE MANOR", {WIN_W * 0.5f, WIN_H * 0.28f}, {255, 86, 86}, 44, true);
        drawUiText("FLOOR " + std::to_string(floor_) +
                   "   MAP #" + std::to_string(net_.floorSeed) +
                   "   KILLS " + std::to_string(player_.kills) +
                   "   BACKSTAB " + std::to_string(player_.stealthKills) +
                   "   HIDDEN " + std::to_string(player_.bodiesHidden) +
                   "   TIME " + formatTime(runTimer_),
                   {WIN_W * 0.5f, WIN_H * 0.40f}, {244, 228, 192}, 18, true);

        const bool isCoop = (net_.role != NetRole::Solo && net_.peerConnected);
        if (isCoop) {
            drawUiText("ALL CONNECTED PLAYERS MUST PRESS OK TO RESTART",
                       {WIN_W * 0.5f, WIN_H * 0.46f}, {255, 224, 112}, 16, true);
            const std::uint8_t actMask = computeActiveMask();
            int count = 0;
            for (int s = 0; s < MAX_PLAYERS; ++s) if (actMask & (1u << s)) ++count;
            const float pw = 166.f, pg = 14.f;
            float px = (WIN_W - (pw * count + pg * std::max(0, count - 1))) * 0.5f;
            for (int s = 0; s < MAX_PLAYERS; ++s) {
                if (!(actMask & (1u << s))) continue;
                const bool ready = (readyMask_ & (1u << s)) != 0u;
                sf::RectangleShape pill({pw, 40.f});
                pill.setPosition({px, WIN_H * 0.50f});
                pill.setFillColor(ready ? sf::Color{24, 72, 62, 240} : sf::Color{38, 28, 36, 240});
                pill.setOutlineThickness(2.f);
                pill.setOutlineColor(ready ? sf::Color{96, 255, 196} : slotColor(s));
                window_.draw(pill);
                drawUiText("P" + std::to_string(s + 1) + (ready ? ": OK!" : ": WAIT"),
                           {px + pw * 0.5f, WIN_H * 0.50f + 20.f},
                           ready ? sf::Color{118, 255, 224} : sf::Color{255, 214, 148}, 15, true);
                px += pw + pg;
            }
        }

        const bool myReady = ((readyMask_ & (1u << mySlot())) != 0u);
        sf::RectangleShape okBtn(gameOverOkRect_.size);
        okBtn.setPosition(gameOverOkRect_.position);
        okBtn.setFillColor(myReady ? sf::Color{28, 68, 58, 245} : sf::Color{44, 38, 62, 245});
        okBtn.setOutlineThickness(3.f);
        okBtn.setOutlineColor(myReady ? sf::Color{96, 255, 196} : sf::Color{118, 242, 255});
        window_.draw(okBtn);
        drawUiText(isCoop ? (myReady ? "WAITING FOR SQUAD..." : "OK — READY TO START")
                          : (hasCheckpoint_ ? ("OK — RESPAWN FLOOR " + std::to_string(saveData_.savedFloor)) : "OK — PLAY AGAIN"),
                   {WIN_W * 0.5f, gameOverOkRect_.position.y + gameOverOkRect_.size.y * 0.5f},
                   {255, 250, 240}, 18, true);
        drawUiText("R / ENTER / SPACE / CLICK OK", {WIN_W * 0.5f, WIN_H * 0.74f}, {168, 178, 198}, 14, true);
    }
};

} // namespace ec
