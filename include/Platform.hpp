#pragma once

#include "Types.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>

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
    bool reload = false;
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
    Reload,
    Count
};

struct TouchButtonDef {
    TouchBtn id;
    const char* label;
    sf::Vector2f center; // UI coords (WIN_W x WIN_H)
    float radius;
    sf::Color color;
};

// PUBG-style customizable floating twin-stick controls:
// - Drag & save ANY button or stick position to match your hand placement!
// - Adjustable Aim+Fire circle radius (64..140 px)!
// - Pull right stick past 55% to auto-fire!
class TouchControls {
public:
    static bool enabled() {
#if defined(__ANDROID__) || defined(HM_TOUCH_PREVIEW)
        return true;
#else
        return false;
#endif
    }

    TouchControls() {
        resetLayout();
        loadLayout();
    }

    static std::array<TouchButtonDef, static_cast<std::size_t>(TouchBtn::Count)> defaultButtons() {
        return {{
            {TouchBtn::Knife,    "KNIFE", {1206.f, 578.f}, 36.f, {92, 248, 224}},
            {TouchBtn::Bomb,     "BOMB",  {1206.f, 488.f}, 33.f, {255, 128, 68}},
            {TouchBtn::Interact, "USE/E", {1126.f, 408.f}, 36.f, {126, 255, 198}},
            {TouchBtn::Dash,     "DASH",  {918.f,  646.f}, 34.f, {118, 218, 255}},
            {TouchBtn::Sneak,    "SNEAK", {238.f,  638.f}, 34.f, {82, 246, 178}},
            {TouchBtn::Potion,   "HEAL",  {1008.f, 646.f}, 32.f, {255, 108, 138}},
            {TouchBtn::SwapGun,  "GUN",   {1206.f, 398.f}, 31.f, {196, 178, 255}},
            {TouchBtn::Shop,     "SHOP",  {1206.f, 316.f}, 30.f, {255, 224, 96}},
            {TouchBtn::Reload,   "RLD",   {1118.f, 326.f}, 31.f, {255, 196, 86}}
        }};
    }

    // Current user-customized buttons (compatible with tests & gameplay)
    const std::array<TouchButtonDef, static_cast<std::size_t>(TouchBtn::Count)>& getButtons() const {
        return buttons_;
    }

    static std::array<TouchButtonDef, static_cast<std::size_t>(TouchBtn::Count)> buttons() {
        return defaultButtons();
    }

    void resetLayout() {
        buttons_ = defaultButtons();
        moveRestPos_ = {140.f, 556.f};
        aimRestPos_ = {1032.f, 520.f};
        aimRadius_ = 94.f;
    }

    float aimRadius() const { return aimRadius_; }
    void setAimRadius(float r) { aimRadius_ = std::clamp(r, 64.f, 140.f); }

    bool saveLayout(const char* path = "hud_layout.cfg") const {
        std::ofstream f(path);
        if (!f) return false;
        f << aimRadius_ << " " << moveRestPos_.x << " " << moveRestPos_.y << " "
          << aimRestPos_.x << " " << aimRestPos_.y << "\n";
        for (const auto& b : buttons_) {
            f << b.center.x << " " << b.center.y << "\n";
        }
        return true;
    }

    bool loadLayout(const char* path = "hud_layout.cfg") {
        std::ifstream f(path);
        if (!f) return false;
        float r = 94.f, mx = 140.f, my = 556.f, ax = 1032.f, ay = 520.f;
        if (!(f >> r >> mx >> my >> ax >> ay)) return false;
        setAimRadius(r);
        moveRestPos_ = {std::clamp(mx, 70.f, WIN_W - 70.f), std::clamp(my, 70.f, WIN_H - 70.f)};
        aimRestPos_ = {std::clamp(ax, 120.f, WIN_W - 120.f), std::clamp(ay, 120.f, WIN_H - 120.f)};
        for (auto& b : buttons_) {
            float bx = b.center.x, by = b.center.y;
            if (f >> bx >> by) {
                b.center = {std::clamp(bx, 40.f, WIN_W - 40.f), std::clamp(by, 40.f, WIN_H - 40.f)};
            }
        }
        return true;
    }

    void reset() {
        moveFinger_ = -1;
        aimFinger_ = -1;
        editItem_ = -1;
        moveStick_ = {0.f, 0.f};
        aimStick_ = {0.f, 0.f};
        aimFire_ = false;
        sneakToggle_ = false;
    }

    // ---- Layout Editor dragging (items 0..7=buttons, 8=MoveStick, 9=AimStick) ----
    bool beginEditDrag(const sf::Vector2f& uiPos) {
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            if (distSq(uiPos, buttons_[i].center) <= (buttons_[i].radius + 8.f) * (buttons_[i].radius + 8.f)) {
                editItem_ = static_cast<int>(i);
                return true;
            }
        }
        if (distSq(uiPos, moveRestPos_) <= 72.f * 72.f) { editItem_ = 100; return true; }
        if (distSq(uiPos, aimRestPos_) <= (aimRadius_ + 8.f) * (aimRadius_ + 8.f)) { editItem_ = 101; return true; }
        return false;
    }

    void moveEditDrag(const sf::Vector2f& uiPos) {
        if (editItem_ < 0) return;
        const sf::Vector2f clamped{std::clamp(uiPos.x, 42.f, WIN_W - 42.f), std::clamp(uiPos.y, 92.f, WIN_H - 42.f)};
        if (editItem_ < static_cast<int>(buttons_.size())) buttons_[static_cast<std::size_t>(editItem_)].center = clamped;
        else if (editItem_ == 100) moveRestPos_ = clamped;
        else if (editItem_ == 101) aimRestPos_ = clamped;
    }

    void endEditDrag() { editItem_ = -1; }

    // ---- Gameplay Multi-Touch Handling ----
    bool handleTouchBegin(unsigned int finger, const sf::Vector2f& uiPos, InputState& out) {
        for (const auto& b : buttons_) {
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
                    case TouchBtn::Reload:   out.reload = true; break;
                    default: break;
                }
                return true;
            }
        }

        if (uiPos.x < WIN_W * 0.48f && moveFinger_ < 0) {
            moveFinger_ = static_cast<int>(finger);
            moveOrigin_ = uiPos;
            moveStick_ = {0.f, 0.f};
            return true;
        }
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
            const float maxR = aimRadius_ + 2.f;
            const float d = length(delta);
            if (d < 6.f) {
                aimStick_ = {0.f, 0.f};
                aimFire_ = false;
            } else {
                const float mag = std::min(1.f, d / maxR);
                aimStick_ = (delta / d) * mag;
                aimDir_ = delta / d;
                hasAim_ = true;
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

    void draw(sf::RenderWindow& window, const sf::Font* font, bool editMode = false) const {
        const sf::Vector2f mBase = (!editMode && moveFinger_ >= 0) ? moveOrigin_ : moveRestPos_;
        const sf::Vector2f mKnob = mBase + moveStick_ * 46.f;
        drawStick(window, mBase, mKnob, {118, 242, 255}, "MOVE", font, false, 64.f);

        const sf::Vector2f aBase = (!editMode && aimFinger_ >= 0) ? aimOrigin_ : aimRestPos_;
        const sf::Vector2f aKnob = aBase + aimStick_ * (aimRadius_ * 0.76f);
        const sf::Color aCol = aimFire_ ? sf::Color{255, 118, 68} : sf::Color{255, 224, 112};
        drawStick(window, aBase, aKnob, aCol, aimFire_ ? "FIRE!" : "AIM", font, true, aimRadius_);

        for (const auto& b : buttons_) {
            const bool active = (b.id == TouchBtn::Sneak && sneakToggle_);
            sf::CircleShape c(b.radius);
            c.setOrigin({b.radius, b.radius});
            c.setPosition(b.center);
            c.setFillColor(active
                ? sf::Color{b.color.r, b.color.g, b.color.b, 155}
                : sf::Color{18, 20, 30, static_cast<std::uint8_t>(editMode ? 180 : 128)});
            c.setOutlineThickness(editMode ? 3.f : 2.2f);
            c.setOutlineColor({b.color.r, b.color.g, b.color.b, static_cast<std::uint8_t>(editMode ? 255 : 195)});
            window.draw(c);

            if (font) {
                sf::Text txt(*font, b.label, 11);
                txt.setFillColor({255, 252, 246, 235});
                const auto lb = txt.getLocalBounds();
                txt.setOrigin({lb.position.x + lb.size.x * 0.5f, lb.position.y + lb.size.y * 0.5f});
                txt.setPosition(b.center);
                window.draw(txt);
            }
        }
    }

private:
    std::array<TouchButtonDef, static_cast<std::size_t>(TouchBtn::Count)> buttons_{};
    sf::Vector2f moveRestPos_{140.f, 556.f};
    sf::Vector2f aimRestPos_{1032.f, 520.f};
    float aimRadius_ = 94.f;
    int moveFinger_ = -1;
    int aimFinger_ = -1;
    int editItem_ = -1;
    sf::Vector2f moveOrigin_{140.f, 556.f};
    sf::Vector2f aimOrigin_{1032.f, 520.f};
    sf::Vector2f moveStick_{0.f, 0.f};
    sf::Vector2f aimStick_{0.f, 0.f};
    sf::Vector2f aimDir_{1.f, 0.f};
    bool hasAim_ = false;
    bool aimFire_ = false;
    bool sneakToggle_ = false;

    static void drawStick(sf::RenderWindow& window, const sf::Vector2f& base,
                          const sf::Vector2f& knob, sf::Color col,
                          const char* label, const sf::Font* font, bool showFireRing, float outerR) {
        const float thumbR = showFireRing ? std::max(22.f, outerR * 0.29f) : 22.f;

        sf::CircleShape outer(outerR);
        outer.setOrigin({outerR, outerR});
        outer.setPosition(base);
        outer.setFillColor({18, 20, 32, 82});
        outer.setOutlineThickness(showFireRing ? 2.5f : 2.f);
        outer.setOutlineColor({col.r, col.g, col.b, 130});
        window.draw(outer);

        if (showFireRing) {
            const float fireR = outerR * 0.55f;
            sf::CircleShape fireZone(fireR);
            fireZone.setOrigin({fireR, fireR});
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
