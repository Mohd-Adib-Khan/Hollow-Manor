#pragma once

#include "Types.hpp"
#include <SFML/Graphics.hpp>
#include <array>
#include <cmath>
#include <cstdint>

namespace ec {

// Platform-neutral input frame fed into Game logic (desktop, Android, and remote Co-Op P2!)
struct InputState {
    sf::Vector2f move{0.f, 0.f};
    sf::Vector2f aimDir{1.f, 0.f};
    bool hasAim = false;
    bool sneaking = false;
    bool fire = false;
    bool knife = false;
    bool bomb = false;
    bool dash = false;
    bool interact = false;
    bool potion = false;
    bool swapGun = false;
    bool shop = false;
};

enum class TouchBtn : std::uint8_t {
    Knife,
    Bomb,
    Interact,
    Dash,
    Sneak,
    Potion,
    SwapGun,
    Shop,
    Count
};

struct TouchButtonDef {
    TouchBtn id;
    const char* label;
    sf::Vector2f center; // UI coords (WIN_W x WIN_H)
    float radius;
    sf::Color color;
};

// Mini Militia–style floating twin-stick controls:
// - Left half drag  = Move joystick
// - Right half drag = Aim 360°; pull past 55% radius to FIRE!
// - Compact outer arc of tactical buttons
class TouchControls {
public:
    static bool enabled() {
#if defined(__ANDROID__) || defined(HM_TOUCH_PREVIEW)
        return true;
#else
        return false;
#endif
    }

    static std::array<TouchButtonDef, static_cast<std::size_t>(TouchBtn::Count)> buttons() {
        return {{
            {TouchBtn::Knife,    "KNIFE", {1206.f, 578.f}, 36.f, {92, 248, 224}},
            {TouchBtn::Bomb,     "BOMB",  {1206.f, 488.f}, 33.f, {255, 128, 68}},
            {TouchBtn::Interact, "USE/E", {1126.f, 408.f}, 36.f, {126, 255, 198}},
            {TouchBtn::Dash,     "DASH",  {918.f,  646.f}, 34.f, {118, 218, 255}},
            {TouchBtn::Sneak,    "SNEAK", {238.f,  638.f}, 34.f, {82, 246, 178}},
            {TouchBtn::Potion,   "HEAL",  {1008.f, 646.f}, 32.f, {255, 108, 138}},
            {TouchBtn::SwapGun,  "GUN",   {1206.f, 398.f}, 31.f, {196, 178, 255}},
            {TouchBtn::Shop,     "SHOP",  {1206.f, 316.f}, 30.f, {255, 224, 96}}
        }};
    }

    void reset() {
        moveFinger_ = -1;
        aimFinger_ = -1;
        moveStick_ = {0.f, 0.f};
        aimStick_ = {0.f, 0.f};
        aimFire_ = false;
        sneakToggle_ = false;
    }

    bool handleTouchBegin(unsigned int finger, const sf::Vector2f& uiPos, InputState& out) {
        const auto btns = buttons();
        for (const auto& b : btns) {
            if (distSq(uiPos, b.center) <= (b.radius + 6.f) * (b.radius + 6.f)) {
                switch (b.id) {
                    case TouchBtn::Knife:    out.knife = true; break;
                    case TouchBtn::Bomb:     out.bomb = true; break;
                    case TouchBtn::Interact: out.interact = true; break;
                    case TouchBtn::Dash:     out.dash = true; break;
                    case TouchBtn::Sneak:    sneakToggle_ = !sneakToggle_; break;
                    case TouchBtn::Potion:   out.potion = true; break;
                    case TouchBtn::SwapGun:  out.swapGun = true; break;
                    case TouchBtn::Shop:     out.shop = true; break;
                    default: break;
                }
                return true;
            }
        }

        // Left half of screen -> floating Move Joystick
        if (uiPos.x < WIN_W * 0.48f && moveFinger_ < 0) {
            moveFinger_ = static_cast<int>(finger);
            moveOrigin_ = uiPos;
            moveStick_ = {0.f, 0.f};
            return true;
        }

        // Right half of screen -> Mini Militia floating Aim + Fire stick!
        if (uiPos.x >= WIN_W * 0.48f && uiPos.y > 170.f && aimFinger_ < 0) {
            aimFinger_ = static_cast<int>(finger);
            aimOrigin_ = uiPos;
            aimStick_ = {0.f, 0.f};
            aimFire_ = false;
            return true;
        }
        return false;
    }

    void handleTouchMove(unsigned int finger, const sf::Vector2f& uiPos) {
        if (static_cast<int>(finger) == moveFinger_) {
            const sf::Vector2f delta = uiPos - moveOrigin_;
            const float maxR = 64.f;
            const float d = length(delta);
            moveStick_ = (d < 6.f) ? sf::Vector2f{0.f, 0.f} : (delta / d) * std::min(1.f, d / maxR);
        } else if (static_cast<int>(finger) == aimFinger_) {
            const sf::Vector2f delta = uiPos - aimOrigin_;
            const float maxR = 96.f;
            const float d = length(delta);
            if (d < 6.f) {
                aimStick_ = {0.f, 0.f};
                aimFire_ = false;
            } else {
                const float mag = std::min(1.f, d / maxR);
                aimStick_ = (delta / d) * mag;
                aimDir_ = delta / d;
                hasAim_ = true;
                // Mini Militia feel: pull past 55% of stick to pull the trigger!
                aimFire_ = (mag >= 0.55f);
            }
        }
    }

    void handleTouchEnd(unsigned int finger) {
        if (static_cast<int>(finger) == moveFinger_) {
            moveFinger_ = -1;
            moveStick_ = {0.f, 0.f};
        } else if (static_cast<int>(finger) == aimFinger_) {
            aimFinger_ = -1;
            aimStick_ = {0.f, 0.f};
            aimFire_ = false;
        }
    }

    sf::Vector2f moveVector() const { return moveStick_; }
    bool hasAim() const { return hasAim_; }
    sf::Vector2f aimVector() const { return aimDir_; }
    bool wantsFire() const { return aimFire_; }
    bool isSneaking() const { return sneakToggle_; }

    void draw(sf::RenderWindow& window, const sf::Font* font) const {
        // Left Move Stick
        const sf::Vector2f mBase = (moveFinger_ >= 0) ? moveOrigin_ : sf::Vector2f{140.f, 556.f};
        const sf::Vector2f mKnob = mBase + moveStick_ * 46.f;
        drawStick(window, mBase, mKnob, {118, 242, 255}, "MOVE", font, false);

        // Right Aim + Fire Stick (larger Mini Militia circle, glows amber/red when firing!)
        const sf::Vector2f aBase = (aimFinger_ >= 0) ? aimOrigin_ : sf::Vector2f{1032.f, 520.f};
        const sf::Vector2f aKnob = aBase + aimStick_ * 72.f;
        const sf::Color aCol = aimFire_ ? sf::Color{255, 118, 68} : sf::Color{255, 224, 112};
        drawStick(window, aBase, aKnob, aCol, aimFire_ ? "FIRE!" : "AIM", font, true);

        // Outer tactical action buttons
        const auto btns = buttons();
        for (const auto& b : btns) {
            const bool active = (b.id == TouchBtn::Sneak && sneakToggle_);
            sf::CircleShape c(b.radius);
            c.setOrigin({b.radius, b.radius});
            c.setPosition(b.center);
            c.setFillColor(active
                ? sf::Color{b.color.r, b.color.g, b.color.b, 155}
                : sf::Color{18, 20, 30, 128});
            c.setOutlineThickness(2.2f);
            c.setOutlineColor({b.color.r, b.color.g, b.color.b, 195});
            window.draw(c);

            if (font) {
                sf::Text txt(*font, b.label, 11);
                txt.setFillColor({255, 252, 246, 230});
                const auto lb = txt.getLocalBounds();
                txt.setOrigin({lb.position.x + lb.size.x * 0.5f, lb.position.y + lb.size.y * 0.5f});
                txt.setPosition(b.center);
                window.draw(txt);
            }
        }
    }

private:
    int moveFinger_ = -1;
    int aimFinger_ = -1;
    sf::Vector2f moveOrigin_{140.f, 556.f};
    sf::Vector2f aimOrigin_{1054.f, 526.f};
    sf::Vector2f moveStick_{0.f, 0.f};
    sf::Vector2f aimStick_{0.f, 0.f};
    sf::Vector2f aimDir_{1.f, 0.f};
    bool hasAim_ = false;
    bool aimFire_ = false;
    bool sneakToggle_ = false;

    static void drawStick(sf::RenderWindow& window, const sf::Vector2f& base,
                          const sf::Vector2f& knob, sf::Color col,
                          const char* label, const sf::Font* font, bool showFireRing) {
        const float outerR = showFireRing ? 94.f : 64.f;
        const float thumbR = showFireRing ? 28.f : 22.f;

        sf::CircleShape outer(outerR);
        outer.setOrigin({outerR, outerR});
        outer.setPosition(base);
        outer.setFillColor({18, 20, 32, 82});
        outer.setOutlineThickness(showFireRing ? 2.5f : 2.f);
        outer.setOutlineColor({col.r, col.g, col.b, 130});
        window.draw(outer);

        if (showFireRing) {
            sf::CircleShape fireZone(52.f);
            fireZone.setOrigin({52.f, 52.f});
            fireZone.setPosition(base);
            fireZone.setFillColor(sf::Color::Transparent);
            fireZone.setOutlineThickness(1.5f);
            fireZone.setOutlineColor({255, 138, 68, 105});
            window.draw(fireZone);
        }

        sf::CircleShape thumb(thumbR);
        thumb.setOrigin({thumbR, thumbR});
        thumb.setPosition(knob);
        thumb.setFillColor({col.r, col.g, col.b, 135});
        thumb.setOutlineThickness(2.f);
        thumb.setOutlineColor({255, 252, 245, 175});
        window.draw(thumb);

        if (font) {
            sf::Text t(*font, label, 11);
            t.setFillColor({255, 250, 242, 185});
            const auto b = t.getLocalBounds();
            t.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
            t.setPosition(base + sf::Vector2f{0.f, outerR + 13.f});
            window.draw(t);
        }
    }
};

} // namespace ec
