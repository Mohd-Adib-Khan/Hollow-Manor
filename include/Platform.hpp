#pragma once

#include "Types.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#if defined(__ANDROID__)
#include <SFML/System/NativeActivity.hpp>
#include <android/native_activity.h>
#endif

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
            {TouchBtn::Knife,    "SWORD", {1206.f, 578.f}, 36.f, {92, 248, 224}},
            {TouchBtn::Bomb,     "BOMB",  {1206.f, 488.f}, 33.f, {255, 128, 68}},
            {TouchBtn::Interact, "USE/E", {1126.f, 408.f}, 36.f, {126, 255, 198}},
            {TouchBtn::Dash,     "DASH",  {918.f,  646.f}, 34.f, {118, 218, 255}},
            {TouchBtn::Sneak,    "SNEAK", {238.f,  638.f}, 34.f, {82, 246, 178}},
            {TouchBtn::Potion,   "HEAL",  {1008.f, 646.f}, 32.f, {255, 108, 138}},
            {TouchBtn::SwapGun,  "BOW+",  {1206.f, 398.f}, 31.f, {196, 178, 255}},
            {TouchBtn::Shop,     "SHOP",  {1206.f, 316.f}, 30.f, {255, 224, 96}},
            {TouchBtn::Reload,   "SWD+",  {1118.f, 326.f}, 31.f, {118, 242, 255}}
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

    static std::string storagePath(const char* filename) {
#if defined(__ANDROID__)
        ANativeActivity* act = sf::getNativeActivity();
        if (act && act->internalDataPath && act->internalDataPath[0] != '\0') {
            std::error_code ec;
            std::filesystem::create_directories(act->internalDataPath, ec);
            return std::string(act->internalDataPath) + "/" + filename;
        }
        std::error_code ec;
        std::filesystem::create_directories("/data/user/0/com.projectzero.hollowmanor/files", ec);
        return std::string("/data/user/0/com.projectzero.hollowmanor/files/") + filename;
#else
        return std::string(filename);
#endif
    }

    bool saveLayout(const char* path = "hud_layout.cfg") const {
        const std::string resolved = (std::string(path) == "hud_layout.cfg") ? storagePath(path) : std::string(path);
        std::ofstream f(resolved, std::ios::trunc);
        if (!f) return false;
        f << aimRadius_ << " " << moveRestPos_.x << " " << moveRestPos_.y << " "
          << aimRestPos_.x << " " << aimRestPos_.y << "\n";
        for (const auto& b : buttons_) {
            f << b.center.x << " " << b.center.y << "\n";
        }
        return f.good();
    }

    bool loadLayout(const char* path = "hud_layout.cfg") {
        const std::string resolved = (std::string(path) == "hud_layout.cfg") ? storagePath(path) : std::string(path);
        std::ifstream f(resolved);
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
            // Soft outer halo + sleek translucent dark button disc
            sf::CircleShape c(b.radius);
            c.setOrigin({b.radius, b.radius});
            c.setPosition(b.center);
            c.setFillColor(active
                ? sf::Color{b.color.r, b.color.g, b.color.b, 148}
                : sf::Color{14, 16, 26, static_cast<std::uint8_t>(editMode ? 190 : 138)});
            c.setOutlineThickness(editMode ? 3.f : 2.3f);
            c.setOutlineColor({b.color.r, b.color.g, b.color.b, static_cast<std::uint8_t>(editMode ? 255 : 210)});
            window.draw(c);

            // Subtle glossy top-inner ring highlight for AAA mobile polish
            sf::CircleShape inner(b.radius - 4.f);
            inner.setOrigin({b.radius - 4.f, b.radius - 4.f});
            inner.setPosition(b.center);
            inner.setFillColor(sf::Color::Transparent);
            inner.setOutlineThickness(1.f);
            inner.setOutlineColor({255, 255, 255, 36});
            window.draw(inner);

            // Crisp vector icon inside every button!
            drawButtonIcon(window, b.id, b.center, b.radius * 0.56f, active ? sf::Color{18, 22, 30} : sf::Color{246, 248, 255}, b.color);

            // Show tiny label only while customizing layout in Edit Mode
            if (editMode && font) {
                sf::Text txt(*font, b.label, 9);
                txt.setFillColor({255, 252, 246, 220});
                const auto lb = txt.getLocalBounds();
                txt.setOrigin({lb.position.x + lb.size.x * 0.5f, lb.position.y + lb.size.y * 0.5f});
                txt.setPosition(b.center + sf::Vector2f{0.f, b.radius - 9.f});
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

    static void drawButtonIcon(sf::RenderWindow& window, TouchBtn id, const sf::Vector2f& p, float s,
                               sf::Color fg, sf::Color accent) {
        auto bar = [&](const sf::Vector2f& pos, const sf::Vector2f& sz, float deg, sf::Color col) {
            sf::RectangleShape r(sz);
            r.setOrigin(sz * 0.5f);
            r.setPosition(pos);
            r.setRotation(sf::degrees(deg));
            r.setFillColor(col);
            window.draw(r);
        };
        switch (id) {
            case TouchBtn::Knife: {
                // Angled gleaming broadsword icon
                bar(p + sf::Vector2f{s * 0.14f, -s * 0.14f}, {s * 1.15f, s * 0.24f}, -45.f, fg);
                sf::ConvexShape tip(3);
                tip.setPoint(0, {0.f, -s * 0.14f});
                tip.setPoint(1, {0.f, s * 0.14f});
                tip.setPoint(2, {s * 0.34f, 0.f});
                tip.setPosition(p + sf::Vector2f{s * 0.54f, -s * 0.54f});
                tip.setRotation(sf::degrees(-45.f));
                tip.setFillColor(fg);
                window.draw(tip);
                bar(p + sf::Vector2f{-s * 0.22f, s * 0.22f}, {s * 0.18f, s * 0.68f}, -45.f, accent);
                bar(p + sf::Vector2f{-s * 0.44f, s * 0.44f}, {s * 0.42f, s * 0.16f}, -45.f, {196, 152, 92});
                break;
            }
            case TouchBtn::Bomb: {
                // Round frag bomb with lit spark fuse
                sf::CircleShape body(s * 0.48f);
                body.setOrigin({s * 0.48f, s * 0.48f});
                body.setPosition(p + sf::Vector2f{-s * 0.05f, s * 0.14f});
                body.setFillColor({34, 36, 48});
                body.setOutlineThickness(2.f);
                body.setOutlineColor(fg);
                window.draw(body);
                bar(p + sf::Vector2f{s * 0.12f, -s * 0.28f}, {s * 0.28f, s * 0.18f}, -35.f, fg);
                bar(p + sf::Vector2f{s * 0.30f, -s * 0.44f}, {s * 0.34f, s * 0.11f}, -45.f, {218, 178, 92});
                sf::CircleShape spark(s * 0.22f);
                spark.setOrigin({s * 0.22f, s * 0.22f});
                spark.setPosition(p + sf::Vector2f{s * 0.48f, -s * 0.56f});
                spark.setFillColor({255, 224, 96});
                window.draw(spark);
                break;
            }
            case TouchBtn::Interact: {
                // Crisp open action hand / interact diamond + ring
                bar(p + sf::Vector2f{0.f, s * 0.18f}, {s * 0.58f, s * 0.52f}, 0.f, fg); // palm
                for (int i = -1; i <= 1; ++i) {
                    bar(p + sf::Vector2f{i * s * 0.22f, -s * 0.24f}, {s * 0.14f, s * 0.46f}, 0.f, fg);
                }
                bar(p + sf::Vector2f{-s * 0.38f, s * 0.10f}, {s * 0.14f, s * 0.36f}, -38.f, fg); // thumb
                sf::CircleShape dot(s * 0.12f);
                dot.setOrigin({s * 0.12f, s * 0.12f});
                dot.setPosition(p + sf::Vector2f{0.f, s * 0.18f});
                dot.setFillColor(accent);
                window.draw(dot);
                break;
            }
            case TouchBtn::Dash: {
                // Dynamic double forward speed chevrons
                for (int i = 0; i < 2; ++i) {
                    const float ox = (i == 0 ? -s * 0.26f : s * 0.18f);
                    sf::ConvexShape ch(4);
                    ch.setPoint(0, {s * 0.30f, 0.f});
                    ch.setPoint(1, {-s * 0.22f, -s * 0.42f});
                    ch.setPoint(2, {-s * 0.04f, 0.f});
                    ch.setPoint(3, {-s * 0.22f, s * 0.42f});
                    ch.setPosition(p + sf::Vector2f{ox, 0.f});
                    ch.setFillColor(i == 1 ? fg : accent);
                    window.draw(ch);
                }
                break;
            }
            case TouchBtn::Sneak: {
                // Iconic stealth hooded eye / cloak shadow icon
                sf::ConvexShape hood(3);
                hood.setPoint(0, {0.f, -s * 0.62f});
                hood.setPoint(1, {-s * 0.56f, s * 0.44f});
                hood.setPoint(2, {s * 0.56f, s * 0.44f});
                hood.setPosition(p);
                hood.setFillColor(fg);
                window.draw(hood);
                sf::CircleShape visor(s * 0.22f);
                visor.setScale({1.15f, 0.65f});
                visor.setOrigin({s * 0.22f, s * 0.22f});
                visor.setPosition(p + sf::Vector2f{0.f, -s * 0.04f});
                visor.setFillColor({18, 22, 32});
                window.draw(visor);
                bar(p + sf::Vector2f{-s * 0.10f, -s * 0.04f}, {s * 0.12f, s * 0.08f}, 0.f, accent);
                bar(p + sf::Vector2f{s * 0.10f, -s * 0.04f}, {s * 0.12f, s * 0.08f}, 0.f, accent);
                break;
            }
            case TouchBtn::Potion: {
                // Bold medical / healing cross icon inside subtle flask shape
                bar(p, {s * 0.88f, s * 0.28f}, 0.f, fg);
                bar(p, {s * 0.28f, s * 0.88f}, 0.f, fg);
                break;
            }
            case TouchBtn::SwapGun: {
                // Curved Bow + String + Arrow icon (swap Bow & Arrow class!)
                sf::VertexArray arc(sf::PrimitiveType::LineStrip, 9);
                for (int i = 0; i <= 8; ++i) {
                    const float a = -1.25f + (2.5f * i) / 8.f;
                    arc[static_cast<std::size_t>(i)] = {
                        p + sf::Vector2f{std::cos(a) * s * 0.56f - s * 0.20f, std::sin(a) * s * 0.62f},
                        fg
                    };
                }
                window.draw(arc);
                // Bowstring
                sf::VertexArray str(sf::PrimitiveType::Lines, 2);
                str[0] = {p + sf::Vector2f{-s * 0.02f, -s * 0.58f}, {225, 228, 240, 210}};
                str[1] = {p + sf::Vector2f{-s * 0.02f, s * 0.58f}, {225, 228, 240, 210}};
                window.draw(str);
                // Nocked arrow pointing right
                bar(p + sf::Vector2f{s * 0.16f, 0.f}, {s * 0.96f, s * 0.12f}, 0.f, accent);
                sf::ConvexShape tip(3);
                tip.setPoint(0, {0.f, -s * 0.18f});
                tip.setPoint(1, {0.f, s * 0.18f});
                tip.setPoint(2, {s * 0.28f, 0.f});
                tip.setPosition(p + sf::Vector2f{s * 0.56f, 0.f});
                tip.setFillColor(accent);
                window.draw(tip);
                break;
            }
            case TouchBtn::Shop: {
                // Gold coin bag / Armory medallion icon
                sf::CircleShape coin(s * 0.50f);
                coin.setOrigin({s * 0.50f, s * 0.50f});
                coin.setPosition(p);
                coin.setFillColor({255, 214, 72});
                coin.setOutlineThickness(2.f);
                coin.setOutlineColor({168, 118, 32});
                window.draw(coin);
                sf::CircleShape gem(s * 0.26f, 4);
                gem.setOrigin({s * 0.26f, s * 0.26f});
                gem.setPosition(p);
                gem.setFillColor({255, 248, 206});
                window.draw(gem);
                break;
            }
            case TouchBtn::Reload: {
                // Twin Sword-Swap icon (elemental blade + swap chevron!)
                bar(p + sf::Vector2f{-s * 0.16f, -s * 0.06f}, {s * 0.88f, s * 0.18f}, -55.f, fg);
                bar(p + sf::Vector2f{s * 0.18f, 0.06f * s}, {s * 0.88f, s * 0.18f}, -55.f, accent);
                // Small swap cycle arrow at bottom-right
                sf::ConvexShape sw(3);
                sw.setPoint(0, {0.f, -s * 0.16f});
                sw.setPoint(1, {0.f, s * 0.16f});
                sw.setPoint(2, {s * 0.24f, 0.f});
                sw.setPosition(p + sf::Vector2f{s * 0.36f, s * 0.36f});
                sw.setFillColor(accent);
                window.draw(sw);
                break;
            }
            default: break;
        }
    }

    static void drawStick(sf::RenderWindow& window, const sf::Vector2f& base,
                          const sf::Vector2f& knob, sf::Color col,
                          const char* /*label*/, const sf::Font* /*font*/, bool showFireRing, float outerR) {
        const float thumbR = showFireRing ? std::max(22.f, outerR * 0.29f) : 22.f;

        sf::CircleShape outer(outerR);
        outer.setOrigin({outerR, outerR});
        outer.setPosition(base);
        outer.setFillColor({14, 16, 26, 92});
        outer.setOutlineThickness(showFireRing ? 2.5f : 2.f);
        outer.setOutlineColor({col.r, col.g, col.b, 145});
        window.draw(outer);

        if (showFireRing) {
            const float fireR = outerR * 0.55f;
            sf::CircleShape fireZone(fireR);
            fireZone.setOrigin({fireR, fireR});
            fireZone.setPosition(base);
            fireZone.setFillColor(sf::Color::Transparent);
            fireZone.setOutlineThickness(1.5f);
            fireZone.setOutlineColor({255, 138, 68, 125});
            window.draw(fireZone);
            // Subtle crosshair ticks on Aim ring
            for (int i = 0; i < 4; ++i) {
                const float a = i * PI * 0.5f;
                sf::RectangleShape tick({8.f, 2.f});
                tick.setOrigin({4.f, 1.f});
                tick.setPosition(base + sf::Vector2f{std::cos(a) * (outerR - 7.f), std::sin(a) * (outerR - 7.f)});
                tick.setRotation(sf::degrees(a * (180.f / PI)));
                tick.setFillColor({col.r, col.g, col.b, 185});
                window.draw(tick);
            }
        } else {
            // 4 crisp directional arrows inside Move stick
            for (int i = 0; i < 4; ++i) {
                const float a = i * PI * 0.5f;
                sf::ConvexShape arr(3);
                arr.setPoint(0, {6.f, 0.f});
                arr.setPoint(1, {-4.f, -5.f});
                arr.setPoint(2, {-4.f, 5.f});
                arr.setPosition(base + sf::Vector2f{std::cos(a) * (outerR - 12.f), std::sin(a) * (outerR - 12.f)});
                arr.setRotation(sf::degrees(a * (180.f / PI)));
                arr.setFillColor({col.r, col.g, col.b, 165});
                window.draw(arr);
            }
        }

        sf::CircleShape thumb(thumbR);
        thumb.setOrigin({thumbR, thumbR});
        thumb.setPosition(knob);
        thumb.setFillColor({col.r, col.g, col.b, 145});
        thumb.setOutlineThickness(2.2f);
        thumb.setOutlineColor({255, 252, 245, 195});
        window.draw(thumb);

        // Center icon inside thumb (target dot for Aim stick!)
        if (showFireRing) {
            sf::CircleShape dot(4.5f);
            dot.setOrigin({4.5f, 4.5f});
            dot.setPosition(knob);
            dot.setFillColor({255, 252, 245, 235});
            window.draw(dot);
        }
    }
};

} // namespace ec
