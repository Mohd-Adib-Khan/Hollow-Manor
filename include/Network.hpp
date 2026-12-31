#pragma once

#include "Types.hpp"
#include <SFML/Network.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ec {

inline constexpr unsigned short NET_PORT = 54000;

enum class NetRole : std::uint8_t {
    Solo,
    Host,
    Client
};

enum class PktType : std::uint8_t {
    Join = 1,
    Welcome = 2,
    Input = 3,
    Snapshot = 4,
    Ping = 5,
    Pong = 6,
    Restart = 7,
    LevelUpOffer = 8,
    LevelUpPick = 9
};

struct NetEnemyState {
    std::uint8_t kind = 0;
    float x = 0.f, y = 0.f;
    float facingAngle = 0.f;
    std::int32_t hp = 0, maxHp = 1;
    std::uint8_t flags = 0; // bit0=alerted, bit1=enraged, bit2=runningToAlarm, bit3=facingLeft, bit4=investigating
    float suspicion = 0.f;
};

struct NetCorpseState {
    std::uint8_t kind = 0;
    float x = 0.f, y = 0.f;
    std::uint8_t flags = 0; // bit0=hidden, bit1=discovered, bit2=facingLeft
};

struct NetProjState {
    float x = 0.f, y = 0.f;
    float vx = 0.f, vy = 0.f;
    std::uint8_t colorR = 255, colorG = 224, colorB = 128;
    float radius = 4.f;
    std::uint8_t fromPlayer = 0;
};

struct NetBombState {
    float x = 0.f, y = 0.f;
    float fuse = 1.f;
};

struct NetPickupState {
    std::uint8_t kind = 0;
    float x = 0.f, y = 0.f;
};

struct NetPlayerState {
    float x = 0.f, y = 0.f;
    float aimX = 1.f, aimY = 0.f;
    std::int32_t hp = 90, maxHp = 90;
    std::int32_t gold = 0, kills = 0;
    std::int32_t xp = 0, xpNext = 55;
    std::uint8_t ammo = 4, gun = 0, bombs = 2, potions = 1;
    std::uint8_t level = 1;
    std::uint8_t flags = 0; // bit0=sneak, bit1=carry, bit2=hasKey, bit3=muzzle, bit4=knife, bit5=facingLeft
    std::uint8_t carriedKind = 0;
};

struct NetSnapshot {
    std::uint32_t runId = 1;
    std::uint32_t seq = 0;
    std::uint32_t seed = 0;
    std::int32_t floorNum = 1;
    std::int32_t hauntAlert = 0;
    std::uint8_t stairsOpen = 0;
    std::uint8_t gameMode = 0; // 0=Playing, 1=GameOver
    NetPlayerState p1{};
    NetPlayerState p2{};
    std::vector<std::uint8_t> torchLit;
    std::vector<std::uint8_t> alarmOn;
    std::vector<std::uint8_t> crateBroken;
    std::vector<std::uint8_t> chestOpen;
    std::vector<std::uint8_t> shrineUsed;
    std::vector<std::uint8_t> exploredBits; // shared minimap fog-of-war (216 bytes)
    std::vector<std::uint8_t> sfxEvents;    // synced SFX IDs so Client hears ALL game audio!
    std::vector<NetEnemyState> enemies;
    std::vector<NetCorpseState> corpses;
    std::vector<NetProjState> projs;
    std::vector<NetBombState> bombs;
    std::vector<NetPickupState> pickups;
};

struct RemoteInput {
    float moveX = 0.f, moveY = 0.f;
    float aimX = 1.f, aimY = 0.f;
    std::uint16_t mask = 0; // bit0=sneak,1=fire,2=knife,3=bomb,4=dash,5=interact,6=potion,7=swapGun
    std::uint8_t gun = 0;
};

class NetSession {
public:
    NetRole role = NetRole::Solo;
    bool peerConnected = false;
    std::uint32_t floorSeed = 12345u;
    int pingMs = -1;
    float timeSincePeerPkt = 0.f;
    std::string localIp = "127.0.0.1";
    std::string statusMsg = "";

    NetSession() {
        socket_.setBlocking(false);
        refreshLocalIp();
    }

    void refreshLocalIp() {
        if (const auto ip = sf::IpAddress::getLocalAddress()) {
            localIp = ip->toString();
        }
    }

    void close() {
        socket_.unbind();
        role = NetRole::Solo;
        peerConnected = false;
        pingMs = -1;
        timeSincePeerPkt = 0.f;
        peerAddr_.reset();
        statusMsg.clear();
    }

    bool startHost(unsigned short port = NET_PORT) {
        close();
        refreshLocalIp();
        if (socket_.bind(port) != sf::Socket::Status::Done) {
            statusMsg = "Port " + std::to_string(port) + " busy";
            return false;
        }
        role = NetRole::Host;
        statusMsg = "Share IP: " + localIp + ":" + std::to_string(port);
        return true;
    }

    bool startClient(const std::string& ipStr, unsigned short port = NET_PORT) {
        close();
        const auto resolved = sf::IpAddress::resolve(ipStr);
        if (!resolved) {
            statusMsg = "Invalid IP: " + ipStr;
            return false;
        }
        if (socket_.bind(sf::Socket::AnyPort) != sf::Socket::Status::Done) {
            statusMsg = "UDP bind failed";
            return false;
        }
        peerAddr_ = *resolved;
        peerPort_ = port;
        role = NetRole::Client;
        statusMsg = "Connecting to " + ipStr + "...";
        sendJoin();
        return true;
    }

    void sendJoin() {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Join);
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendWelcome(std::uint32_t runId, std::uint32_t seed, int floorNum) {
        if (role != NetRole::Host || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Welcome) << runId << seed << static_cast<std::int32_t>(floorNum);
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendPing(std::uint32_t nowMs) {
        if (role == NetRole::Solo || !peerAddr_ || !peerConnected) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Ping) << nowMs;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendPong(std::uint32_t echoMs) {
        if (role == NetRole::Solo || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Pong) << echoMs;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendInput(const RemoteInput& in) {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Input)
            << in.moveX << in.moveY << in.aimX << in.aimY << in.mask << in.gun;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendRestartRequest() {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Restart);
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendLevelUpOffer(std::uint8_t id0, std::uint8_t id1, std::uint8_t id2) {
        if (role != NetRole::Host || !peerAddr_ || !peerConnected) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::LevelUpOffer) << id0 << id1 << id2;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendLevelUpPick(std::uint8_t upgradeId) {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::LevelUpPick) << upgradeId;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    void sendSnapshot(const NetSnapshot& s) {
        if (role != NetRole::Host || !peerAddr_ || !peerConnected) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Snapshot)
            << s.runId << s.seq << s.seed << s.floorNum << s.hauntAlert << s.stairsOpen << s.gameMode;
        writePlayer(pkt, s.p1);
        writePlayer(pkt, s.p2);

        writeBytes(pkt, s.torchLit);
        writeBytes(pkt, s.alarmOn);
        writeBytes(pkt, s.crateBroken);
        writeBytes(pkt, s.chestOpen);
        writeBytes(pkt, s.shrineUsed);
        writeBytes(pkt, s.exploredBits);
        writeBytes(pkt, s.sfxEvents);

        const auto en = static_cast<std::uint16_t>(std::min<std::size_t>(s.enemies.size(), 18));
        pkt << en;
        for (std::size_t i = 0; i < en; ++i) {
            const auto& e = s.enemies[i];
            pkt << e.kind << e.x << e.y << e.facingAngle << e.hp << e.maxHp << e.flags << e.suspicion;
        }
        const auto cn = static_cast<std::uint16_t>(std::min<std::size_t>(s.corpses.size(), 14));
        pkt << cn;
        for (std::size_t i = 0; i < cn; ++i) {
            const auto& c = s.corpses[i];
            pkt << c.kind << c.x << c.y << c.flags;
        }
        const auto pn = static_cast<std::uint16_t>(std::min<std::size_t>(s.projs.size(), 14));
        pkt << pn;
        for (std::size_t i = 0; i < pn; ++i) {
            const auto& p = s.projs[i];
            pkt << p.x << p.y << p.vx << p.vy << p.colorR << p.colorG << p.colorB << p.radius << p.fromPlayer;
        }
        const auto bn = static_cast<std::uint16_t>(std::min<std::size_t>(s.bombs.size(), 6));
        pkt << bn;
        for (std::size_t i = 0; i < bn; ++i) {
            const auto& b = s.bombs[i];
            pkt << b.x << b.y << b.fuse;
        }
        const auto pk = static_cast<std::uint16_t>(std::min<std::size_t>(s.pickups.size(), 14));
        pkt << pk;
        for (std::size_t i = 0; i < pk; ++i) {
            const auto& q = s.pickups[i];
            pkt << q.kind << q.x << q.y;
        }
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    // Polls all waiting UDP packets; returns true flags for host/client events
    struct PollResult {
        bool gotJoin = false;
        bool gotWelcome = false;
        std::uint32_t welcomeRunId = 1;
        std::uint32_t welcomeSeed = 0;
        std::int32_t welcomeFloor = 1;
        bool gotInput = false;
        RemoteInput input{};
        bool gotSnapshot = false;
        NetSnapshot snapshot{};
        bool gotRestart = false;
        bool gotLevelUpOffer = false;
        std::uint8_t offerIds[3]{0, 1, 2};
        bool gotLevelUpPick = false;
        std::uint8_t pickId = 0;
    };

    PollResult poll(std::uint32_t nowMs = 0) {
        PollResult res;
        if (role == NetRole::Solo) return res;

        sf::Packet pkt;
        std::optional<sf::IpAddress> sender;
        unsigned short port = 0;
        while (socket_.receive(pkt, sender, port) == sf::Socket::Status::Done) {
            std::uint8_t type = 0;
            if (!(pkt >> type)) continue;
            const auto pt = static_cast<PktType>(type);
            timeSincePeerPkt = 0.f;

            if (pt == PktType::Ping && sender) {
                std::uint32_t ts = 0;
                if (pkt >> ts) {
                    if (!peerAddr_) { peerAddr_ = *sender; peerPort_ = port; }
                    sendPong(ts);
                }
            } else if (pt == PktType::Pong) {
                std::uint32_t ts = 0;
                if (pkt >> ts && nowMs >= ts) {
                    const int rtt = static_cast<int>(nowMs - ts);
                    pingMs = (pingMs < 0) ? rtt : static_cast<int>(pingMs * 0.65f + rtt * 0.35f);
                }
            } else if (pt == PktType::Join && role == NetRole::Host && sender) {
                peerAddr_ = *sender;
                peerPort_ = port;
                peerConnected = true;
                statusMsg = "Partner joined from " + sender->toString();
                res.gotJoin = true;
            } else if (pt == PktType::Welcome && role == NetRole::Client) {
                pkt >> res.welcomeRunId >> res.welcomeSeed >> res.welcomeFloor;
                peerConnected = true;
                floorSeed = res.welcomeSeed;
                statusMsg = "Connected!";
                res.gotWelcome = true;
            } else if (pt == PktType::Input && role == NetRole::Host) {
                RemoteInput in;
                if (pkt >> in.moveX >> in.moveY >> in.aimX >> in.aimY >> in.mask >> in.gun) {
                    res.gotInput = true;
                    res.input = in;
                }
            } else if (pt == PktType::Restart && role == NetRole::Host) {
                res.gotRestart = true;
            } else if (pt == PktType::LevelUpOffer && role == NetRole::Client) {
                if (pkt >> res.offerIds[0] >> res.offerIds[1] >> res.offerIds[2]) {
                    res.gotLevelUpOffer = true;
                }
            } else if (pt == PktType::LevelUpPick && role == NetRole::Host) {
                if (pkt >> res.pickId) {
                    res.gotLevelUpPick = true;
                }
            } else if (pt == PktType::Snapshot && role == NetRole::Client) {
                NetSnapshot s;
                if (!(pkt >> s.runId >> s.seq >> s.seed >> s.floorNum >> s.hauntAlert >> s.stairsOpen >> s.gameMode)) continue;
                readPlayer(pkt, s.p1);
                readPlayer(pkt, s.p2);
                readBytes(pkt, s.torchLit);
                readBytes(pkt, s.alarmOn);
                readBytes(pkt, s.crateBroken);
                readBytes(pkt, s.chestOpen);
                readBytes(pkt, s.shrineUsed);
                readBytes(pkt, s.exploredBits);
                readBytes(pkt, s.sfxEvents);

                std::uint16_t en = 0; pkt >> en;
                s.enemies.resize(en);
                for (std::size_t i = 0; i < en; ++i) {
                    auto& e = s.enemies[i];
                    pkt >> e.kind >> e.x >> e.y >> e.facingAngle >> e.hp >> e.maxHp >> e.flags >> e.suspicion;
                }
                std::uint16_t cn = 0; pkt >> cn;
                s.corpses.resize(cn);
                for (std::size_t i = 0; i < cn; ++i) {
                    auto& c = s.corpses[i];
                    pkt >> c.kind >> c.x >> c.y >> c.flags;
                }
                std::uint16_t pn = 0; pkt >> pn;
                s.projs.resize(pn);
                for (std::size_t i = 0; i < pn; ++i) {
                    auto& p = s.projs[i];
                    pkt >> p.x >> p.y >> p.vx >> p.vy >> p.colorR >> p.colorG >> p.colorB >> p.radius >> p.fromPlayer;
                }
                std::uint16_t bn = 0; pkt >> bn;
                s.bombs.resize(bn);
                for (std::size_t i = 0; i < bn; ++i) {
                    auto& b = s.bombs[i];
                    pkt >> b.x >> b.y >> b.fuse;
                }
                std::uint16_t pk = 0; pkt >> pk;
                s.pickups.resize(pk);
                for (std::size_t i = 0; i < pk; ++i) {
                    auto& q = s.pickups[i];
                    pkt >> q.kind >> q.x >> q.y;
                }
                res.gotSnapshot = true;
                res.snapshot = std::move(s);
            }
        }
        return res;
    }

private:
    sf::UdpSocket socket_;
    std::optional<sf::IpAddress> peerAddr_;
    unsigned short peerPort_ = NET_PORT;

    static void writePlayer(sf::Packet& pkt, const NetPlayerState& p) {
        pkt << p.x << p.y << p.aimX << p.aimY << p.hp << p.maxHp << p.gold << p.kills << p.xp << p.xpNext
            << p.ammo << p.gun << p.bombs << p.potions << p.level << p.flags << p.carriedKind;
    }
    static void readPlayer(sf::Packet& pkt, NetPlayerState& p) {
        pkt >> p.x >> p.y >> p.aimX >> p.aimY >> p.hp >> p.maxHp >> p.gold >> p.kills >> p.xp >> p.xpNext
            >> p.ammo >> p.gun >> p.bombs >> p.potions >> p.level >> p.flags >> p.carriedKind;
    }
    static void writeBytes(sf::Packet& pkt, const std::vector<std::uint8_t>& v) {
        const auto n = static_cast<std::uint16_t>(std::min<std::size_t>(v.size(), 512));
        pkt << n;
        for (std::size_t i = 0; i < n; ++i) pkt << v[i];
    }
    static void readBytes(sf::Packet& pkt, std::vector<std::uint8_t>& v) {
        std::uint16_t n = 0; pkt >> n;
        v.resize(n);
        for (std::size_t i = 0; i < n; ++i) pkt >> v[i];
    }
};

} // namespace ec
