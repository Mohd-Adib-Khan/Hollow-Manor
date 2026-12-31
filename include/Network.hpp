#pragma once

#include "Types.hpp"
#include <SFML/Network.hpp>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace ec {

#ifndef HM_DEFAULT_RELAY_HOST
#define HM_DEFAULT_RELAY_HOST "sincerely-humans.tun.ply.gg"
#endif
#ifndef HM_DEFAULT_RELAY_PORT
#define HM_DEFAULT_RELAY_PORT 63520
#endif

inline constexpr unsigned short NET_PORT = 54000;
inline constexpr unsigned short RELAY_PORT = static_cast<unsigned short>(HM_DEFAULT_RELAY_PORT);
inline constexpr float PEER_STALE_SEC = 2.0f;
inline constexpr float PEER_TIMEOUT_SEC = 4.0f;
inline constexpr float RECONNECT_RETRY_SEC = 0.65f;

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
    LevelUpPick = 9,
    Leave = 10,
    ShopBuy = 11,
    RelayCreate = 20,
    RelayCreated = 21,
    RelayJoin = 22,
    RelayJoined = 23,
    RelayData = 24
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
    std::uint8_t ammo = 4, reserveAmmo = 12, gun = 0, bombs = 2, potions = 1;
    std::uint8_t level = 1;
    std::uint8_t flags = 0; // bit0=sneak, bit1=carry, bit2=hasKey, bit3=muzzle, bit4=knife, bit5=facingLeft, bit6=reloading, bit7=downed
    std::uint8_t unlockedMask = 1; // bit0..3 = gunUnlocked[0..3]
    std::uint8_t carriedKind = 0;
};

struct NetSnapshot {
    std::uint32_t runId = 1;
    std::uint32_t seq = 0;
    std::uint32_t seed = 0;
    std::int32_t floorNum = 1;
    std::int32_t hauntAlert = 0;
    std::uint8_t stairsOpen = 0;
    std::uint8_t gameMode = 0; // bit0=GameOver, bit1=p1ReadyRestart, bit2=p2ReadyRestart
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
    std::uint16_t mask = 0; // bit0=sneak,1=fire,2=knife,3=bomb,4=dash,5=interact,6=potion,7=swapGun,8=reload
    std::uint8_t gun = 0;
};

class NetSession {
public:
    NetRole role = NetRole::Solo;
    bool peerConnected = false;
    bool everConnected = false;
    std::uint32_t peerToken = 0;
    std::uint32_t floorSeed = 12345u;
    int pingMs = -1;
    float timeSincePeerPkt = 0.f;
    std::string localIp = "127.0.0.1";
    std::string stunPublicEndpoint = "";
    std::string roomCode = "";
    std::string relayHost = "";
    unsigned short relayPort = RELAY_PORT;
    bool usingRelay = false;
    std::string statusMsg = "";

    NetSession() {
        socket_.setBlocking(false);
        std::random_device rd;
        sessionToken_ = static_cast<std::uint32_t>(rd());
        if (sessionToken_ == 0u) sessionToken_ = 0x5a7f31bdu;
        refreshLocalIp();
        loadRelayConfig();
    }

    void loadRelayConfig(const char* path = "relay.cfg") {
        relayHost = HM_DEFAULT_RELAY_HOST;
        relayPort = RELAY_PORT;
        if (const char* envH = std::getenv("HM_RELAY_HOST"); envH && envH[0] != '\0') {
            relayHost = envH;
        }
        if (const char* envP = std::getenv("HM_RELAY_PORT"); envP && envP[0] != '\0') {
            const int p = std::atoi(envP);
            if (p > 0 && p < 65536) relayPort = static_cast<unsigned short>(p);
        }
        std::ifstream f(path);
        if (f) {
            std::string h;
            unsigned short p = relayPort;
            if (f >> h && !h.empty()) {
                relayHost = h;
                if (f >> p && p > 0) relayPort = p;
            }
        }
    }

    // Pure RFC 5389 STUN Binding Response parser (unit-testable offline!)
    static std::optional<std::string> parseStunResponse(const std::uint8_t* data, std::size_t len) {
        if (!data || len < 20) return std::nullopt;
        // Message type 0x0101 = Binding Success Response; magic cookie 0x2112A442 at bytes 4..7
        if (data[0] != 0x01 || data[1] != 0x01) return std::nullopt;
        if (data[4] != 0x21 || data[5] != 0x12 || data[6] != 0xA4 || data[7] != 0x42) return std::nullopt;
        const std::size_t msgLen = (static_cast<std::size_t>(data[2]) << 8) | data[3];
        const std::size_t end = std::min(len, 20 + msgLen);
        std::size_t off = 20;
        while (off + 4 <= end) {
            const std::uint16_t attrType = (static_cast<std::uint16_t>(data[off]) << 8) | data[off + 1];
            const std::size_t attrLen = (static_cast<std::size_t>(data[off + 2]) << 8) | data[off + 3];
            off += 4;
            if (off + attrLen > end) break;
            if (attrType == 0x0020 && attrLen >= 8 && data[off + 1] == 0x01) { // XOR-MAPPED-ADDRESS IPv4
                const std::uint16_t xport = (static_cast<std::uint16_t>(data[off + 2]) << 8) | data[off + 3];
                const unsigned port = static_cast<unsigned>(xport ^ 0x2112u);
                const unsigned a = data[off + 4] ^ 0x21u;
                const unsigned b = data[off + 5] ^ 0x12u;
                const unsigned c = data[off + 6] ^ 0xA4u;
                const unsigned d = data[off + 7] ^ 0x42u;
                return std::to_string(a) + "." + std::to_string(b) + "." +
                       std::to_string(c) + "." + std::to_string(d) + ":" + std::to_string(port);
            }
            if (attrType == 0x0001 && attrLen >= 8 && data[off + 1] == 0x01) { // MAPPED-ADDRESS IPv4
                const unsigned port = (static_cast<unsigned>(data[off + 2]) << 8) | data[off + 3];
                return std::to_string(data[off + 4]) + "." + std::to_string(data[off + 5]) + "." +
                       std::to_string(data[off + 6]) + "." + std::to_string(data[off + 7]) + ":" + std::to_string(port);
            }
            off += (attrLen + 3) & ~std::size_t{3};
        }
        return std::nullopt;
    }

    // Sends a 20-byte RFC 5389 STUN Binding Request over our game UDP socket (zero dependencies!)
    void queryStun(const char* stunHost = "stun.l.google.com", unsigned short stunPort = 19302) {
        if (role == NetRole::Solo) return;
        const auto resolved = sf::IpAddress::resolve(stunHost);
        if (!resolved) return;
        std::uint8_t req[20]{};
        req[0] = 0x00; req[1] = 0x01; // Binding Request
        req[2] = 0x00; req[3] = 0x00; // length 0
        req[4] = 0x21; req[5] = 0x12; req[6] = 0xA4; req[7] = 0x42; // magic cookie
        for (int i = 0; i < 4; ++i) {
            req[8 + i] = static_cast<std::uint8_t>((sessionToken_ >> (i * 8)) & 0xffu);
            req[12 + i] = static_cast<std::uint8_t>((0x484d414eu >> (i * 8)) & 0xffu);
            req[16 + i] = static_cast<std::uint8_t>(0x31u + i);
        }
        (void)socket_.send(req, sizeof(req), *resolved, stunPort);
    }

    ~NetSession() { close(true); }

    std::uint32_t sessionToken() const { return sessionToken_; }
    void setSessionToken(std::uint32_t tok) { sessionToken_ = (tok == 0u) ? 0x5a7f31bdu : tok; }
    bool isReconnecting() const { return role != NetRole::Solo && everConnected && !peerConnected; }

    void markPeerTimedOut() {
        peerConnected = false;
        pingMs = -1;
        statusMsg = (role == NetRole::Host)
                        ? "Partner disconnected — waiting to rejoin"
                        : "Connection lost — reconnecting...";
    }

    void refreshLocalIp() {
        if (const auto ip = sf::IpAddress::getLocalAddress()) {
            localIp = ip->toString();
        }
    }

    void close(bool notifyPeer = true) {
        if (notifyPeer && role != NetRole::Solo && peerConnected && peerAddr_) {
            sendLeave();
        }
        socket_.unbind();
        role = NetRole::Solo;
        peerConnected = false;
        everConnected = false;
        peerToken = 0;
        pingMs = -1;
        timeSincePeerPkt = 0.f;
        peerAddr_.reset();
        relayAddr_.reset();
        usingRelay = false;
        roomCode.clear();
        stunPublicEndpoint.clear();
        statusMsg.clear();
    }

    bool startHost(unsigned short port = NET_PORT) {
        close(false);
        refreshLocalIp();
        if (socket_.bind(port) != sf::Socket::Status::Done) {
            statusMsg = "Port " + std::to_string(port) + " busy";
            return false;
        }
        role = NetRole::Host;
        statusMsg = "LAN IP: " + localIp + ":" + std::to_string(port);
        return true;
    }

    bool startRelayHost(const std::string& hostOverride = "", unsigned short portOverride = 0) {
        close(false);
        const std::string hostStr = hostOverride.empty() ? relayHost : hostOverride;
        const unsigned short rPort = portOverride ? portOverride : relayPort;
        if (hostStr.empty()) {
            statusMsg = "No relay configured (set relay.cfg or HM_RELAY_HOST)";
            return false;
        }
        const auto resolved = sf::IpAddress::resolve(hostStr);
        if (!resolved) {
            statusMsg = "Invalid relay host: " + hostStr;
            return false;
        }
        if (socket_.bind(sf::Socket::AnyPort) != sf::Socket::Status::Done) {
            statusMsg = "UDP bind failed";
            return false;
        }
        relayAddr_ = *resolved;
        relayPort_ = rPort;
        peerAddr_ = *resolved;
        peerPort_ = rPort;
        usingRelay = true;
        role = NetRole::Host;
        statusMsg = "Requesting Room Code...";
        std::uint8_t req[5];
        req[0] = static_cast<std::uint8_t>(PktType::RelayCreate);
        req[1] = static_cast<std::uint8_t>((sessionToken_ >> 24) & 0xffu);
        req[2] = static_cast<std::uint8_t>((sessionToken_ >> 16) & 0xffu);
        req[3] = static_cast<std::uint8_t>((sessionToken_ >> 8) & 0xffu);
        req[4] = static_cast<std::uint8_t>(sessionToken_ & 0xffu);
        (void)socket_.send(req, sizeof(req), *relayAddr_, relayPort_);
        return true;
    }

    bool startRelayClient(const std::string& rawCode, const std::string& hostOverride = "", unsigned short portOverride = 0) {
        close(false);
        std::string code;
        for (char ch : rawCode) {
            if (std::isalnum(static_cast<unsigned char>(ch)) && code.size() < 4) {
                code.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        if (code.size() != 4) {
            statusMsg = "Enter 4-char Room Code";
            return false;
        }
        const std::string hostStr = hostOverride.empty() ? relayHost : hostOverride;
        const unsigned short rPort = portOverride ? portOverride : relayPort;
        if (hostStr.empty()) {
            statusMsg = "No relay configured (set relay.cfg or HM_RELAY_HOST)";
            return false;
        }
        const auto resolved = sf::IpAddress::resolve(hostStr);
        if (!resolved) {
            statusMsg = "Invalid relay host: " + hostStr;
            return false;
        }
        if (socket_.bind(sf::Socket::AnyPort) != sf::Socket::Status::Done) {
            statusMsg = "UDP bind failed";
            return false;
        }
        relayAddr_ = *resolved;
        relayPort_ = rPort;
        peerAddr_ = *resolved;
        peerPort_ = rPort;
        usingRelay = true;
        roomCode = code;
        role = NetRole::Client;
        statusMsg = "Joining Room " + roomCode + "...";
        sendRelayJoin();
        return true;
    }

    void sendRelayJoin() {
        if (!usingRelay || !relayAddr_ || roomCode.size() != 4) return;
        std::uint8_t req[9];
        req[0] = static_cast<std::uint8_t>(PktType::RelayJoin);
        std::memcpy(req + 1, roomCode.data(), 4);
        req[5] = static_cast<std::uint8_t>((sessionToken_ >> 24) & 0xffu);
        req[6] = static_cast<std::uint8_t>((sessionToken_ >> 16) & 0xffu);
        req[7] = static_cast<std::uint8_t>((sessionToken_ >> 8) & 0xffu);
        req[8] = static_cast<std::uint8_t>(sessionToken_ & 0xffu);
        (void)socket_.send(req, sizeof(req), *relayAddr_, relayPort_);
    }

    bool startClient(const std::string& ipStr, unsigned short port = NET_PORT) {
        close(false);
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
        pkt << static_cast<std::uint8_t>(PktType::Join) << sessionToken_;
        sendPacket(pkt);
    }

    void sendLeave() {
        if (role == NetRole::Solo || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Leave) << sessionToken_;
        sendPacket(pkt);
    }

    void sendWelcome(std::uint32_t runId, std::uint32_t seed, int floorNum, bool isReconnect = false,
                     bool hasSpawnPos = false, float p1X = 0.f, float p1Y = 0.f, float p2X = 0.f, float p2Y = 0.f) {
        if (role != NetRole::Host || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Welcome)
            << runId << seed << static_cast<std::int32_t>(floorNum)
            << static_cast<std::uint8_t>(isReconnect ? 1u : 0u)
            << static_cast<std::uint8_t>(hasSpawnPos ? 1u : 0u)
            << p1X << p1Y << p2X << p2Y;
        sendPacket(pkt);
    }

    void sendPing(std::uint32_t nowMs) {
        if (role == NetRole::Solo || !peerAddr_ || !peerConnected) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Ping) << nowMs;
        sendPacket(pkt);
    }

    void sendPong(std::uint32_t echoMs) {
        if (role == NetRole::Solo || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Pong) << echoMs;
        sendPacket(pkt);
    }

    void sendInput(const RemoteInput& in) {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Input)
            << in.moveX << in.moveY << in.aimX << in.aimY << in.mask << in.gun;
        sendPacket(pkt);
    }

    void sendRestartRequest() {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::Restart);
        sendPacket(pkt);
    }

    void sendLevelUpOffer(std::uint8_t id0, std::uint8_t id1, std::uint8_t id2) {
        if (role != NetRole::Host || !peerAddr_ || !peerConnected) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::LevelUpOffer) << id0 << id1 << id2;
        sendPacket(pkt);
    }

    void sendLevelUpPick(std::uint8_t upgradeId) {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::LevelUpPick) << upgradeId;
        sendPacket(pkt);
    }

    // itemIdx: 0..6 = shop buy/equip, 10..13 = equip gun 0..3, 14 = cycle unlocked gun
    void sendShopAction(std::uint8_t itemIdx) {
        if (role != NetRole::Client || !peerAddr_) return;
        sf::Packet pkt;
        pkt << static_cast<std::uint8_t>(PktType::ShopBuy) << itemIdx;
        sendPacket(pkt);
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
        sendPacket(pkt);
    }

    // Polls all waiting UDP packets; returns true flags for host/client events
    struct PollResult {
        bool gotJoin = false;
        std::uint32_t joinToken = 0;
        bool gotWelcome = false;
        std::uint32_t welcomeRunId = 1;
        std::uint32_t welcomeSeed = 0;
        std::int32_t welcomeFloor = 1;
        bool welcomeReconnect = false;
        bool hasSpawnPos = false;
        float welcomeP1X = 0.f, welcomeP1Y = 0.f;
        float welcomeP2X = 0.f, welcomeP2Y = 0.f;
        bool gotLeave = false;
        std::uint32_t leaveToken = 0;
        bool gotInput = false;
        bool gotReconnectInput = false;
        RemoteInput input{};
        bool gotSnapshot = false;
        NetSnapshot snapshot{};
        bool gotRestart = false;
        bool gotLevelUpOffer = false;
        std::uint8_t offerIds[3]{0, 1, 2};
        bool gotLevelUpPick = false;
        std::uint8_t pickId = 0;
        bool gotShopBuy = false;
        std::uint8_t shopItem = 0;
        bool gotRelayCreated = false;
        bool gotRelayJoined = false;
        bool gotRelayError = false;
        bool gotStun = false;
    };

    PollResult poll(std::uint32_t nowMs = 0) {
        PollResult res;
        if (role == NetRole::Solo) return res;

        std::uint8_t raw[1600];
        std::size_t received = 0;
        std::optional<sf::IpAddress> sender;
        unsigned short port = 0;
        while (socket_.receive(raw, sizeof(raw), received, sender, port) == sf::Socket::Status::Done) {
            if (received == 0) continue;

            // 1) RFC 5389 STUN Binding Response (public IP:port discovery!)
            if (received >= 20 && raw[0] == 0x01 && raw[1] == 0x01 &&
                raw[4] == 0x21 && raw[5] == 0x12 && raw[6] == 0xA4 && raw[7] == 0x42) {
                if (const auto ep = parseStunResponse(raw, received)) {
                    stunPublicEndpoint = *ep;
                    res.gotStun = true;
                }
                continue;
            }

            // 2) Relay control packets from configured relay server
            if (usingRelay && raw[0] == static_cast<std::uint8_t>(PktType::RelayCreated) && received >= 6) {
                const bool ok = raw[1] != 0;
                const std::string code(reinterpret_cast<const char*>(raw + 2), 4);
                if (ok) {
                    roomCode = code;
                    statusMsg = "ROOM CODE: " + roomCode;
                    res.gotRelayCreated = true;
                } else {
                    statusMsg = "Relay full — try LAN IP";
                    res.gotRelayError = true;
                }
                continue;
            }
            if (usingRelay && raw[0] == static_cast<std::uint8_t>(PktType::RelayJoined) && received >= 6) {
                const bool ok = raw[1] != 0;
                const std::string code(reinterpret_cast<const char*>(raw + 2), 4);
                if (ok) {
                    roomCode = code;
                    statusMsg = "Room " + roomCode + " linked!";
                    res.gotRelayJoined = true;
                    if (role == NetRole::Client) sendJoin();
                } else {
                    statusMsg = "Room " + code + " not found/full";
                    res.gotRelayError = true;
                }
                continue;
            }

            // 3) Unwrap RelayData ([24, c0, c1, c2, c3, inner...]) or direct UDP packet
            sf::Packet pkt;
            if (usingRelay) {
                if (raw[0] != static_cast<std::uint8_t>(PktType::RelayData) || received < 6) continue;
                if (std::memcmp(raw + 1, roomCode.data(), std::min<std::size_t>(4, roomCode.size())) != 0) continue;
                pkt.append(raw + 5, received - 5);
            } else {
                pkt.append(raw, received);
            }

            std::uint8_t type = 0;
            if (!(pkt >> type)) continue;
            const auto pt = static_cast<PktType>(type);
            const bool fromKnownPeer = usingRelay || (sender && peerAddr_ && *sender == *peerAddr_);

            if (pt == PktType::Ping && sender) {
                std::uint32_t ts = 0;
                if (pkt >> ts && (fromKnownPeer || !peerAddr_)) {
                    timeSincePeerPkt = 0.f;
                    if (!peerAddr_) { peerAddr_ = *sender; peerPort_ = port; }
                    sendPong(ts);
                }
            } else if (pt == PktType::Pong && fromKnownPeer) {
                std::uint32_t ts = 0;
                if (pkt >> ts && nowMs >= ts) {
                    timeSincePeerPkt = 0.f;
                    const int rtt = static_cast<int>(nowMs - ts);
                    pingMs = (pingMs < 0) ? rtt : static_cast<int>(pingMs * 0.65f + rtt * 0.35f);
                }
            } else if (pt == PktType::Join && role == NetRole::Host && sender) {
                std::uint32_t tok = 0;
                (void)(pkt >> tok);
                const bool wasSameToken = (everConnected && tok != 0u && tok == peerToken);
                peerAddr_ = *sender;
                peerPort_ = port;
                peerToken = tok;
                peerConnected = true;
                everConnected = true;
                timeSincePeerPkt = 0.f;
                pingMs = -1;
                statusMsg = usingRelay
                                ? ((wasSameToken ? "Partner reconnected to Room " : "Partner joined Room ") + roomCode)
                                : ((wasSameToken ? "Partner reconnected from " : "Partner joined from ") + sender->toString());
                res.gotJoin = true;
                res.joinToken = tok;
            } else if (pt == PktType::Welcome && role == NetRole::Client && fromKnownPeer) {
                std::uint8_t reconn = 0, hasPos = 0;
                if (!(pkt >> res.welcomeRunId >> res.welcomeSeed >> res.welcomeFloor)) continue;
                (void)(pkt >> reconn);
                res.welcomeReconnect = (reconn != 0u);
                if (pkt >> hasPos >> res.welcomeP1X >> res.welcomeP1Y >> res.welcomeP2X >> res.welcomeP2Y) {
                    res.hasSpawnPos = (hasPos != 0u);
                }
                peerConnected = true;
                everConnected = true;
                timeSincePeerPkt = 0.f;
                floorSeed = res.welcomeSeed;
                statusMsg = res.welcomeReconnect ? "Reconnected!" : "Connected!";
                res.gotWelcome = true;
            } else if (pt == PktType::Leave && fromKnownPeer) {
                std::uint32_t tok = 0;
                (void)(pkt >> tok);
                if (role == NetRole::Host && peerToken != 0u && tok != 0u && tok != peerToken) continue;
                peerConnected = false;
                pingMs = -1;
                statusMsg = (role == NetRole::Host)
                                ? "Partner left — waiting to rejoin"
                                : "Host closed session";
                res.gotLeave = true;
                res.leaveToken = tok;
            } else if (pt == PktType::Input && role == NetRole::Host && fromKnownPeer) {
                RemoteInput in;
                if (pkt >> in.moveX >> in.moveY >> in.aimX >> in.aimY >> in.mask >> in.gun) {
                    timeSincePeerPkt = 0.f;
                    if (!peerConnected) {
                        peerPort_ = port;
                        peerConnected = true;
                        everConnected = true;
                        statusMsg = "Partner reconnected!";
                        res.gotReconnectInput = true;
                    }
                    res.gotInput = true;
                    res.input = in;
                }
            } else if (pt == PktType::Restart && role == NetRole::Host && fromKnownPeer) {
                timeSincePeerPkt = 0.f;
                res.gotRestart = true;
            } else if (pt == PktType::LevelUpOffer && role == NetRole::Client && fromKnownPeer) {
                timeSincePeerPkt = 0.f;
                if (pkt >> res.offerIds[0] >> res.offerIds[1] >> res.offerIds[2]) {
                    res.gotLevelUpOffer = true;
                }
            } else if (pt == PktType::LevelUpPick && role == NetRole::Host && fromKnownPeer) {
                timeSincePeerPkt = 0.f;
                if (pkt >> res.pickId) {
                    res.gotLevelUpPick = true;
                }
            } else if (pt == PktType::ShopBuy && role == NetRole::Host && fromKnownPeer) {
                timeSincePeerPkt = 0.f;
                if (pkt >> res.shopItem) {
                    res.gotShopBuy = true;
                }
            } else if (pt == PktType::Snapshot && role == NetRole::Client && fromKnownPeer) {
                NetSnapshot s;
                if (!(pkt >> s.runId >> s.seq >> s.seed >> s.floorNum >> s.hauntAlert >> s.stairsOpen >> s.gameMode)) continue;
                timeSincePeerPkt = 0.f;
                peerConnected = true;
                everConnected = true;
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
    std::optional<sf::IpAddress> relayAddr_;
    unsigned short relayPort_ = RELAY_PORT;
    std::uint32_t sessionToken_ = 0x5a7f31bdu;

    void sendPacket(sf::Packet& pkt) {
        if (usingRelay) {
            if (!relayAddr_ || roomCode.size() != 4) return;
            const std::size_t sz = pkt.getDataSize();
            if (sz == 0 || sz > 1580) return;
            std::vector<std::uint8_t> buf(5 + sz);
            buf[0] = static_cast<std::uint8_t>(PktType::RelayData);
            std::memcpy(buf.data() + 1, roomCode.data(), 4);
            std::memcpy(buf.data() + 5, pkt.getData(), sz);
            (void)socket_.send(buf.data(), buf.size(), *relayAddr_, relayPort_);
            return;
        }
        if (!peerAddr_) return;
        (void)socket_.send(pkt, *peerAddr_, peerPort_);
    }

    static void writePlayer(sf::Packet& pkt, const NetPlayerState& p) {
        pkt << p.x << p.y << p.aimX << p.aimY << p.hp << p.maxHp << p.gold << p.kills << p.xp << p.xpNext
            << p.ammo << p.reserveAmmo << p.gun << p.bombs << p.potions << p.level << p.flags << p.unlockedMask << p.carriedKind;
    }
    static void readPlayer(sf::Packet& pkt, NetPlayerState& p) {
        pkt >> p.x >> p.y >> p.aimX >> p.aimY >> p.hp >> p.maxHp >> p.gold >> p.kills >> p.xp >> p.xpNext
            >> p.ammo >> p.reserveAmmo >> p.gun >> p.bombs >> p.potions >> p.level >> p.flags >> p.unlockedMask >> p.carriedKind;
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
