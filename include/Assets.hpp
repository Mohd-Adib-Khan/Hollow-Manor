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
    std::array<sf::Texture, 5> swordTexSet;
    sf::Texture skullTex;
    sf::Texture bonesTex;
    sf::Texture ammoTex;
    sf::Texture knightStatueTex;
    sf::Texture bookshelfTex;
    sf::Texture tableTex;
    sf::Texture bannerTex;
    sf::Texture sarcophagusTex;
    sf::Texture clockTex;
    sf::Texture loreNoteTex;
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

    // 2x HD painterly/realistic shading pass: smooth corner beveling, directional key-light,
    // ambient occlusion, colored rim light, subtle surface micro-grain, and bilinear smoothing!
    static void uploadRealistic(sf::Texture& tex, const sf::Image& src, sf::Color rimCol = {148, 188, 224}, float rimStrength = 0.22f, int seed = 17) {
        const auto sz = src.getSize();
        const int sw = static_cast<int>(sz.x);
        const int sh = static_cast<int>(sz.y);
        const int dw = sw * 2;
        const int dh = sh * 2;
        sf::Image out({static_cast<unsigned>(dw), static_cast<unsigned>(dh)}, sf::Color::Transparent);

        auto sample = [&](int x, int y) -> sf::Color {
            if (x < 0 || y < 0 || x >= sw || y >= sh) return sf::Color::Transparent;
            return src.getPixel({static_cast<unsigned>(x), static_cast<unsigned>(y)});
        };

        for (int dy = 0; dy < dh; ++dy) {
            const float ny = (static_cast<float>(dy) + 0.5f) / static_cast<float>(dh); // 0=top, 1=bottom
            for (int dx = 0; dx < dw; ++dx) {
                const float nx = (static_cast<float>(dx) + 0.5f) / static_cast<float>(dw); // 0=left, 1=right
                const int sx = dx / 2;
                const int sy = dy / 2;
                const sf::Color base = sample(sx, sy);
                if (base.a == 0) continue;

                // Soft sub-pixel 2x2 neighborhood blend for velvety rounded edges
                const int ox = (dx % 2 == 0) ? -1 : 1;
                const int oy = (dy % 2 == 0) ? -1 : 1;
                const sf::Color hx = sample(sx + ox, sy);
                const sf::Color hy = sample(sx, sy + oy);
                const sf::Color dg = sample(sx + ox, sy + oy);

                float r = base.r, g = base.g, b = base.b, a = base.a;
                int w = 4;
                if (hx.a > 0) { r += hx.r * 0.5f; g += hx.g * 0.5f; b += hx.b * 0.5f; w += 0; }
                if (hy.a > 0) { r += hy.r * 0.5f; g += hy.g * 0.5f; b += hy.b * 0.5f; w += 0; }
                const float div = 4.f + (hx.a > 0 ? 0.5f : 0.f) + (hy.a > 0 ? 0.5f : 0.f);
                // Smooth outer stair-step corners gently
                const bool emptyCorner = (hx.a == 0 && hy.a == 0 && dg.a == 0);
                if (emptyCorner) a *= 0.58f;

                // Directional top-left key light + bottom-right ambient occlusion
                const float keyLight = (1.f - nx) * 0.52f + (1.f - ny) * 0.68f; // ~0..1.2
                float shadeMult = 0.84f + keyLight * 0.28f;
                // Subtle micro-texture grain (leather, iron, cloth depth)
                const float grain = (static_cast<float>(hash2(dx, dy, seed)) / 255.f - 0.5f) * 0.08f;
                shadeMult += grain;

                // Colored rim highlight along upper-left & top silhouette edges
                const bool isRim = (sample(sx - 1, sy).a == 0 || sample(sx, sy - 1).a == 0 || sample(sx + 1, sy).a == 0);
                float rr = (r / div) * shadeMult;
                float gg = (g / div) * shadeMult;
                float bb = (b / div) * shadeMult;
                if (isRim && (base.r + base.g + base.b) > 75) {
                    const float rm = rimStrength * ((ny < 0.65f) ? 1.0f : 0.45f);
                    rr = rr * (1.f - rm) + rimCol.r * rm;
                    gg = gg * (1.f - rm) + rimCol.g * rm;
                    bb = bb * (1.f - rm) + rimCol.b * rm;
                }
                (void)w;
                out.setPixel({static_cast<unsigned>(dx), static_cast<unsigned>(dy)}, {
                    static_cast<std::uint8_t>(std::clamp(static_cast<int>(rr), 0, 255)),
                    static_cast<std::uint8_t>(std::clamp(static_cast<int>(gg), 0, 255)),
                    static_cast<std::uint8_t>(std::clamp(static_cast<int>(bb), 0, 255)),
                    static_cast<std::uint8_t>(std::clamp(static_cast<int>(a), 0, 255))
                });
            }
        }
        upload(tex, out, true);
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
        // Ultra-detailed, sleek athletic dark-fantasy hunter (28x46 — lean V-taper, rich shading & trim!)
        sf::Image img({28, 46}, sf::Color::Transparent);

        // Angled leather back quiver + 3 distinct fletched arrows peeking over shoulder
        px(img, 18, 4, {255, 224, 128}); px(img, 19, 5, {236, 212, 138});
        px(img, 20, 3, {92, 248, 224});  px(img, 21, 4, {92, 248, 224});
        px(img, 22, 5, {255, 138, 62});
        for (int i = 0; i < 11; ++i) {
            px(img, 19 - i / 3, 6 + i, {118, 76, 44});
            px(img, 20 - i / 3, 6 + i, {78, 48, 28});
            if (i == 4 || i == 8) px(img, 20 - i / 3, 6 + i, {196, 162, 82}); // brass quiver bands
        }

        // Sleek pointed assassin hood / cowl (crisp silhouette, stitching & moonlit crest)
        rect(img, 11, 1, 6, 2, {56, 68, 96});
        rect(img, 10, 2, 8, 3, {36, 44, 64});
        rect(img, 9, 4, 10, 7, {28, 34, 52});
        rect(img, 10, 3, 8, 1, {112, 134, 174}); // bright moonlit edge rim
        px(img, 9, 5, {82, 102, 138});
        px(img, 18, 5, {82, 102, 138});
        px(img, 14, 2, {82, 98, 132}); // center seam stitch
        px(img, 14, 4, {72, 86, 118});
        // Deep shadowed visor + sharp fierce glowing hunter eyes
        rect(img, 10, 6, 8, 5, {12, 12, 20});
        rect(img, 11, 7, 2, 1, {86, 255, 224});
        rect(img, 15, 7, 2, 1, {86, 255, 224});
        px(img, 12, 7, {238, 255, 252});
        px(img, 16, 7, {238, 255, 252});
        // Subtle shadowed bridge/mask + stitched collar
        rect(img, 11, 9, 6, 2, {44, 46, 62});
        px(img, 12, 9, {64, 68, 86}); px(img, 15, 9, {64, 68, 86});

        // Dramatic V-collar crimson scarf with golden rune brooch
        rect(img, 9, 11, 10, 2, {168, 30, 44});
        rect(img, 10, 11, 8, 1, {232, 62, 76});
        rect(img, 12, 12, 4, 2, {138, 24, 38});
        rect(img, 13, 12, 2, 1, {248, 208, 96}); // glowing gold brooch
        px(img, 13, 13, {186, 142, 54});

        // Layered beveled steel pauldrons with rim highlights & rivets
        rect(img, 7, 13, 4, 3, {62, 72, 96});
        rect(img, 7, 13, 3, 1, {158, 178, 214});
        px(img, 7, 15, {218, 182, 88}); // left rivet
        rect(img, 17, 13, 4, 3, {62, 72, 96});
        rect(img, 18, 13, 3, 1, {158, 178, 214});
        px(img, 20, 15, {218, 182, 88}); // right rivet

        // Athletic V-taper brigandine cuirass + silver chest trim
        rect(img, 10, 13, 8, 6, {48, 56, 78});
        rect(img, 11, 14, 6, 4, {82, 94, 124});
        rect(img, 12, 14, 4, 2, {132, 150, 186});
        px(img, 13, 15, {92, 248, 224}); px(img, 14, 15, {92, 248, 224}); // subtle ranger crest
        // Narrow sculpted waist (6px wide!) with laced leather jerkin
        rect(img, 11, 19, 6, 5, {38, 44, 64});
        px(img, 13, 20, {126, 84, 48}); px(img, 14, 21, {126, 84, 48});
        // Diagonal leather quiver strap & brass buckle
        for (int i = 0; i < 6; ++i) {
            px(img, 11 + i, 20 - i, {134, 88, 48});
        }
        px(img, 14, 17, {236, 198, 92});

        // Utility belt + ornate buckle + tiny crimson potion vial on hip!
        rect(img, 10, 23, 8, 2, {82, 54, 34});
        rect(img, 13, 23, 2, 2, {242, 202, 92});
        px(img, 10, 25, {255, 76, 108}); // hip tonic vial glint
        px(img, 17, 24, {124, 84, 48});  // pouch

        // Lean armored arms, steel bracers & leather gauntlets
        rect(img, 6, 16, 3, 5, {42, 48, 68});
        rect(img, 6, 20, 3, 2, {118, 134, 166}); // left steel bracer
        rect(img, 6, 22, 3, 3, {98, 66, 42});
        rect(img, 19, 16, 3, 5, {42, 48, 68});
        rect(img, 19, 20, 3, 2, {118, 134, 166}); // right steel bracer
        rect(img, 19, 22, 3, 3, {98, 66, 42});

        // Split slim tattered long-coat tails flanking athletic legs
        rect(img, 8, 25, 3, 10, {26, 32, 48});
        rect(img, 7, 30, 2, 7, {22, 26, 40});
        rect(img, 17, 25, 3, 10, {26, 32, 48});
        rect(img, 19, 30, 2, 7, {22, 26, 40});
        // Fine silver-slate hem trim
        px(img, 8, 34, {92, 108, 142}); px(img, 19, 34, {92, 108, 142});
        px(img, 7, 36, {158, 42, 56}); px(img, 20, 36, {158, 42, 56}); // subtle crimson lining

        // Long athletic legs with thigh strap & tall buckled gothic boots
        rect(img, 10, 25, 3, 9, {42, 46, 64});
        rect(img, 15, 25, 3, 9, {42, 46, 64});
        rect(img, 15, 28, 3, 1, {118, 76, 44}); // thigh dagger strap
        rect(img, 10, 32, 3, 2, {146, 164, 196}); // left knee plate
        rect(img, 15, 32, 3, 2, {146, 164, 196}); // right knee plate
        rect(img, 10, 34, 3, 8, {48, 34, 28});
        rect(img, 15, 34, 3, 8, {48, 34, 28});
        px(img, 11, 35, {232, 190, 88}); px(img, 16, 35, {232, 190, 88}); // boot buckles
        px(img, 11, 38, {232, 190, 88}); px(img, 16, 38, {232, 190, 88});
        rect(img, 9, 41, 4, 2, {28, 22, 20});
        rect(img, 15, 41, 4, 2, {28, 22, 20});
        px(img, 9, 41, {78, 86, 108}); px(img, 18, 41, {78, 86, 108}); // steel toe glint

        outline(img, {10, 12, 18, 235});
        uploadRealistic(playerTex, img, {118, 236, 232}, 0.24f, 101);
    }

    void buildSlime() {
        // Detailed Abyssal Acid-Ooze Slime (26x26) with submerged skull & rising bubbles
        sf::Image img({26, 26}, sf::Color::Transparent);
        rect(img, 6, 8, 14, 13, {36, 164, 102});
        rect(img, 8, 6, 10, 4, {76, 228, 148});
        rect(img, 3, 12, 20, 8, {30, 142, 86});
        rect(img, 4, 19, 18, 3, {20, 96, 58});
        // Translucent jelly highlight layers
        rect(img, 6, 8, 5, 3, {178, 255, 208});
        rect(img, 5, 11, 3, 3, {126, 250, 176});
        // Tiny submerged bone/skull silhouette floating inside ooze!
        rect(img, 13, 11, 4, 3, {196, 232, 208, 160});
        px(img, 14, 12, {22, 82, 52}); px(img, 16, 12, {22, 82, 52});
        // Glowing venom core bubbles
        rect(img, 16, 16, 2, 2, {168, 255, 112});
        px(img, 9, 17, {192, 255, 148});
        px(img, 11, 4, {96, 248, 158}); // floating bubble
        // Fierce predatory eyes
        rect(img, 7, 13, 3, 3, {14, 36, 24});
        rect(img, 16, 13, 3, 3, {14, 36, 24});
        rect(img, 8, 14, 2, 1, {218, 255, 112});
        rect(img, 17, 14, 2, 1, {218, 255, 112});
        outline(img, {12, 32, 20, 220});
        uploadRealistic(slimeTex, img, {146, 255, 198}, 0.28f, 202);
    }

    void buildSkeleton() {
        // Tall Crypt Guard Skeleton (28x32) with tattered cloak, shield & notched blade!
        sf::Image img({28, 32}, sf::Color::Transparent);
        // Tattered dark-crimson crypt cape behind ribs
        rect(img, 6, 11, 16, 14, {56, 24, 32});
        rect(img, 5, 18, 18, 8, {44, 18, 26});
        // Skull + weathered iron helm rim
        rect(img, 9, 2, 10, 8, {236, 228, 210});
        rect(img, 8, 2, 12, 3, {86, 92, 108}); // steel brow band
        rect(img, 9, 2, 10, 1, {168, 178, 198});
        rect(img, 10, 9, 8, 3, {212, 204, 186}); // jaw & teeth
        px(img, 11, 10, {48, 42, 42}); px(img, 13, 10, {48, 42, 42}); px(img, 15, 10, {48, 42, 42});
        // Deep sockets + fierce crimson soulfire
        rect(img, 10, 6, 3, 2, {16, 12, 18});
        rect(img, 15, 6, 3, 2, {16, 12, 18});
        px(img, 11, 6, {255, 72, 52}); px(img, 16, 6, {255, 72, 52});
        px(img, 12, 6, {255, 224, 148}); px(img, 17, 6, {255, 224, 148});
        // Ribcage, sternum & spine
        rect(img, 10, 12, 8, 8, {224, 216, 198});
        rect(img, 11, 14, 6, 1, {48, 42, 44});
        rect(img, 11, 16, 6, 1, {48, 42, 44});
        rect(img, 13, 12, 2, 8, {186, 178, 160});
        // Tattered sash & legs
        rect(img, 10, 20, 8, 2, {158, 44, 52});
        rect(img, 10, 22, 3, 8, {206, 198, 182});
        rect(img, 15, 22, 3, 8, {206, 198, 182});
        rect(img, 10, 28, 3, 3, {62, 52, 48});
        rect(img, 15, 28, 3, 3, {62, 52, 48});
        // Left rusty round shield with iron boss
        rect(img, 3, 13, 5, 9, {86, 72, 64});
        rect(img, 4, 14, 3, 7, {124, 106, 94});
        px(img, 5, 17, {206, 182, 112});
        // Right arm & notched broadsword
        rect(img, 18, 13, 3, 6, {212, 204, 186});
        rect(img, 21, 5, 2, 14, {178, 192, 214});
        rect(img, 21, 5, 1, 12, {236, 244, 255});
        rect(img, 19, 17, 6, 2, {186, 152, 72});
        outline(img, {14, 12, 18, 235});
        uploadRealistic(skeletonTex, img, {218, 208, 196}, 0.22f, 303);
    }

    void buildImp() {
        // Winged Gargoyle Imp (26x28) with jagged veined wings, curved horns & magma runes!
        sf::Image img({26, 28}, sf::Color::Transparent);
        // Jagged bat wings with crimson membrane
        rect(img, 1, 4, 6, 10, {96, 20, 46});
        rect(img, 2, 5, 4, 7, {158, 38, 72});
        px(img, 1, 3, {188, 62, 86}); px(img, 3, 6, {222, 92, 112});
        rect(img, 19, 4, 6, 10, {96, 20, 46});
        rect(img, 20, 5, 4, 7, {158, 38, 72});
        px(img, 24, 3, {188, 62, 86}); px(img, 22, 6, {222, 92, 112});
        // Ribbed curved obsidian-ivory horns
        rect(img, 7, 1, 2, 5, {242, 206, 138}); px(img, 6, 2, {196, 154, 92});
        rect(img, 17, 1, 2, 5, {242, 206, 138}); px(img, 19, 2, {196, 154, 92});
        // Sculpted crimson body & blazing chest core
        rect(img, 8, 6, 10, 14, {198, 52, 38});
        rect(img, 9, 5, 8, 2, {244, 98, 58});
        rect(img, 10, 13, 6, 5, {255, 168, 58});
        rect(img, 11, 14, 4, 3, {255, 232, 118});
        // Slanted blazing yellow eyes & grinning fangs
        rect(img, 9, 8, 3, 2, {255, 248, 96});
        rect(img, 14, 8, 3, 2, {255, 248, 96});
        px(img, 10, 11, {255, 244, 228}); px(img, 15, 11, {255, 244, 228});
        // Barbed tail curving right
        rect(img, 17, 19, 5, 2, {148, 34, 34});
        px(img, 22, 18, {255, 118, 52});
        // Claws & hoofed feet
        rect(img, 8, 20, 4, 5, {124, 28, 28});
        rect(img, 14, 20, 4, 5, {124, 28, 28});
        rect(img, 7, 24, 5, 2, {48, 20, 22});
        rect(img, 14, 24, 5, 2, {48, 20, 22});
        outline(img, {26, 10, 16, 235});
        uploadRealistic(impTex, img, {255, 148, 78}, 0.28f, 404);
    }

    void buildBrute() {
        // Dread Knight Brute (34x36) with spiked pauldrons, cracked ember plate & battleaxe!
        sf::Image img({34, 36}, sf::Color::Transparent);
        // Giant steel battleaxe held on right
        rect(img, 29, 4, 2, 24, {92, 62, 42});
        rect(img, 26, 5, 6, 8, {146, 158, 178});
        rect(img, 25, 6, 2, 6, {232, 242, 255});
        px(img, 28, 9, {255, 92, 52});
        // Massive horned greathelm
        rect(img, 10, 4, 14, 9, {86, 76, 104});
        rect(img, 11, 3, 12, 2, {158, 146, 182});
        rect(img, 6, 1, 4, 6, {234, 212, 172});
        rect(img, 24, 1, 4, 6, {234, 212, 172});
        // Glowing visor slit
        rect(img, 12, 8, 10, 2, {20, 14, 24});
        rect(img, 13, 8, 3, 2, {255, 96, 48});
        rect(img, 18, 8, 3, 2, {255, 96, 48});
        px(img, 14, 8, {255, 236, 168}); px(img, 19, 8, {255, 236, 168});
        // Spiked shoulder pauldrons
        rect(img, 3, 12, 7, 10, {108, 92, 128});
        rect(img, 4, 12, 5, 2, {218, 172, 82});
        px(img, 3, 10, {228, 236, 248});
        rect(img, 24, 12, 7, 10, {108, 92, 128});
        rect(img, 25, 12, 5, 2, {218, 172, 82});
        px(img, 30, 10, {228, 236, 248});
        // Cracked heavy cuirass + glowing magma core + crimson tabard
        rect(img, 8, 12, 18, 15, {68, 58, 82});
        rect(img, 10, 13, 14, 4, {188, 142, 72});
        rect(img, 13, 17, 8, 6, {44, 34, 54});
        rect(img, 16, 17, 2, 5, {255, 96, 42});
        rect(img, 14, 23, 6, 8, {126, 28, 42}); // crimson tabard
        // Armored greaves & heavy boots
        rect(img, 9, 27, 6, 7, {56, 48, 66});
        rect(img, 19, 27, 6, 7, {56, 48, 66});
        rect(img, 8, 32, 7, 3, {36, 30, 42});
        rect(img, 19, 32, 7, 3, {36, 30, 42});
        outline(img, {14, 12, 20, 238});
        uploadRealistic(bruteTex, img, {236, 164, 96}, 0.22f, 505);
    }

    void buildWarden() {
        // Towering Manor Lord Boss (44x46) — royal cape, triple crown, magma chest & greatsword!
        sf::Image img({44, 46}, sf::Color::Transparent);
        // Flowing royal crimson-obsidian cape
        rect(img, 4, 14, 36, 26, {56, 14, 32});
        rect(img, 6, 16, 32, 24, {88, 22, 42});
        // Runic greatsword held vertically on right
        rect(img, 38, 4, 3, 28, {158, 168, 196});
        rect(img, 39, 5, 1, 24, {255, 192, 92});
        rect(img, 35, 29, 9, 2, {236, 182, 64});
        // Ornate gilded triple-spired crown
        rect(img, 13, 4, 18, 4, {218, 168, 52});
        rect(img, 12, 1, 3, 5, {255, 206, 68});
        rect(img, 20, 0, 4, 6, {255, 236, 108});
        rect(img, 29, 1, 3, 5, {255, 206, 68});
        px(img, 22, 2, {255, 68, 58}); // crown ruby
        // Bone-white crowned skull visage
        rect(img, 14, 7, 16, 10, {242, 232, 212});
        rect(img, 16, 11, 4, 3, {255, 58, 28});
        rect(img, 24, 11, 4, 3, {255, 58, 28});
        rect(img, 17, 12, 2, 1, {255, 248, 192});
        rect(img, 25, 12, 2, 1, {255, 248, 192});
        // Layered royal gold pauldrons
        rect(img, 3, 15, 9, 11, {196, 142, 48});
        rect(img, 4, 16, 7, 2, {255, 228, 118});
        rect(img, 32, 15, 9, 11, {196, 142, 48});
        rect(img, 33, 16, 7, 2, {255, 228, 118});
        // Obsidian breastplate + blazing magma rib-cage core
        rect(img, 10, 15, 24, 21, {54, 20, 38});
        rect(img, 10, 15, 24, 4, {236, 178, 62});
        rect(img, 15, 20, 14, 10, {255, 86, 28});
        rect(img, 17, 22, 10, 6, {255, 228, 112});
        rect(img, 15, 23, 14, 1, {54, 20, 38}); // rib bars
        rect(img, 15, 26, 14, 1, {54, 20, 38});
        // Armored legs & greaves
        rect(img, 12, 36, 7, 7, {66, 48, 62});
        rect(img, 25, 36, 7, 7, {66, 48, 62});
        rect(img, 11, 41, 9, 3, {214, 164, 58});
        rect(img, 24, 41, 9, 3, {214, 164, 58});
        outline(img, {22, 8, 16, 240});
        uploadRealistic(wardenTex, img, {255, 168, 72}, 0.30f, 606);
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
        // 4 Distinct Bow Designs (gunTexSet[0..3] + gunTex alias for [0])
        auto buildBowTex = [&](int w, int h, sf::Color woodMain, sf::Color woodHi, sf::Color tipCol, sf::Color accentCol, bool recurve, bool ornate) {
            sf::Image img({static_cast<unsigned>(w), static_cast<unsigned>(h)}, sf::Color::Transparent);
            const int cy = h / 2;
            // Bowstring (vertical cord along x=3..4)
            for (int y = 2; y < h - 2; ++y) {
                px(img, 3, y, {228, 226, 216, 220});
            }
            // Curved limbs sweeping forward from x=3 -> x=w-6
            for (int i = 0; i <= cy - 2; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(std::max(1, cy - 2));
                const int curve = static_cast<int>(std::cos(t * PI * 0.5f) * (w - 9));
                int lx = 4 + curve;
                if (recurve && t > 0.72f) lx += static_cast<int>((t - 0.72f) * 14.f);
                const int yu = cy - i;
                const int yd = cy + i;
                rect(img, lx - 1, yu, 3, 1, woodMain);
                px(img, lx + 1, yu, woodHi);
                rect(img, lx - 1, yd, 3, 1, woodMain);
                px(img, lx + 1, yd, woodHi);
                if (ornate && (i == cy - 6 || i == cy - 5)) {
                    px(img, lx, yu, accentCol);
                    px(img, lx, yd, accentCol);
                }
            }
            // Leather riser grip at center
            rect(img, w - 7, cy - 3, 4, 7, {86, 54, 34});
            rect(img, w - 6, cy - 2, 2, 5, accentCol);
            // Glowing limb tips
            rect(img, 2, 1, 3, 2, tipCol);
            rect(img, 2, h - 3, 3, 2, tipCol);
            outline(img);
            return img;
        };
        // [0] Hunter's Shortbow (warm oak + ivory tips)
        {
            const sf::Image img = buildBowTex(18, 28, {126, 82, 46}, {178, 128, 76}, {246, 224, 152}, {152, 112, 68}, false, false);
            uploadRealistic(gunTex, img, {255, 228, 168}, 0.20f, 701);
            uploadRealistic(gunTexSet[0], img, {255, 228, 168}, 0.20f, 701);
        }
        // [1] Ashwood Longbow (pale ash + glowing teal broadhead runes)
        {
            const sf::Image img = buildBowTex(20, 34, {92, 124, 122}, {162, 232, 222}, {92, 248, 224}, {118, 242, 224}, false, true);
            uploadRealistic(gunTexSet[1], img, {118, 248, 228}, 0.26f, 702);
        }
        // [2] Obsidian Recurve (dark forged recurve + violet void energy)
        {
            const sf::Image img = buildBowTex(20, 30, {48, 42, 68}, {122, 92, 178}, {204, 124, 255}, {188, 112, 255}, true, true);
            uploadRealistic(gunTexSet[2], img, {204, 138, 255}, 0.28f, 703);
        }
        // [3] Sunfire Warbow (gilded bronze recurve + blazing ember tips)
        {
            const sf::Image img = buildBowTex(22, 34, {138, 66, 36}, {246, 158, 62}, {255, 220, 92}, {255, 118, 42}, true, true);
            uploadRealistic(gunTexSet[3], img, {255, 178, 72}, 0.30f, 704);
        }

        // 5 Distinct Collectible/Purchasable Swords (swordTexSet[0..4] + knifeTex alias)
        auto buildSwordTex = [&](sf::Color bladeDark, sf::Color bladeMid, sf::Color bladeHi, sf::Color guardCol, sf::Color runeCol, bool serrated) {
            sf::Image img({30, 12}, sf::Color::Transparent);
            // Pommel & leather hilt
            rect(img, 1, 5, 2, 2, guardCol);
            rect(img, 3, 5, 5, 2, {76, 48, 32});
            px(img, 4, 5, {108, 72, 46}); px(img, 6, 6, {108, 72, 46});
            // Ornate crossguard
            rect(img, 8, 2, 2, 8, guardCol);
            rect(img, 9, 4, 2, 4, runeCol);
            // Forged tapered blade
            rect(img, 10, 4, 14, 4, bladeDark);
            rect(img, 10, 4, 15, 3, bladeMid);
            rect(img, 10, 4, 16, 1, bladeHi);
            // Glowing elemental rune spine
            rect(img, 12, 5, 10, 1, runeCol);
            // Sharp triangular point
            rect(img, 24, 4, 3, 3, bladeMid);
            rect(img, 27, 5, 2, 1, bladeHi);
            if (serrated) {
                px(img, 14, 3, runeCol); px(img, 18, 3, runeCol); px(img, 22, 3, runeCol);
                px(img, 16, 8, bladeHi); px(img, 20, 8, bladeHi);
            }
            outline(img);
            return img;
        };
        { // [0] Iron Blade (Starter)
            const sf::Image img = buildSwordTex({112, 126, 148}, {178, 198, 222}, {244, 250, 255}, {204, 174, 92}, {152, 188, 214}, false);
            uploadRealistic(knifeTex, img, {230, 244, 255}, 0.28f, 801);
            uploadRealistic(swordTexSet[0], img, {230, 244, 255}, 0.28f, 801);
        }
        { // [1] Emberbrand (Fire Sword)
            const sf::Image img = buildSwordTex({148, 48, 28}, {238, 108, 36}, {255, 232, 132}, {214, 158, 62}, {255, 196, 68}, true);
            uploadRealistic(swordTexSet[1], img, {255, 178, 68}, 0.34f, 802);
        }
        { // [2] Frostfang (Ice Sword)
            const sf::Image img = buildSwordTex({52, 122, 168}, {116, 214, 255}, {232, 252, 255}, {156, 206, 236}, {178, 250, 255}, true);
            uploadRealistic(swordTexSet[2], img, {148, 242, 255}, 0.34f, 803);
        }
        { // [3] Stormreaver (Lightning Magic Sword)
            const sf::Image img = buildSwordTex({68, 56, 142}, {158, 126, 255}, {242, 232, 255}, {212, 188, 112}, {118, 238, 255}, true);
            uploadRealistic(swordTexSet[3], img, {186, 224, 255}, 0.34f, 804);
        }
        { // [4] Voidbane (Shadow Magic Sword)
            const sf::Image img = buildSwordTex({52, 16, 66}, {162, 42, 126}, {255, 128, 214}, {118, 92, 138}, {255, 72, 164}, true);
            uploadRealistic(swordTexSet[4], img, {255, 96, 196}, 0.34f, 805);
        }
        // Feathered Arrow Quiver Bundle Pickup
        {
            sf::Image img({16, 16}, sf::Color::Transparent);
            // Diagonal wooden arrow shafts
            for (int i = 0; i < 9; ++i) {
                px(img, 3 + i, 12 - i, {168, 122, 72});
                px(img, 5 + i, 13 - i, {138, 96, 56});
            }
            // Bright steel arrowheads
            rect(img, 11, 2, 3, 2, {236, 244, 255});
            rect(img, 13, 3, 2, 2, {214, 224, 238});
            // Colorful fletching feathers
            rect(img, 2, 11, 3, 3, {255, 214, 92});
            rect(img, 4, 12, 3, 2, {92, 248, 224});
            outline(img);
            upload(ammoTex, img);
        }
        // Unlit Armor Knight Statue (ASCII-inspired medieval plate sentinel on stone plinth)
        {
            sf::Image img({24, 34}, sf::Color::Transparent);
            // Stone plinth
            rect(img, 3, 28, 18, 5, {72, 72, 82});
            rect(img, 4, 27, 16, 2, {118, 118, 132});
            // Greaves / legs
            rect(img, 7, 20, 4, 8, {86, 92, 106});
            rect(img, 13, 20, 4, 8, {86, 92, 106});
            px(img, 8, 21, {146, 156, 174}); px(img, 14, 21, {146, 156, 174});
            // Cuirass + tabard + belt
            rect(img, 6, 12, 12, 9, {98, 106, 122});
            rect(img, 10, 14, 4, 10, {118, 38, 46});
            rect(img, 6, 18, 12, 2, {68, 52, 38});
            px(img, 11, 18, {214, 174, 82});
            // Pauldrons
            rect(img, 3, 11, 5, 5, {118, 128, 146});
            rect(img, 16, 11, 5, 5, {118, 128, 146});
            rect(img, 4, 11, 3, 1, {178, 188, 208});
            rect(img, 17, 11, 3, 1, {178, 188, 208});
            // Greathelm + visor slit + crest plume
            rect(img, 8, 4, 8, 8, {108, 116, 134});
            rect(img, 9, 3, 6, 2, {164, 174, 196});
            rect(img, 9, 7, 6, 2, {22, 20, 28}); // dark unlit visor (animated eyes drawn live!)
            rect(img, 11, 1, 2, 3, {142, 42, 52}); // crest plume
            // Planted broadsword in front
            rect(img, 19, 14, 2, 14, {176, 188, 206});
            rect(img, 17, 14, 6, 2, {196, 164, 78});
            outline(img, {16, 16, 22, 235});
            uploadRealistic(knightStatueTex, img, {186, 202, 228}, 0.24f, 901);
        }
        // Tall Library Bookshelf
        {
            sf::Image img({28, 32}, sf::Color::Transparent);
            rect(img, 2, 2, 24, 28, {78, 48, 30});
            rect(img, 4, 4, 20, 6, {34, 22, 18});
            rect(img, 4, 12, 20, 6, {34, 22, 18});
            rect(img, 4, 20, 20, 6, {34, 22, 18});
            const sf::Color cols[] = {{156, 48, 52}, {52, 108, 128}, {178, 142, 62}, {92, 68, 132}, {78, 124, 72}};
            for (int row = 0; row < 3; ++row) {
                for (int b = 0; b < 6; ++b) {
                    const int bx = 5 + b * 3;
                    const int by = 5 + row * 8;
                    if (row == 1 && b == 4) continue; // gap!
                    rect(img, bx, by, 2, 5, cols[(row * 2 + b) % 5]);
                    px(img, bx, by + 1, {236, 214, 162});
                }
            }
            outline(img);
            upload(bookshelfTex, img);
        }
        // Oak Dining / Study Table with Candle Stub
        {
            sf::Image img({32, 20}, sf::Color::Transparent);
            rect(img, 2, 12, 4, 7, {62, 38, 22});
            rect(img, 26, 12, 4, 7, {62, 38, 22});
            rect(img, 1, 4, 30, 9, {98, 64, 38});
            rect(img, 2, 5, 28, 7, {124, 82, 48});
            rect(img, 11, 5, 10, 8, {128, 36, 46}); // crimson runner
            rect(img, 12, 11, 8, 2, {196, 158, 72}); // gold trim
            // Brass candle stub (animated flame stamped live!)
            rect(img, 15, 2, 2, 4, {242, 232, 206});
            rect(img, 14, 5, 4, 1, {196, 158, 72});
            outline(img);
            upload(tableTex, img);
        }
        // Swaying Velvet Heraldic Banner
        {
            sf::Image img({16, 28}, sf::Color::Transparent);
            rect(img, 1, 2, 14, 2, {196, 158, 72});
            rect(img, 3, 4, 10, 18, {124, 32, 44});
            rect(img, 4, 5, 8, 16, {154, 42, 54});
            rect(img, 7, 8, 2, 8, {224, 186, 86});
            rect(img, 5, 10, 6, 2, {224, 186, 86});
            rect(img, 3, 22, 4, 4, {124, 32, 44});
            rect(img, 9, 22, 4, 4, {124, 32, 44});
            outline(img);
            upload(bannerTex, img);
        }
        // Crypt Stone Sarcophagus
        {
            sf::Image img({30, 18}, sf::Color::Transparent);
            rect(img, 2, 5, 26, 11, {68, 70, 80});
            rect(img, 3, 3, 24, 8, {104, 108, 120});
            rect(img, 5, 4, 20, 4, {136, 140, 154});
            rect(img, 14, 4, 2, 7, {72, 78, 92});
            rect(img, 11, 6, 8, 2, {72, 78, 92});
            px(img, 15, 6, {118, 242, 224});
            outline(img);
            upload(sarcophagusTex, img);
        }
        // Victorian Grandfather Clock (swinging brass pendulum rendered live!)
        {
            sf::Image img({18, 32}, sf::Color::Transparent);
            rect(img, 3, 3, 12, 27, {82, 48, 28});
            rect(img, 2, 2, 14, 3, {116, 72, 42});
            rect(img, 2, 28, 14, 3, {116, 72, 42});
            // Clock dial
            rect(img, 5, 6, 8, 7, {238, 226, 198});
            rect(img, 4, 7, 1, 5, {196, 158, 72});
            rect(img, 13, 7, 1, 5, {196, 158, 72});
            px(img, 9, 9, {28, 24, 32}); px(img, 9, 8, {28, 24, 32}); px(img, 10, 9, {28, 24, 32});
            // Dark pendulum glass window
            rect(img, 6, 15, 6, 12, {22, 18, 28});
            outline(img);
            upload(clockTex, img);
        }
        // Manor Lore Journal Scroll
        {
            sf::Image img({16, 16}, sf::Color::Transparent);
            rect(img, 3, 3, 10, 11, {238, 220, 174});
            rect(img, 4, 5, 8, 1, {96, 74, 52});
            rect(img, 4, 7, 7, 1, {96, 74, 52});
            rect(img, 4, 9, 8, 1, {96, 74, 52});
            rect(img, 9, 11, 3, 3, {178, 38, 46}); // wax seal
            outline(img);
            upload(loreNoteTex, img);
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
