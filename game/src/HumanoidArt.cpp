// High-detail procedural shaded humanoid sprites for all six enemy kinds across four
// combat poses (WalkA, WalkB, Attack, Hurt) plus collapsed corpse silhouettes.
#include "game/SpriteArt.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "engine/renderer/Framebuffer.hpp"

namespace game {
namespace {

struct Palette {
    std::uint32_t skin, armor, armor_dark, visor, pants, gun, accent, outline;
};

Palette palette_for(ge::EnemyKind kind) noexcept {
    switch (kind) {
        case ge::EnemyKind::Grunt:
            return {ge::pack_rgb(205, 152, 118), ge::pack_rgb(175, 48, 44), ge::pack_rgb(108, 26, 26),
                    ge::pack_rgb(255, 225, 70), ge::pack_rgb(72, 56, 86), ge::pack_rgb(80, 84, 94),
                    ge::pack_rgb(220, 120, 60), ge::pack_rgb(20, 12, 14)};
        case ge::EnemyKind::Gunner:
            return {ge::pack_rgb(180, 140, 115), ge::pack_rgb(66, 94, 152), ge::pack_rgb(38, 56, 96),
                    ge::pack_rgb(255, 165, 38), ge::pack_rgb(52, 60, 80), ge::pack_rgb(58, 62, 72),
                    ge::pack_rgb(120, 165, 230), ge::pack_rgb(16, 18, 26)};
        case ge::EnemyKind::Brute:
            return {ge::pack_rgb(145, 92, 115), ge::pack_rgb(138, 86, 165), ge::pack_rgb(78, 44, 98),
                    ge::pack_rgb(255, 58, 40), ge::pack_rgb(62, 42, 74), ge::pack_rgb(155, 115, 55),
                    ge::pack_rgb(235, 220, 190), ge::pack_rgb(20, 10, 24)};
        case ge::EnemyKind::Skitter:
            return {ge::pack_rgb(70, 175, 125), ge::pack_rgb(48, 138, 98), ge::pack_rgb(24, 78, 56),
                    ge::pack_rgb(255, 55, 45), ge::pack_rgb(32, 84, 64), ge::pack_rgb(170, 225, 195),
                    ge::pack_rgb(90, 240, 170), ge::pack_rgb(12, 24, 18)};
        case ge::EnemyKind::Boss:
            return {ge::pack_rgb(165, 52, 58), ge::pack_rgb(158, 36, 48), ge::pack_rgb(82, 18, 30),
                    ge::pack_rgb(255, 235, 110), ge::pack_rgb(52, 22, 32), ge::pack_rgb(90, 86, 98),
                    ge::pack_rgb(255, 178, 58), ge::pack_rgb(18, 8, 14)};
        case ge::EnemyKind::Commando:
            return {ge::pack_rgb(190, 150, 125), ge::pack_rgb(56, 68, 86), ge::pack_rgb(30, 38, 52),
                    ge::pack_rgb(60, 235, 255), ge::pack_rgb(38, 44, 54), ge::pack_rgb(46, 52, 62),
                    ge::pack_rgb(240, 72, 62), ge::pack_rgb(14, 16, 22)};
    }
    return {};
}

std::uint32_t shade_color(std::uint32_t c, double factor) noexcept {
    const unsigned r = static_cast<unsigned>(std::clamp(static_cast<double>(ge::red_of(c)) * factor, 0.0, 255.0));
    const unsigned g = static_cast<unsigned>(std::clamp(static_cast<double>(ge::green_of(c)) * factor, 0.0, 255.0));
    const unsigned b = static_cast<unsigned>(std::clamp(static_cast<double>(ge::blue_of(c)) * factor, 0.0, 255.0));
    return ge::pack_rgb(r, g, b);
}

void put_px(ge::SpriteImage& img, int x, int y, std::uint32_t c) noexcept {
    if (x < 0 || y < 0 || x >= img.width || y >= img.height) return;
    img.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)] = c;
}

void add_outline(ge::SpriteImage& img, std::uint32_t outline) {
    const std::vector<std::uint32_t> src = img.pixels;
    auto alpha_at = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= img.width || y >= img.height) return 0u;
        return src[static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)] >> 24;
    };
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            if (alpha_at(x, y) >= 128u) continue;
            if (alpha_at(x - 1, y) >= 128u || alpha_at(x + 1, y) >= 128u ||
                alpha_at(x, y - 1) >= 128u || alpha_at(x, y + 1) >= 128u) {
                put_px(img, x, y, outline);
            }
        }
    }
}

void draw_ellipse(ge::SpriteImage& img, double cx, double cy, double rx, double ry, std::uint32_t base) {
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - rx - 1)));
    const int x1 = std::min(img.width - 1, static_cast<int>(std::ceil(cx + rx + 1)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - ry - 1)));
    const int y1 = std::min(img.height - 1, static_cast<int>(std::ceil(cy + ry + 1)));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const double nx = (x + 0.5 - cx) / rx;
            const double ny = (y + 0.5 - cy) / ry;
            const double d2 = nx * nx + ny * ny;
            if (d2 > 1.0) continue;
            const double nz = std::sqrt(std::max(0.0, 1.0 - d2));
            const double lit = std::clamp(0.62 + 0.42 * nz - 0.25 * nx - 0.18 * ny, 0.45, 1.28);
            put_px(img, x, y, shade_color(base, lit));
        }
    }
}

void draw_capsule(ge::SpriteImage& img, double x0, double y0, double x1, double y1, double radius, std::uint32_t base) {
    const int minx = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - radius - 1)));
    const int maxx = std::min(img.width - 1, static_cast<int>(std::ceil(std::max(x0, x1) + radius + 1)));
    const int miny = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - radius - 1)));
    const int maxy = std::min(img.height - 1, static_cast<int>(std::ceil(std::max(y0, y1) + radius + 1)));
    const double vx = x1 - x0, vy = y1 - y0;
    const double v2 = vx * vx + vy * vy;
    for (int y = miny; y <= maxy; ++y) {
        for (int x = minx; x <= maxx; ++x) {
            const double px = x + 0.5 - x0, py = y + 0.5 - y0;
            const double t = v2 > 1e-6 ? std::clamp((px * vx + py * vy) / v2, 0.0, 1.0) : 0.0;
            const double dx = px - t * vx, dy = py - t * vy;
            const double d2 = (dx * dx + dy * dy) / (radius * radius);
            if (d2 > 1.0) continue;
            const double nz = std::sqrt(std::max(0.0, 1.0 - d2));
            const double nx = dx / radius;
            const double lit = std::clamp(0.62 + 0.40 * nz - 0.24 * nx, 0.45, 1.25);
            put_px(img, x, y, shade_color(base, lit));
        }
    }
}

}  // namespace

ge::SpriteImage make_humanoid_sprite(ge::EnemyKind kind, int pose) {
    const bool big = (kind == ge::EnemyKind::Brute || kind == ge::EnemyKind::Boss);
    const bool skitter = (kind == ge::EnemyKind::Skitter);
    const int w = big ? 40 : 32;
    const int h = (kind == ge::EnemyKind::Boss) ? 56 : big ? 52 : skitter ? 36 : 48;
    ge::SpriteImage img;
    img.width = w;
    img.height = h;
    img.pixels.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0u);

    const Palette p = palette_for(kind);
    const double cx = w * 0.5 + (pose == 3 ? 2.0 : 0.0);
    const double s = static_cast<double>(h) / 48.0;
    const double leg_shift = (pose == 0) ? 2.5 : (pose == 1) ? -2.5 : 0.0;
    const double arm_lift = (pose == 2) ? -3.5 * s : (pose == 3) ? -2.0 * s : 0.0;
    const double torso_drop = (pose == 2) ? 1.0 * s : 0.0;

    if (skitter) {
        // Crouched fast cyber-stalker with articulated limbs and glowing optics.
        draw_capsule(img, cx - 5, 22, cx - 10, 33 + (pose == 0 ? -2 : 1), 2.1, p.pants);
        draw_capsule(img, cx + 5, 22, cx + 10, 33 + (pose == 1 ? -2 : 1), 2.1, p.pants);
        draw_ellipse(img, cx, 18, 7.5, 5.5, p.armor);
        draw_ellipse(img, cx, 11, 5.2, 4.5, p.armor_dark);
        draw_capsule(img, cx - 7, 17, cx - 12, 24 + arm_lift, 1.8, p.accent);
        draw_capsule(img, cx + 7, 17, cx + 12, 24 + arm_lift, 1.8, p.accent);
        draw_ellipse(img, cx - 2.2, 11, 1.4, 1.1, p.visor);
        draw_ellipse(img, cx + 2.2, 11, 1.4, 1.1, p.visor);
        add_outline(img, p.outline);
        return img;
    }

    // Articulated boots + legs (left & right).
    const double hip_y = 28.0 * s + torso_drop;
    const double foot_y = h - 3.0;
    draw_capsule(img, cx - 4.0 * s, hip_y, cx - 5.2 * s, foot_y - std::max(0.0, leg_shift), 2.7 * s, p.pants);
    draw_capsule(img, cx + 4.0 * s, hip_y, cx + 5.2 * s, foot_y - std::max(0.0, -leg_shift), 2.7 * s, p.pants);
    draw_ellipse(img, cx - 5.3 * s, foot_y - std::max(0.0, leg_shift), 3.1 * s, 1.9 * s, p.armor_dark);
    draw_ellipse(img, cx + 5.3 * s, foot_y - std::max(0.0, -leg_shift), 3.1 * s, 1.9 * s, p.armor_dark);

    // Belt + armored torso + chestplate core/emblem.
    draw_ellipse(img, cx, hip_y - 1.0 * s, 6.2 * s, 2.2 * s, p.armor_dark);
    draw_ellipse(img, cx, 20.5 * s + torso_drop, 7.6 * s, 7.8 * s, p.armor);
    draw_ellipse(img, cx, 19.0 * s + torso_drop, 4.4 * s, 4.2 * s, p.armor_dark);
    if (kind == ge::EnemyKind::Boss || kind == ge::EnemyKind::Commando) {
        draw_ellipse(img, cx, 19.0 * s + torso_drop, 2.0 * s, 2.0 * s, p.accent);
    }

    // Shoulders & arms.
    const double sh_y = 14.5 * s + torso_drop;
    draw_ellipse(img, cx - 8.0 * s, sh_y, 3.2 * s, 2.8 * s, p.armor_dark);
    draw_ellipse(img, cx + 8.0 * s, sh_y, 3.2 * s, 2.8 * s, p.armor_dark);
    draw_capsule(img, cx - 8.0 * s, sh_y, cx - 9.5 * s, 24.5 * s + torso_drop + arm_lift * 0.5, 2.3 * s, p.armor);
    draw_capsule(img, cx + 8.0 * s, sh_y, cx + 6.5 * s, 23.0 * s + torso_drop + arm_lift, 2.4 * s, p.armor);

    // Neck & helmeted humanoid head + visor / horns.
    draw_ellipse(img, cx, 12.2 * s + torso_drop, 2.4 * s, 2.0 * s, p.skin);
    const bool helmeted = (kind == ge::EnemyKind::Gunner || kind == ge::EnemyKind::Commando || kind == ge::EnemyKind::Boss);
    draw_ellipse(img, cx, 8.0 * s + torso_drop, 4.4 * s, 4.7 * s, helmeted ? p.armor_dark : p.skin);
    if (!helmeted) {
        // Helmet brow / hair ridge + eyes.
        draw_ellipse(img, cx, 5.2 * s + torso_drop, 4.3 * s, 2.1 * s, p.armor_dark);
        draw_ellipse(img, cx - 1.5 * s, 8.0 * s + torso_drop, 1.0 * s, 0.8 * s, p.visor);
        draw_ellipse(img, cx + 1.5 * s, 8.0 * s + torso_drop, 1.0 * s, 0.8 * s, p.visor);
    } else {
        // Glowing tactical visor band.
        draw_capsule(img, cx - 2.6 * s, 7.8 * s + torso_drop, cx + 2.6 * s, 7.8 * s + torso_drop, 1.1 * s, p.visor);
    }
    if (kind == ge::EnemyKind::Brute || kind == ge::EnemyKind::Boss) {
        draw_capsule(img, cx - 3.5 * s, 4.5 * s + torso_drop, cx - 7.5 * s, 1.5 * s + torso_drop, 1.3 * s, p.accent);
        draw_capsule(img, cx + 3.5 * s, 4.5 * s + torso_drop, cx + 7.5 * s, 1.5 * s + torso_drop, 1.3 * s, p.accent);
    }

    // Weapon held in right/both hands for ranged enemies.
    if (kind == ge::EnemyKind::Gunner || kind == ge::EnemyKind::Commando || kind == ge::EnemyKind::Boss) {
        const double gy = 22.0 * s + torso_drop + arm_lift;
        draw_capsule(img, cx - 1.0 * s, gy + 1.0 * s, cx + 9.0 * s, gy - 1.0 * s, 1.7 * s, p.gun);
        if (pose == 2) {
            draw_ellipse(img, cx + 9.5 * s, gy - 1.2 * s, 2.8 * s, 2.6 * s, ge::pack_rgb(255, 225, 110));
            draw_ellipse(img, cx + 9.5 * s, gy - 1.2 * s, 1.4 * s, 1.4 * s, ge::pack_rgb(255, 255, 235));
        }
    }
    if (pose == 3) {
        for (std::uint32_t& px : img.pixels)
            if ((px >> 24) >= 128u) px = shade_color(px, 1.35);
    }
    add_outline(img, p.outline);
    return img;
}

ge::SpriteImage make_humanoid_corpse(ge::EnemyKind kind) {
    ge::SpriteImage img;
    img.width = 36;
    img.height = 18;
    img.pixels.assign(static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height), 0u);
    const Palette p = palette_for(kind);
    draw_ellipse(img, 17.5, 12.5, 12.0, 4.0, p.armor_dark);
    draw_ellipse(img, 16.0, 11.5, 8.0, 3.2, p.armor);
    draw_ellipse(img, 7.5, 12.0, 3.4, 2.8, p.skin);
    draw_ellipse(img, 27.5, 13.5, 4.5, 2.4, p.pants);
    add_outline(img, p.outline);
    return img;
}

}  // namespace game
