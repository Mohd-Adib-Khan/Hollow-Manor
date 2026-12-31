#pragma once

#include "Types.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ec {

struct BiomeTiles {
    std::array<sf::Texture, 4> floor;
    sf::Texture wallFront;
    sf::Texture wallTop;
    sf::Texture pillar;
    sf::Texture stairsLocked;
    sf::Texture stairsOpen;
};

struct Assets {
    sf::Font font;
    bool hasFont = false;

    std::array<BiomeTiles, 4> biomeTiles;
    sf::Texture glowTex;
    sf::Texture playerTex;
    sf::Texture slimeTex;
    sf::Texture skeletonTex;
    sf::Texture impTex;
    sf::Texture bruteTex;
    sf::Texture wardenTex;
    sf::Texture crateTex;
    sf::Texture chestClosedTex;
    sf::Texture chestOpenTex;
    sf::Texture shrineTex;
    sf::Texture closetTex;
    sf::Texture alarmOffTex;
    sf::Texture alarmOnTex;
    sf::Texture bombTex;
    sf::Texture potionTex;
    sf::Texture coinTex;
    sf::Texture keyTex;
    sf::Texture swordTex;
    sf::Texture gunTex;
    std::array<sf::Texture, 4> gunTexSet;
    sf::Texture knifeTex;
    sf::Texture skullTex;
    sf::Texture bonesTex;
    sf::Texture ammoTex;
    sf::Image windowIcon;

    Assets() {
        loadFont();
        buildGlow();
        buildBiomeTiles();
        buildPlayer();
        buildSlime();
        buildSkeleton();
        buildImp();
        buildBrute();
        buildWarden();
        buildProps();
        buildWindowIcon();
    }

private:
    static sf::Color shade(sf::Color c, int delta) {
        return {
            static_cast<std::uint8_t>(std::clamp(static_cast<int>(c.r) + delta, 0, 255)),
            static_cast<std::uint8_t>(std::clamp(static_cast<int>(c.g) + delta, 0, 255)),
            static_cast<std::uint8_t>(std::clamp(static_cast<int>(c.b) + delta, 0, 255)),
            c.a
        };
    }

    static sf::Color blend(sf::Color a, sf::Color b, float t) {
        const float u = 1.f - std::clamp(t, 0.f, 1.f);
        const float v = std::clamp(t, 0.f, 1.f);
        return {
            static_cast<std::uint8_t>(a.r * u + b.r * v),
            static_cast<std::uint8_t>(a.g * u + b.g * v),
            static_cast<std::uint8_t>(a.b * u + b.b * v),
            255
        };
    }

    static int hash2(int x, int y, int seed) {
        const std::uint32_t ux = static_cast<std::uint32_t>(x);
        const std::uint32_t uy = static_cast<std::uint32_t>(y);
        const std::uint32_t us = static_cast<std::uint32_t>(seed);
        std::uint32_t h = ux * 374761393u + uy * 668265263u + us * 1442695041u;
        h = (h ^ (h >> 13u)) * 1274126177u;
        return static_cast<int>((h ^ (h >> 16u)) & 0xffu);
    }

    static void rect(sf::Image& img, int x, int y, int w, int h, sf::Color c) {
        const auto sz = img.getSize();
        for (int yy = y; yy < y + h; ++yy) {
            for (int xx = x; xx < x + w; ++xx) {
                if (xx >= 0 && yy >= 0 && xx < static_cast<int>(sz.x) && yy < static_cast<int>(sz.y)) {
                    img.setPixel({static_cast<unsigned>(xx), static_cast<unsigned>(yy)}, c);
                }
            }
        }
    }

    static void px(sf::Image& img, int x, int y, sf::Color c) {
        const auto sz = img.getSize();
        if (x >= 0 && y >= 0 && x < static_cast<int>(sz.x) && y < static_cast<int>(sz.y)) {
            img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, c);
        }
    }

    static void outline(sf::Image& img, sf::Color c = {14, 14, 20, 255}) {
        const auto sz = img.getSize();
        const int w = static_cast<int>(sz.x);
        const int h = static_cast<int>(sz.y);
        sf::Image copy = img;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (copy.getPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}).a > 0) continue;
                bool adj = false;
                for (int dy = -1; dy <= 1 && !adj; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (std::abs(dx) + std::abs(dy) != 1) continue;
                        const int nx = x + dx;
                        const int ny = y + dy;
                        if (nx >= 0 && ny >= 0 && nx < w && ny < h) {
                            if (copy.getPixel({static_cast<unsigned>(nx), static_cast<unsigned>(ny)}).a > 0) {
                                adj = true;
                                break;
                            }
                        }
                    }
                }
                if (adj) img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, c);
            }
        }
    }

    static void upload(sf::Texture& tex, const sf::Image& img, bool smooth = false) {
        (void)tex.loadFromImage(img);
        tex.setSmooth(smooth);
    }

    void loadFont() {
        const char* candidates[] = {
            "font.ttf",
            "/usr/share/fonts/truetype/ubuntu/UbuntuMono-B.ttf",
            "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf",
            "/usr/share/fonts/opentype/urw-base35/NimbusSans-Bold.otf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
        };
        for (const char* path : candidates) {
            if (font.openFromFile(path)) {
                hasFont = true;
                return;
            }
        }
    }

    void buildGlow() {
        constexpr unsigned S = 128;
        sf::Image img({S, S}, sf::Color::Transparent);
        const float half = static_cast<float>(S) * 0.5f;
        for (unsigned y = 0; y < S; ++y) {
            for (unsigned x = 0; x < S; ++x) {
                const float dx = (static_cast<float>(x) + 0.5f - half) / half;
                const float dy = (static_cast<float>(y) + 0.5f - half) / half;
                const float r = std::sqrt(dx * dx + dy * dy);
                if (r < 1.f) {
                    const float a = std::pow(1.f - r, 2.0f);
                    img.setPixel({x, y}, {255, 255, 255, static_cast<std::uint8_t>(a * 255.f)});
                }
            }
        }
        upload(glowTex, img, true);
    }

    void buildBiomeTiles() {
        for (int bi = 0; bi < 4; ++bi) {
            const BiomePalette b = getBiome(bi + 1);
            BiomeTiles& bt = biomeTiles[static_cast<std::size_t>(bi)];

            // 4 Haunted Mansion floor variants (aged hardwood planks / dusty slate)
            for (int v = 0; v < 4; ++v) {
                sf::Image img({32, 32}, b.floorA);
                const sf::Color seam = shade(b.floorA, -20);
                const sf::Color hi = shade(b.floorA, 10);
                const bool wood = (bi == 0 || bi == 1);

                for (int y = 0; y < 32; ++y) {
                    for (int x = 0; x < 32; ++x) {
                        const int n = (hash2(x, y, bi * 31 + v * 7) % 13) - 6;
                        const int grain = wood ? ((hash2(x / 4, y, bi * 13 + v) % 7) - 3) : 0;
                        img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)},
                                     shade((v % 2 == 0) ? b.floorA : b.floorB, n + grain));
                    }
                }

                if (wood) {
                    // Horizontal oak floorboards with nail heads & vertical joints
                    for (int py = 0; py < 32; py += 8) {
                        rect(img, 0, py, 32, 1, seam);
                        rect(img, 0, py + 1, 32, 1, hi);
                        const int jx = ((py / 8 + v) % 2 == 0) ? 14 : 24;
                        rect(img, jx, py, 1, 8, seam);
                        px(img, jx - 2, py + 2, seam);
                        px(img, jx - 2, py + 6, seam);
                        px(img, jx + 2, py + 2, seam);
                        px(img, jx + 2, py + 6, seam);
                    }
                } else {
                    // Gothic cellar / attic checkered marble & stone slabs
                    for (int y = 0; y < 32; ++y) {
                        for (int x = 0; x < 32; ++x) {
                            const bool alt = ((x / 16) + (y / 16)) % 2 == 1;
                            if (alt) {
                                const int n = (hash2(x, y, bi * 23 + v * 5) % 9) - 4;
                                img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, shade(b.floorB, n - 4));
                            }
                        }
                    }
                    rect(img, 0, 0, 32, 1, seam);
                    rect(img, 0, 16, 32, 1, seam);
                    rect(img, 0, 0, 1, 32, seam);
                    rect(img, 16, 0, 1, 32, seam);
                    rect(img, 1, 1, 14, 1, hi);
                    rect(img, 17, 17, 14, 1, hi);
                }

                // Haunted house dust/wear details
                if (v == 1) {
                    const sf::Color rug = blend(b.floorA, b.wallAccent, 0.35f);
                    px(img, 3, 3, rug); px(img, 4, 3, rug); px(img, 27, 28, rug);
                } else if (v == 2) {
                    const sf::Color cr = b.floorCrack;
                    px(img, 7, 10, cr); px(img, 8, 11, cr); px(img, 9, 11, cr);
                    px(img, 10, 12, cr); px(img, 22, 22, cr); px(img, 23, 23, cr);
                } else if (v == 3) {
                    // Tiny damp stain
                    rect(img, 10, 18, 4, 3, shade(b.floorA, -12));
                    px(img, 11, 21, shade(b.floorA, -10));
                }
                upload(bt.floor[static_cast<std::size_t>(v)], img);
            }

            // Wall Front (3/4 perspective masonry stone wall)
            {
                sf::Image img({32, 32}, b.wallFront);
                const sf::Color mortar = shade(b.wallFront, -26);
                const sf::Color hi = shade(b.wallFront, 18);
                const sf::Color topHi = shade(b.wallTop, 16);

                // Top cap edge (rows 0..6)
                for (int y = 0; y < 7; ++y) {
                    for (int x = 0; x < 32; ++x) {
                        const int n = (hash2(x, y, bi * 19 + 5) % 11) - 5;
                        img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, shade(b.wallTop, n));
                    }
                }
                rect(img, 0, 0, 32, 1, topHi);
                rect(img, 0, 6, 32, 1, shade(b.wallTop, -18));
                // Ledge lip highlight
                rect(img, 0, 7, 32, 2, hi);

                // Staggered stone masonry body (rows 9..31)
                const int rowsY[] = {9, 16, 23, 30};
                for (int y = 9; y < 32; ++y) {
                    for (int x = 0; x < 32; ++x) {
                        const int n = (hash2(x, y, bi * 29 + 3) % 13) - 6;
                        const int grad = (y > 25) ? -(y - 25) * 3 : 0;
                        img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, shade(b.wallFront, n + grad));
                    }
                }
                for (int r = 0; r < 3; ++r) {
                    const int ry = rowsY[r];
                    const int rNext = rowsY[r + 1];
                    rect(img, 0, ry, 32, 1, mortar);
                    const int offset = (r % 2 == 0) ? 0 : 8;
                    for (int bx = offset; bx < 32; bx += 16) {
                        rect(img, bx, ry, 1, rNext - ry, mortar);
                        // Brick highlight top-left
                        rect(img, bx + 1, ry + 1, std::min(14, 31 - bx), 1, shade(b.wallFront, 14));
                    }
                }
                // Accent masonry stone or glowing seam
                const sf::Color acc = blend(b.wallFront, b.wallAccent, 0.58f);
                rect(img, 1, 17, 6, 5, acc);
                rect(img, 2, 17, 4, 1, shade(acc, 18));
                if (bi == 2) {
                    // Glowing lava vein in Ember Sanctum
                    px(img, 20, 12, {255, 132, 46}); px(img, 21, 13, {255, 152, 56});
                    px(img, 22, 13, {255, 96, 32}); px(img, 23, 14, {255, 128, 42});
                } else if (bi == 0) {
                    // Hanging moss vine
                    rect(img, 25, 7, 2, 7, {62, 128, 78});
                    px(img, 26, 14, {48, 108, 64});
                    rect(img, 5, 7, 1, 5, {58, 122, 74});
                } else if (bi == 3) {
                    // Arcane crystal crack
                    px(img, 14, 19, {158, 118, 255}); px(img, 15, 20, {188, 152, 255});
                    px(img, 15, 21, {128, 92, 224});
                }
                rect(img, 0, 30, 32, 2, shade(b.wallFront, -28));
                upload(bt.wallFront, img);
            }

            // Wall Top
            {
                sf::Image img({32, 32}, b.wallTop);
                for (int y = 0; y < 32; ++y) {
                    for (int x = 0; x < 32; ++x) {
                        const int n = (hash2(x, y, bi * 41 + 11) % 9) - 4;
                        img.setPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)}, shade(b.wallTop, n));
                    }
                }
                rect(img, 0, 0, 32, 1, shade(b.wallTop, -14));
                rect(img, 0, 31, 32, 1, shade(b.wallTop, -14));
                rect(img, 0, 0, 1, 32, shade(b.wallTop, -14));
                rect(img, 31, 0, 1, 32, shade(b.wallTop, -14));
                rect(img, 4, 4, 24, 24, shade(b.wallTop, -6));
                rect(img, 5, 5, 22, 1, shade(b.wallTop, 10));
                upload(bt.wallTop, img);
            }

            // Pillar (fluted stone column)
            {
                sf::Image img({32, 32}, sf::Color::Transparent);
                // Shadow on floor
                rect(img, 6, 26, 22, 5, {0, 0, 0, 110});
                // Base plinth
                rect(img, 4, 24, 24, 6, shade(b.wallFront, -12));
                rect(img, 5, 23, 22, 2, shade(b.wallFront, 12));
                // Column shaft with vertical flutes
                rect(img, 6, 9, 20, 15, b.wallFront);
                rect(img, 8, 9, 3, 15, shade(b.wallFront, 16));
                rect(img, 13, 9, 2, 15, shade(b.wallFront, -14));
                rect(img, 17, 9, 2, 15, shade(b.wallFront, -14));
                rect(img, 21, 9, 3, 15, shade(b.wallFront, -18));
                // Ornate capital
                rect(img, 3, 2, 26, 7, shade(b.wallFront, 8));
                rect(img, 4, 1, 24, 2, shade(b.wallAccent, 18));
                rect(img, 4, 4, 24, 3, b.wallAccent);
                rect(img, 3, 8, 26, 2, shade(b.wallFront, -16));
                outline(img, {16, 14, 22, 255});
                upload(bt.pillar, img);
            }

            // Stairs Locked & Open
            for (int open = 0; open < 2; ++open) {
                sf::Image img({32, 32}, b.floorA);
                // Outer carved stone rim
                rect(img, 1, 1, 30, 30, shade(b.wallFront, 6));
                rect(img, 2, 2, 28, 28, open ? sf::Color{24, 46, 62} : sf::Color{28, 22, 30});
                rect(img, 1, 1, 30, 2, open ? sf::Color{96, 236, 255} : shade(b.wallAccent, 24));
                rect(img, 1, 29, 30, 2, shade(b.wallFront, -18));

                // Descending stone steps
                for (int s = 0; s < 5; ++s) {
                    const int sy = 4 + s * 5;
                    const int inset = s * 2;
                    const sf::Color sc = open
                        ? blend({76, 168, 204}, {10, 24, 38}, static_cast<float>(s) / 4.f)
                        : blend(shade(b.wallFront, 4), {14, 12, 18}, static_cast<float>(s) / 4.f);
                    rect(img, 3 + inset, sy, 26 - inset * 2, 4, sc);
                    rect(img, 3 + inset, sy, 26 - inset * 2, 1, open ? sf::Color{158, 248, 255} : shade(sc, 18));
                }

                if (!open) {
                    // Iron chains + brass padlock sealing the stairs
                    for (int i = 0; i < 24; ++i) {
                        px(img, 4 + i, 4 + i, (i % 3 == 0) ? sf::Color{164, 168, 180} : sf::Color{92, 96, 110});
                        px(img, 27 - i, 4 + i, (i % 3 == 0) ? sf::Color{164, 168, 180} : sf::Color{92, 96, 110});
                    }
                    rect(img, 12, 12, 8, 8, {226, 178, 56});
                    rect(img, 13, 13, 6, 6, {186, 136, 36});
                    rect(img, 14, 9, 4, 3, {212, 198, 168});
                    rect(img, 15, 15, 2, 3, {36, 24, 16});
                } else {
                    // Corner glowing arcane gems
                    rect(img, 2, 2, 3, 3, {158, 252, 255});
                    rect(img, 27, 2, 3, 3, {158, 252, 255});
                    rect(img, 2, 27, 3, 3, {158, 252, 255});
                    rect(img, 27, 27, 3, 3, {158, 252, 255});
                }
                upload(open ? bt.stairsOpen : bt.stairsLocked, img);
            }
        }
    }

    void buildPlayer() {
        // Clearly human stealth detective (visible face, hair, warm skin, trench coat)
        sf::Image img({24, 24}, sf::Color::Transparent);
        // Dark brown messy hair
        rect(img, 8, 1, 8, 3, {48, 34, 26});
        rect(img, 7, 2, 10, 3, {62, 44, 34});
        px(img, 7, 5, {48, 34, 26});
        // Warm human face & jaw
        rect(img, 8, 4, 8, 6, {236, 188, 148});
        rect(img, 8, 8, 8, 2, {214, 164, 126});
        // Human eyes & brows
        px(img, 9, 5, {52, 36, 26}); px(img, 10, 5, {52, 36, 26});
        px(img, 13, 5, {52, 36, 26}); px(img, 14, 5, {52, 36, 26});
        rect(img, 9, 6, 2, 2, {34, 38, 48});
        rect(img, 13, 6, 2, 2, {34, 38, 48});
        px(img, 9, 6, {245, 248, 255});
        px(img, 13, 6, {245, 248, 255});
        // Subtle green ear-comm dot
        px(img, 16, 6, {82, 248, 182});
        // Neck & crisp shirt collar + burgundy tie/scarf
        rect(img, 10, 9, 4, 2, {222, 174, 134});
        rect(img, 8, 10, 8, 2, {226, 224, 218});
        rect(img, 11, 10, 2, 5, {164, 38, 52});
        // Tailored dark trench coat & shoulders
        rect(img, 5, 11, 14, 9, {46, 52, 68});
        rect(img, 6, 10, 3, 4, {64, 72, 92});
        rect(img, 15, 10, 3, 4, {64, 72, 92});
        // Coat lapels
        rect(img, 8, 11, 2, 4, {66, 74, 94});
        rect(img, 14, 11, 2, 4, {66, 74, 94});
        // Human hands visible at sleeves
        rect(img, 4, 16, 2, 2, {236, 188, 148});
        rect(img, 18, 16, 2, 2, {236, 188, 148});
        // Leather belt & brass buckle
        rect(img, 6, 16, 12, 2, {74, 48, 32});
        rect(img, 11, 16, 2, 2, {226, 186, 78});
        // Trousers & boots
        rect(img, 7, 18, 4, 3, {36, 38, 48});
        rect(img, 13, 18, 4, 3, {36, 38, 48});
        rect(img, 7, 21, 4, 2, {28, 22, 20});
        rect(img, 13, 21, 4, 2, {28, 22, 20});
        outline(img);
        upload(playerTex, img);
    }

    void buildSlime() {
        sf::Image img({22, 22}, sf::Color::Transparent);
        rect(img, 5, 9, 12, 10, {56, 206, 122});
        rect(img, 7, 7, 8, 3, {96, 242, 158});
        rect(img, 3, 12, 16, 6, {44, 178, 102});
        rect(img, 4, 17, 14, 2, {30, 126, 72});
        // Inner core bubbles
        rect(img, 11, 10, 2, 2, {126, 255, 178});
        rect(img, 14, 14, 2, 2, {82, 228, 142});
        // Glossy specular highlight
        rect(img, 6, 9, 3, 2, {206, 255, 222});
        rect(img, 5, 11, 2, 2, {162, 252, 194});
        // Eyes
        rect(img, 7, 13, 2, 3, {18, 44, 28});
        rect(img, 13, 13, 2, 3, {18, 44, 28});
        px(img, 7, 13, {228, 255, 236});
        px(img, 13, 13, {228, 255, 236});
        outline(img);
        upload(slimeTex, img);
    }

    void buildSkeleton() {
        sf::Image img({24, 24}, sf::Color::Transparent);
        // Ribs
        rect(img, 8, 11, 8, 7, {228, 222, 206});
        rect(img, 9, 13, 6, 1, {62, 56, 54});
        rect(img, 9, 15, 6, 1, {62, 56, 54});
        // Tattered crimson sash
        rect(img, 8, 17, 8, 2, {146, 48, 56});
        rect(img, 11, 19, 2, 2, {122, 38, 44});
        // Legs & arms
        rect(img, 8, 19, 3, 3, {208, 202, 186});
        rect(img, 13, 19, 3, 3, {208, 202, 186});
        rect(img, 5, 11, 3, 6, {214, 208, 192});
        rect(img, 16, 11, 3, 6, {214, 208, 192});
        // Rust dagger in right hand
        rect(img, 19, 10, 2, 6, {182, 192, 208});
        px(img, 20, 9, {224, 232, 244});
        // Skull
        rect(img, 7, 3, 10, 7, {244, 240, 226});
        rect(img, 8, 2, 8, 2, {254, 250, 242});
        rect(img, 9, 9, 6, 2, {218, 212, 196});
        // Eye sockets + ember glow
        rect(img, 8, 6, 3, 2, {20, 16, 22});
        rect(img, 13, 6, 3, 2, {20, 16, 22});
        px(img, 9, 6, {255, 86, 62});
        px(img, 14, 6, {255, 86, 62});
        outline(img);
        upload(skeletonTex, img);
    }

    void buildImp() {
        sf::Image img({22, 22}, sf::Color::Transparent);
        // Bat wings
        rect(img, 1, 6, 5, 7, {118, 26, 58});
        rect(img, 2, 7, 3, 4, {162, 42, 76});
        rect(img, 16, 6, 5, 7, {118, 26, 58});
        rect(img, 17, 7, 3, 4, {162, 42, 76});
        // Curved horns
        rect(img, 6, 2, 2, 4, {240, 202, 132});
        rect(img, 14, 2, 2, 4, {240, 202, 132});
        // Body
        rect(img, 6, 6, 10, 11, {218, 66, 44});
        rect(img, 7, 5, 8, 2, {248, 112, 64});
        rect(img, 8, 12, 6, 4, {255, 178, 76});
        // Glowing eyes
        rect(img, 8, 8, 2, 2, {255, 246, 118});
        rect(img, 12, 8, 2, 2, {255, 246, 118});
        // Feet
        rect(img, 7, 17, 3, 2, {132, 32, 28});
        rect(img, 12, 17, 3, 2, {132, 32, 28});
        outline(img);
        upload(impTex, img);
    }

    void buildBrute() {
        sf::Image img({30, 30}, sf::Color::Transparent);
        rect(img, 5, 10, 20, 14, {84, 72, 96});
        rect(img, 3, 11, 5, 10, {128, 104, 142});
        rect(img, 22, 11, 5, 10, {128, 104, 142});
        rect(img, 4, 11, 3, 2, {196, 152, 78});
        rect(img, 23, 11, 3, 2, {196, 152, 78});
        // Chest emblem
        rect(img, 8, 12, 14, 3, {182, 134, 68});
        rect(img, 11, 15, 8, 5, {58, 48, 68});
        rect(img, 14, 16, 2, 3, {255, 92, 54});
        // Horned helm
        rect(img, 9, 4, 12, 7, {104, 88, 118});
        rect(img, 6, 2, 3, 5, {228, 206, 168});
        rect(img, 21, 2, 3, 5, {228, 206, 168});
        rect(img, 11, 7, 3, 2, {255, 96, 52});
        rect(img, 16, 7, 3, 2, {255, 96, 52});
        px(img, 12, 7, {255, 226, 142});
        px(img, 17, 7, {255, 226, 142});
        rect(img, 8, 24, 5, 4, {56, 48, 64});
        rect(img, 17, 24, 5, 4, {56, 48, 64});
        outline(img);
        upload(bruteTex, img);
    }

    void buildWarden() {
        sf::Image img({40, 40}, sf::Color::Transparent);
        rect(img, 6, 12, 28, 20, {72, 22, 42});
        rect(img, 10, 14, 20, 16, {132, 38, 58});
        rect(img, 8, 12, 24, 4, {236, 178, 62});
        // Ornate gold shoulders
        rect(img, 3, 13, 7, 10, {206, 154, 52});
        rect(img, 4, 14, 5, 2, {255, 224, 112});
        rect(img, 30, 13, 7, 10, {206, 154, 52});
        rect(img, 31, 14, 5, 2, {255, 224, 112});
        // Blazing ember core
        rect(img, 15, 18, 10, 8, {255, 96, 32});
        rect(img, 17, 20, 6, 4, {255, 228, 112});
        // Crowned skull helm
        rect(img, 12, 5, 16, 9, {242, 232, 214});
        rect(img, 11, 2, 3, 4, {255, 198, 56});
        rect(img, 18, 1, 4, 5, {255, 232, 92});
        rect(img, 26, 2, 3, 4, {255, 198, 56});
        rect(img, 14, 9, 4, 3, {255, 62, 28});
        rect(img, 22, 9, 4, 3, {255, 62, 28});
        rect(img, 15, 10, 2, 1, {255, 248, 186});
        rect(img, 23, 10, 2, 1, {255, 248, 186});
        rect(img, 11, 32, 6, 5, {66, 52, 64});
        rect(img, 23, 32, 6, 5, {66, 52, 64});
        outline(img);
        upload(wardenTex, img);
    }

    void buildProps() {
        // Wooden Crate
        {
            sf::Image img({24, 24}, sf::Color::Transparent);
            rect(img, 3, 4, 18, 17, {138, 92, 52});
            rect(img, 3, 4, 18, 4, {178, 128, 72});
            rect(img, 4, 8, 16, 2, {102, 66, 36});
            rect(img, 4, 14, 16, 2, {102, 66, 36});
            rect(img, 4, 5, 2, 15, {108, 70, 38});
            rect(img, 18, 5, 2, 15, {108, 70, 38});
            // Iron corner rivets
            px(img, 5, 6, {196, 204, 218}); px(img, 18, 6, {196, 204, 218});
            px(img, 5, 18, {196, 204, 218}); px(img, 18, 18, {196, 204, 218});
            outline(img);
            upload(crateTex, img);
        }
        // Closed Chest
        {
            sf::Image img({26, 22}, sf::Color::Transparent);
            rect(img, 3, 5, 20, 14, {146, 86, 40});
            rect(img, 3, 5, 20, 5, {192, 122, 58});
            rect(img, 3, 10, 20, 2, {244, 198, 68});
            rect(img, 5, 5, 2, 14, {226, 176, 52});
            rect(img, 19, 5, 2, 14, {226, 176, 52});
            rect(img, 11, 9, 4, 5, {255, 232, 106});
            rect(img, 12, 11, 2, 2, {68, 44, 24});
            outline(img);
            upload(chestClosedTex, img);
        }
        // Open Chest
        {
            sf::Image img({26, 22}, sf::Color::Transparent);
            rect(img, 3, 2, 20, 7, {118, 68, 30});
            rect(img, 5, 3, 16, 5, {38, 22, 14});
            rect(img, 3, 10, 20, 9, {136, 78, 36});
            rect(img, 5, 11, 16, 3, {48, 28, 16});
            rect(img, 7, 11, 12, 2, {255, 218, 68});
            rect(img, 5, 10, 2, 9, {226, 176, 52});
            rect(img, 19, 10, 2, 9, {226, 176, 52});
            outline(img);
            upload(chestOpenTex, img);
        }
        // Healing Shrine Fountain
        {
            sf::Image img({28, 28}, sf::Color::Transparent);
            rect(img, 4, 18, 20, 7, {142, 146, 162});
            rect(img, 6, 15, 16, 5, {182, 188, 206});
            rect(img, 7, 16, 14, 3, {72, 232, 186});
            rect(img, 9, 16, 6, 1, {182, 255, 232});
            // Stone pillar backing + glowing crystal
            rect(img, 10, 6, 8, 11, {158, 162, 182});
            rect(img, 12, 3, 4, 9, {92, 248, 196});
            rect(img, 13, 2, 2, 4, {218, 255, 242});
            outline(img);
            upload(shrineTex, img);
        }
        // Haunted Victorian Wardrobe / Shadow Closet (for hiding bodies!)
        {
            sf::Image img({28, 30}, sf::Color::Transparent);
            rect(img, 3, 3, 22, 24, {56, 36, 30});
            rect(img, 2, 2, 24, 3, {82, 52, 42});
            rect(img, 5, 6, 8, 19, {44, 28, 24});
            rect(img, 15, 6, 8, 19, {44, 28, 24});
            // Dark crack peeking open inside
            rect(img, 13, 6, 2, 19, {12, 10, 16});
            // Brass door handles
            px(img, 11, 15, {226, 184, 76});
            px(img, 16, 15, {226, 184, 76});
            // Decorative molding
            rect(img, 6, 8, 6, 1, {78, 50, 40});
            rect(img, 16, 8, 6, 1, {78, 50, 40});
            rect(img, 3, 26, 22, 2, {32, 20, 18});
            outline(img);
            upload(closetTex, img);
        }
        // Alarm Switch Panel (Off & Active Red)
        for (int on = 0; on < 2; ++on) {
            sf::Image img({22, 24}, sf::Color::Transparent);
            rect(img, 4, 3, 14, 18, {72, 76, 92});
            rect(img, 5, 4, 12, 16, {52, 56, 68});
            rect(img, 6, 5, 10, 4, {34, 36, 46});
            // Top beacon light
            rect(img, 8, 2, 6, 4, on ? sf::Color{255, 68, 52} : sf::Color{110, 142, 118});
            if (on) rect(img, 9, 3, 4, 2, {255, 224, 198});
            // Pull handle / big button
            rect(img, 7, 11, 8, 6, on ? sf::Color{236, 48, 42} : sf::Color{198, 152, 56});
            rect(img, 8, 12, 6, 2, on ? sf::Color{255, 158, 142} : sf::Color{242, 206, 108});
            outline(img);
            upload(on ? alarmOnTex : alarmOffTex, img);
        }
        // Tactical Bomb / Grenade
        {
            sf::Image img({16, 16}, sf::Color::Transparent);
            rect(img, 4, 5, 8, 8, {58, 64, 72});
            rect(img, 5, 4, 6, 10, {72, 78, 88});
            rect(img, 6, 2, 4, 3, {158, 134, 86});
            rect(img, 5, 8, 6, 2, {218, 152, 52});
            px(img, 7, 6, {255, 72, 58});
            outline(img);
            upload(bombTex, img);
        }
        // Health Potion
        {
            sf::Image img({16, 18}, sf::Color::Transparent);
            rect(img, 6, 2, 4, 3, {168, 122, 74});
            rect(img, 5, 5, 6, 2, {216, 232, 244});
            rect(img, 3, 7, 10, 8, {226, 48, 72});
            rect(img, 4, 6, 8, 2, {248, 92, 112});
            rect(img, 5, 9, 2, 4, {255, 188, 202});
            rect(img, 4, 15, 8, 1, {166, 28, 48});
            outline(img);
            upload(potionTex, img);
        }
        // Gold Coin
        {
            sf::Image img({12, 12}, sf::Color::Transparent);
            rect(img, 3, 2, 6, 8, {248, 198, 46});
            rect(img, 2, 3, 8, 6, {248, 198, 46});
            rect(img, 4, 3, 2, 5, {255, 246, 162});
            rect(img, 6, 4, 2, 4, {204, 146, 22});
            outline(img);
            upload(coinTex, img);
        }
        // Dungeon Key
        {
            sf::Image img({18, 18}, sf::Color::Transparent);
            rect(img, 3, 5, 6, 6, {255, 214, 68});
            rect(img, 5, 7, 2, 2, {0, 0, 0, 0});
            rect(img, 9, 7, 7, 2, {255, 214, 68});
            rect(img, 12, 9, 2, 3, {236, 178, 42});
            rect(img, 15, 9, 1, 2, {236, 178, 42});
            rect(img, 4, 6, 2, 2, {255, 248, 192});
            outline(img);
            upload(keyTex, img);
        }
        // Broadsword
        {
            sf::Image img({28, 10}, sf::Color::Transparent);
            rect(img, 1, 4, 4, 2, {126, 78, 42});
            rect(img, 0, 3, 2, 4, {242, 194, 68});
            rect(img, 5, 2, 2, 6, {242, 194, 68});
            rect(img, 7, 3, 17, 4, {196, 216, 240});
            rect(img, 7, 3, 17, 2, {246, 250, 255});
            rect(img, 24, 4, 3, 2, {255, 255, 255});
            outline(img);
            upload(swordTex, img);
        }
        // Floor Skull Decor
        {
            sf::Image img({14, 14}, sf::Color::Transparent);
            rect(img, 4, 3, 6, 6, {218, 212, 194});
            rect(img, 5, 2, 4, 2, {236, 230, 214});
            rect(img, 5, 8, 4, 2, {192, 186, 168});
            px(img, 5, 5, {28, 24, 28});
            px(img, 8, 5, {28, 24, 28});
            upload(skullTex, img);
        }
        // Scattered Bones Decor
        {
            sf::Image img({16, 12}, sf::Color::Transparent);
            rect(img, 2, 5, 11, 2, {204, 198, 180});
            px(img, 2, 4, {218, 212, 194}); px(img, 12, 4, {218, 212, 194});
            px(img, 2, 7, {186, 180, 162}); px(img, 12, 7, {186, 180, 162});
            rect(img, 5, 8, 8, 1, {182, 176, 158});
            upload(bonesTex, img);
        }
        // 4 Distinct Gun Designs (gunTexSet[0..3] + gunTex alias for [0])
        // [0] Silenced .38 — compact tactical frame + long matte suppressor + cyan night sight
        {
            sf::Image img({24, 12}, sf::Color::Transparent);
            rect(img, 2, 6, 4, 5, {78, 52, 36});
            rect(img, 3, 6, 2, 4, {108, 76, 52});
            rect(img, 2, 3, 10, 4, {68, 74, 88});
            rect(img, 3, 2, 9, 2, {128, 138, 158});
            rect(img, 12, 3, 10, 3, {42, 46, 56});
            rect(img, 12, 3, 10, 1, {98, 108, 124});
            px(img, 21, 4, {82, 248, 192});
            outline(img);
            upload(gunTex, img);
            upload(gunTexSet[0], img);
        }
        // [1] Dart Rifle — wooden stock, sleek teal pneumatic barrel, optical top scope with glint
        {
            sf::Image img({28, 12}, sf::Color::Transparent);
            // Stock
            rect(img, 1, 5, 6, 4, {92, 62, 40});
            rect(img, 2, 5, 4, 1, {128, 92, 60});
            // Receiver & long precision barrel
            rect(img, 7, 4, 9, 4, {56, 76, 86});
            rect(img, 16, 5, 11, 2, {108, 196, 192});
            rect(img, 16, 4, 11, 1, {188, 246, 242});
            // Scope + blue lens glint
            rect(img, 9, 1, 8, 2, {34, 40, 48});
            px(img, 16, 1, {92, 248, 224});
            // Muzzle stabilizer
            rect(img, 26, 4, 1, 4, {68, 86, 92});
            outline(img);
            upload(gunTexSet[1], img);
        }
        // [2] Coach Shotgun — heavy twin-tube dark barrel, ribbed mahogany pump, brass shell port
        {
            sf::Image img({26, 12}, sf::Color::Transparent);
            // Thick flared stock
            rect(img, 1, 5, 6, 5, {104, 58, 34});
            rect(img, 2, 5, 4, 2, {138, 82, 48});
            // Steel receiver + brass breech
            rect(img, 7, 3, 6, 5, {78, 76, 82});
            rect(img, 9, 4, 3, 2, {224, 178, 76});
            // Heavy barrel + ribbed wood pump
            rect(img, 13, 3, 12, 2, {56, 58, 66});
            rect(img, 13, 3, 12, 1, {134, 138, 148});
            rect(img, 13, 6, 8, 2, {118, 68, 36});
            px(img, 15, 6, {74, 42, 22}); px(img, 17, 6, {74, 42, 22}); px(img, 19, 6, {74, 42, 22});
            // Wide orange muzzle glint
            px(img, 24, 4, {255, 164, 82});
            outline(img);
            upload(gunTexSet[2], img);
        }
        // [3] Phantom SMG — boxy matte receiver, extended curved mag, collapsible stock, reflex sight
        {
            sf::Image img({24, 14}, sf::Color::Transparent);
            // Collapsible wire stock
            rect(img, 1, 4, 4, 1, {86, 92, 108});
            rect(img, 1, 7, 4, 1, {86, 92, 108});
            rect(img, 1, 4, 1, 5, {118, 124, 142});
            // Boxy receiver
            rect(img, 5, 4, 11, 4, {46, 56, 78});
            rect(img, 6, 3, 9, 2, {108, 134, 178});
            // Reflex dot sight
            rect(img, 8, 1, 3, 2, {32, 36, 48});
            px(img, 10, 1, {168, 224, 255});
            // Extended mag + grip
            rect(img, 6, 8, 3, 4, {64, 68, 82});
            rect(img, 11, 8, 3, 5, {38, 42, 54});
            rect(img, 12, 9, 1, 3, {168, 214, 255});
            // Shrouded barrel
            rect(img, 16, 4, 7, 3, {36, 40, 52});
            px(img, 18, 5, {92, 112, 142}); px(img, 20, 5, {92, 112, 142});
            px(img, 22, 5, {168, 224, 255});
            outline(img);
            upload(gunTexSet[3], img);
        }
        // Combat Knife (knifeTex)
        {
            sf::Image img({20, 8}, sf::Color::Transparent);
            rect(img, 1, 3, 5, 2, {72, 48, 36});
            rect(img, 6, 2, 2, 4, {196, 168, 86});
            rect(img, 8, 3, 9, 2, {208, 224, 242});
            rect(img, 8, 2, 8, 1, {246, 250, 255});
            px(img, 17, 3, {255, 255, 255});
            outline(img);
            upload(knifeTex, img);
        }
        // Brass Bullet Ammo Pickup
        {
            sf::Image img({16, 16}, sf::Color::Transparent);
            rect(img, 3, 11, 10, 2, {158, 124, 48});
            rect(img, 4, 6, 3, 6, {218, 178, 68});
            rect(img, 9, 5, 3, 7, {218, 178, 68});
            rect(img, 4, 4, 3, 2, {236, 198, 112});
            rect(img, 9, 3, 3, 2, {236, 198, 112});
            px(img, 5, 3, {255, 242, 196});
            px(img, 10, 2, {255, 242, 196});
            outline(img);
            upload(ammoTex, img);
        }
    }

    void buildWindowIcon() {
        constexpr unsigned S = 48;
        windowIcon = sf::Image({S, S}, sf::Color::Transparent);
        for (unsigned y = 0; y < S; ++y) {
            for (unsigned x = 0; x < S; ++x) {
                const float nx = (static_cast<float>(x) + 0.5f) / S * 2.f - 1.f;
                const float ny = (static_cast<float>(y) + 0.5f) / S * 2.f - 1.f;
                const float ax = std::max(std::abs(nx) - 0.72f, 0.f);
                const float ay = std::max(std::abs(ny) - 0.72f, 0.f);
                const float dist = std::sqrt(ax * ax + ay * ay);
                if (dist > 0.24f) continue;
                const float gd = std::sqrt(nx * nx + (ny - 0.06f) * (ny - 0.06f));
                const float glow = std::pow(std::max(0.f, 1.f - gd / 0.85f), 2.1f);
                sf::Color col{
                    static_cast<std::uint8_t>(std::min(255, static_cast<int>(18 + glow * 165))),
                    static_cast<std::uint8_t>(std::min(255, static_cast<int>(16 + glow * 92))),
                    static_cast<std::uint8_t>(std::min(255, static_cast<int>(26 + glow * 32))),
                    255
                };
                if (dist > 0.19f) col = {96, 232, 192, 255};
                else if (dist > 0.165f) col = {228, 178, 72, 255};
                windowIcon.setPixel({x, y}, col);
            }
        }
        // Haunted manor silhouette + glowing doorway
        for (int y = 11; y < 23; ++y) {
            const float t = static_cast<float>(y - 11) / 12.f;
            const int hw = static_cast<int>((0.06f + t * 0.36f) * S);
            rect(windowIcon, 24 - hw, y, hw * 2, 1, {22, 18, 28});
        }
        rect(windowIcon, 11, 22, 26, 16, {22, 18, 28});
        rect(windowIcon, 14, 24, 5, 6, {255, 204, 88});
        rect(windowIcon, 29, 24, 5, 6, {255, 204, 88});
        rect(windowIcon, 21, 27, 6, 11, {255, 168, 56});
        rect(windowIcon, 22, 29, 4, 9, {255, 238, 152});
        rect(windowIcon, 22, 8, 4, 5, {255, 224, 96});
    }
};

} // namespace ec
