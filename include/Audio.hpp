#pragma once

#include <SFML/Audio.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

namespace ec {

enum class Sfx : std::uint8_t {
    Swing,
    Hit,
    Crit,
    Kill,
    Dash,
    Hurt,
    Coin,
    Xp,
    Potion,
    Key,
    Crate,
    Chest,
    LevelUp,
    Fireball,
    Stairs,
    BossRoar,
    Nova,
    Shrine,
    Alert,
    SilentShot,
    TorchOut,
    Backstab,
    Suspicious,
    Ammo,
    EmptyClick,
    BodyHide,
    Deflect,
    AlarmBell,
    Buy,
    Swap,
    Shotgun,
    BombThrow,
    BombTick,
    BombBlast,
    AlarmOff,
    Count
};

class Audio {
public:
    Audio() {
        buffers_.resize(static_cast<std::size_t>(Sfx::Count));
        synthesizeAll();
    }

    void toggleMute() { muted_ = !muted_; }
    bool isMuted() const { return muted_; }

    // Drains queued SFX IDs for co-op Client broadcast
    std::vector<std::uint8_t> drainNetEvents() {
        std::vector<std::uint8_t> out;
        out.swap(netEvents_);
        return out;
    }

    void play(Sfx id, float volume = 55.f, float pitch = 1.f, bool sendToNet = true) {
        const auto idx = static_cast<std::size_t>(id);
        if (sendToNet && netEvents_.size() < 8) {
            netEvents_.push_back(static_cast<std::uint8_t>(idx));
        }
        if (muted_) return;
        if (idx >= buffers_.size()) return;

        // Reuse a stopped sound slot when available
        for (auto& s : pool_) {
            if (s->getStatus() == sf::Sound::Status::Stopped) {
                s->setBuffer(buffers_[idx]);
                s->setVolume(volume);
                s->setPitch(pitch);
                s->play();
                return;
            }
        }
        if (pool_.size() < 24) {
            auto s = std::make_unique<sf::Sound>(buffers_[idx]);
            s->setVolume(volume);
            s->setPitch(pitch);
            s->play();
            pool_.push_back(std::move(s));
        }
    }

private:
    static constexpr unsigned int RATE = 44100;
    std::vector<sf::SoundBuffer> buffers_;
    std::vector<std::unique_ptr<sf::Sound>> pool_;
    std::vector<std::uint8_t> netEvents_;
    bool muted_ = false;
    std::mt19937 rng_{1337u};

    float noise() {
        std::uniform_real_distribution<float> d(-1.f, 1.f);
        return d(rng_);
    }

    void make(Sfx id, float durationSec, auto&& fn) {
        const std::size_t count = static_cast<std::size_t>(durationSec * static_cast<float>(RATE));
        std::vector<std::int16_t> samples(count);
        for (std::size_t i = 0; i < count; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(RATE);
            const float u = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1) : 1.f;
            const float v = std::clamp(fn(t, u), -1.f, 1.f);
            samples[i] = static_cast<std::int16_t>(v * 26000.f);
        }
        const std::vector<sf::SoundChannel> mono{sf::SoundChannel::Mono};
        (void)buffers_[static_cast<std::size_t>(id)].loadFromSamples(
            samples.data(), samples.size(), 1, RATE, mono);
    }

    void synthesizeAll() {
        const float tau = 6.283185307f;

        make(Sfx::Swing, 0.11f, [&](float, float u) {
            const float env = std::sin(u * 3.14159f) * (1.f - u * 0.4f);
            return (noise() * 0.65f + std::sin(u * 26.f) * 0.2f) * env * 0.55f;
        });

        make(Sfx::Hit, 0.12f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.2f);
            const float freq = 180.f - 110.f * u;
            return (std::sin(tau * freq * t) * 0.7f + noise() * 0.45f) * env * 0.85f;
        });

        make(Sfx::Crit, 0.20f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.6f);
            const float f = u < 0.35f ? 520.f : 780.f;
            return (std::sin(tau * f * t) * 0.65f + std::sin(tau * f * 1.5f * t) * 0.25f + noise() * 0.2f) * env * 0.8f;
        });

        make(Sfx::Kill, 0.22f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.7f);
            const float f = 260.f * std::pow(0.28f, u);
            return (std::copysign(0.45f, std::sin(tau * f * t)) + noise() * 0.35f) * env * 0.7f;
        });

        make(Sfx::Dash, 0.14f, [&](float t, float u) {
            const float env = std::sin(u * 3.14159f);
            return (noise() * 0.45f + std::sin(tau * (220.f + 260.f * u) * t) * 0.18f) * env * 0.5f;
        });

        make(Sfx::Hurt, 0.22f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.5f);
            const float f = 140.f - 85.f * u;
            return (std::copysign(0.6f, std::sin(tau * f * t)) + noise() * 0.35f) * env * 0.8f;
        });

        make(Sfx::Coin, 0.16f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.8f);
            const float f = u < 0.35f ? 987.77f : 1318.51f;
            return std::sin(tau * f * t) * env * 0.55f;
        });

        make(Sfx::Xp, 0.09f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.f);
            return std::sin(tau * (620.f + 380.f * u) * t) * env * 0.3f;
        });

        make(Sfx::Potion, 0.32f, [&](float t, float u) {
            const float env = std::sin(u * 3.14159f);
            const float f = 320.f + 260.f * u + std::sin(tau * 18.f * t) * 35.f;
            return std::sin(tau * f * t) * env * 0.55f;
        });

        make(Sfx::Key, 0.42f, [&](float t, float u) {
            const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f};
            const int idx = std::min(3, static_cast<int>(u * 4.f));
            const float local = (u * 4.f) - static_cast<float>(idx);
            const float env = std::pow(1.f - local, 1.5f) * (1.f - u * 0.25f);
            return (std::sin(tau * notes[idx] * t) * 0.7f + std::sin(tau * notes[idx] * 2.f * t) * 0.2f) * env * 0.65f;
        });

        make(Sfx::Crate, 0.16f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.f);
            return (noise() * 0.75f + std::sin(tau * 110.f * t) * 0.4f) * env * 0.7f;
        });

        make(Sfx::Chest, 0.45f, [&](float t, float u) {
            const float notes[] = {440.f, 554.37f, 659.25f, 880.f};
            const int idx = std::min(3, static_cast<int>(u * 4.f));
            const float env = std::pow(1.f - u, 0.9f);
            return (std::sin(tau * notes[idx] * t) * 0.65f + std::copysign(0.15f, std::sin(tau * notes[idx] * 0.5f * t))) * env * 0.6f;
        });

        make(Sfx::LevelUp, 0.55f, [&](float t, float u) {
            const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f, 1318.51f};
            const int idx = std::min(4, static_cast<int>(u * 5.f));
            const float env = std::pow(1.f - u, 0.75f);
            return (std::sin(tau * notes[idx] * t) * 0.6f + std::sin(tau * notes[idx] * 2.f * t) * 0.25f) * env * 0.6f;
        });

        make(Sfx::Fireball, 0.18f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.8f);
            return (noise() * 0.5f + std::sin(tau * (380.f - 220.f * u) * t) * 0.4f) * env * 0.45f;
        });

        make(Sfx::Stairs, 0.45f, [&](float t, float u) {
            const float env = std::sin(u * 3.14159f);
            const float f = 220.f * std::pow(2.f, u * 1.1f);
            return (std::sin(tau * f * t) * 0.5f + std::sin(tau * f * 1.5f * t) * 0.3f) * env * 0.6f;
        });

        make(Sfx::BossRoar, 0.65f, [&](float t, float u) {
            const float env = std::sin(std::min(1.f, u * 5.f) * 1.57f) * std::pow(1.f - u, 1.1f);
            const float f = 92.f - 36.f * u + std::sin(tau * 14.f * t) * 9.f;
            return (std::copysign(0.55f, std::sin(tau * f * t)) + noise() * 0.35f) * env * 0.85f;
        });

        make(Sfx::Nova, 0.42f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.3f);
            const float f = 240.f * std::pow(0.24f, u) + std::sin(tau * 22.f * t) * 18.f;
            return (std::sin(tau * f * t) * 0.65f + noise() * 0.55f) * env * 0.9f;
        });

        make(Sfx::Shrine, 0.58f, [&](float t, float u) {
            const float notes[] = {523.25f, 659.25f, 783.99f, 987.77f, 1318.51f};
            const int idx = std::min(4, static_cast<int>(u * 5.f));
            const float env = std::sin(u * 3.14159f) * 0.9f;
            return (std::sin(tau * notes[idx] * t) * 0.55f + std::sin(tau * notes[idx] * 2.f * t) * 0.25f) * env * 0.62f;
        });

        make(Sfx::Alert, 0.12f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.7f);
            const float f = u < 0.4f ? 640.f : 880.f;
            return std::sin(tau * f * t) * env * 0.34f;
        });

        make(Sfx::SilentShot, 0.09f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.4f);
            const float f = 420.f - 280.f * u;
            return (noise() * 0.55f + std::sin(tau * f * t) * 0.42f) * env * 0.52f;
        });

        make(Sfx::TorchOut, 0.24f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.4f);
            return (noise() * 0.7f + std::sin(tau * (980.f - 620.f * u) * t) * 0.12f) * env * 0.45f;
        });

        make(Sfx::Backstab, 0.24f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.5f);
            const float f = u < 0.25f ? 140.f : 920.f * (1.f - u * 0.35f);
            return (std::sin(tau * f * t) * 0.65f + noise() * 0.35f) * env * 0.85f;
        });

        make(Sfx::Suspicious, 0.16f, [&](float t, float u) {
            const float env = std::sin(u * 3.14159f);
            const float f = 310.f + 190.f * u;
            return std::sin(tau * f * t) * env * 0.30f;
        });

        make(Sfx::Ammo, 0.11f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.1f);
            const float f = u < 0.45f ? 780.f : 1120.f;
            return (std::sin(tau * f * t) * 0.5f + std::copysign(0.18f, std::sin(tau * f * 2.f * t))) * env * 0.4f;
        });

        make(Sfx::EmptyClick, 0.06f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 3.0f);
            return (noise() * 0.65f + std::sin(tau * 1850.f * t) * 0.3f) * env * 0.45f;
        });

        make(Sfx::BodyHide, 0.22f, [&](float, float u) {
            const float env = std::sin(u * 3.14159f);
            return (noise() * 0.52f * (0.4f + 0.6f * (1.f - u))) * env * 0.48f;
        });

        make(Sfx::Deflect, 0.14f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.0f);
            return (std::sin(tau * 1420.f * t) * 0.55f + std::sin(tau * 2180.f * t) * 0.35f + noise() * 0.25f) * env * 0.58f;
        });

        make(Sfx::AlarmBell, 0.85f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.4f);
            return (std::sin(tau * 220.f * t) * 0.55f +
                    std::sin(tau * 330.f * t) * 0.28f +
                    std::sin(tau * 587.f * t) * 0.22f) * env * 0.72f;
        });

        make(Sfx::Buy, 0.26f, [&](float t, float u) {
            const float f = u < 0.45f ? 783.99f : 1174.66f;
            const float env = std::pow(1.f - u, 1.4f);
            return std::sin(tau * f * t) * env * 0.55f;
        });

        make(Sfx::Swap, 0.08f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 2.2f);
            return (noise() * 0.45f + std::sin(tau * (520.f + 340.f * u) * t) * 0.35f) * env * 0.38f;
        });

        make(Sfx::Shotgun, 0.28f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.8f);
            return (noise() * 0.85f + std::sin(tau * (110.f - 70.f * u) * t) * 0.6f) * env * 0.92f;
        });

        make(Sfx::BombThrow, 0.14f, [&](float t, float u) {
            const float env = std::sin(u * 3.14159f);
            return (noise() * 0.35f + std::sin(tau * (190.f + 220.f * u) * t) * 0.28f) * env * 0.45f;
        });

        make(Sfx::BombTick, 0.06f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.6f);
            return std::sin(tau * 1580.f * t) * env * 0.42f;
        });

        make(Sfx::BombBlast, 0.56f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.25f);
            const float boom = std::sin(tau * (120.f * std::pow(0.22f, u)) * t) * 0.78f;
            return (boom + noise() * 0.72f) * env * 0.95f;
        });

        make(Sfx::AlarmOff, 0.28f, [&](float t, float u) {
            const float env = std::pow(1.f - u, 1.3f);
            const float f = u < 0.5f ? 740.f : 440.f;
            return std::sin(tau * f * t) * env * 0.5f;
        });
    }
};

} // namespace ec
