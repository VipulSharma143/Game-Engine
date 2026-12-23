// Shaded, multi-part animated first-person weapon models and gloved hands for FunkShot.
#include "game/Hud.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace game {
namespace {

std::uint32_t scale_px(std::uint32_t c, double f) noexcept {
    return ge::pack_rgb(static_cast<unsigned>(std::clamp(ge::red_of(c) * f, 0.0, 255.0)),
                        static_cast<unsigned>(std::clamp(ge::green_of(c) * f, 0.0, 255.0)),
                        static_cast<unsigned>(std::clamp(ge::blue_of(c) * f, 0.0, 255.0)));
}

void shaded_box(ge::Framebuffer& fb, int x0, int y0, int x1, int y1, std::uint32_t base, bool vertical_cyl = false) {
    if (x1 <= x0 || y1 <= y0) return;
    const double span_x = std::max(1, x1 - x0);
    const double span_y = std::max(1, y1 - y0);
    for (int y = std::max(0, y0); y < std::min(fb.height(), y1); ++y) {
        const double ny = (y - y0) / span_y;
        for (int x = std::max(0, x0); x < std::min(fb.width(), x1); ++x) {
            const double nx = (x - x0) / span_x;
            double lit = vertical_cyl ? (0.55 + 0.65 * std::sin(nx * 3.14159265)) : (1.16 - 0.38 * ny - 0.14 * nx);
            if (x == x0 || y == y0) lit *= 1.15;
            if (x == x1 - 1 || y == y1 - 1) lit *= 0.68;
            fb.set_pixel(x, y, scale_px(base, lit));
        }
    }
}

void shaded_disc(ge::Framebuffer& fb, int cx, int cy, int r, std::uint32_t inner, std::uint32_t outer) {
    for (int y = -r; y <= r; ++y) {
        for (int x = -r; x <= r; ++x) {
            const int d2 = x * x + y * y;
            if (d2 > r * r) continue;
            const double t = std::sqrt(static_cast<double>(d2)) / std::max(1, r);
            const unsigned red = static_cast<unsigned>(ge::red_of(inner) * (1.0 - t) + ge::red_of(outer) * t);
            const unsigned grn = static_cast<unsigned>(ge::green_of(inner) * (1.0 - t) + ge::green_of(outer) * t);
            const unsigned blu = static_cast<unsigned>(ge::blue_of(inner) * (1.0 - t) + ge::blue_of(outer) * t);
            fb.set_pixel(cx + x, cy + y, ge::pack_rgb(red, grn, blu));
        }
    }
}

void draw_gloved_hand(ge::Framebuffer& fb, int cx, int cy, int w, int h, std::uint32_t glove, std::uint32_t cuff) {
    shaded_box(fb, cx - w / 2, cy, cx + w / 2, cy + h, glove, true);
    shaded_box(fb, cx - w / 2 - 2, cy + h - 6, cx + w / 2 + 2, fb.height(), cuff, true);
}

void draw_muzzle_star(ge::Framebuffer& fb, int cx, int cy, int r, std::uint32_t outer, std::uint32_t inner) {
    shaded_disc(fb, cx, cy, r, inner, outer);
    for (int d = -r - 4; d <= r + 4; ++d) {
        fb.set_pixel(cx + d, cy, inner);
        fb.set_pixel(cx, cy + d, inner);
        if (std::abs(d) <= r) {
            fb.set_pixel(cx + d, cy + d, outer);
            fb.set_pixel(cx + d, cy - d, outer);
        }
    }
}

}  // namespace

void draw_weapon_view(ge::Framebuffer& fb, double flash, bool reloading, int weapon) {
    HudData fallback;
    fallback.weapon = weapon;
    fallback.weapon_flash = flash;
    fallback.weapon_recoil = flash;
    fallback.weapon_slide = flash;
    fallback.reloading = reloading;
    fallback.reload_fraction = reloading ? 0.5 : 0.0;
    draw_animated_weapon_view(fb, fallback);
}

void draw_animated_weapon_view(ge::Framebuffer& fb, const HudData& d) {
    const int w = fb.width(), h = fb.height();
    const double bob_x = std::sin(d.walk_bob) * 5.0;
    const double bob_y = std::fabs(std::cos(d.walk_bob)) * 4.0;

    double reload_x = 0.0, reload_y = 0.0, mag_drop = 0.0, pump_shift = 0.0;
    if (d.reloading) {
        const double p = std::clamp(d.reload_fraction, 0.0, 1.0);
        if (p < 0.30) {
            const double t = p / 0.30;
            reload_x = -12.0 * t;
            reload_y = 18.0 * t;
            mag_drop = 22.0 * t;
        } else if (p < 0.72) {
            const double t = (p - 0.30) / 0.42;
            reload_x = -12.0;
            reload_y = 18.0 - 4.0 * std::sin(t * 3.14159);
            mag_drop = 22.0 * (1.0 - t);
        } else {
            const double t = (p - 0.72) / 0.28;
            reload_x = -12.0 * (1.0 - t);
            reload_y = 18.0 * (1.0 - t) - 5.0 * std::sin(t * 3.14159);
            pump_shift = 8.0 * std::sin(t * 3.14159);
        }
    }

    const int cx = w / 2 + static_cast<int>(bob_x + reload_x);
    const int kick_y = static_cast<int>(d.weapon_recoil * 11.0 + bob_y + reload_y);
    const int base = h + kick_y;

    const std::uint32_t dark_steel = ge::pack_rgb(56, 60, 70);
    const std::uint32_t mid_steel = ge::pack_rgb(104, 110, 124);
    const std::uint32_t bright_steel = ge::pack_rgb(165, 174, 190);
    const std::uint32_t polymer = ge::pack_rgb(36, 38, 44);
    const std::uint32_t glove = ge::pack_rgb(64, 56, 52);
    const std::uint32_t cuff = ge::pack_rgb(42, 48, 58);
    const std::uint32_t glow_col = d.overcharge_seconds > 0.0 ? ge::pack_rgb(110, 235, 255) : ge::pack_rgb(255, 200, 80);
    const std::uint32_t flash_outer = d.overcharge_seconds > 0.0 ? ge::pack_rgb(80, 200, 255) : ge::pack_rgb(255, 175, 55);
    const std::uint32_t flash_inner = ge::pack_rgb(255, 255, 230);

    switch (d.weapon) {
        case 1: {  // Combat Shotgun: twin cylinders, pump hand, vented rib
            const int pump = static_cast<int>(pump_shift + d.weapon_slide * 6.0);
            shaded_box(fb, cx - 18, base - 26, cx + 18, h + 16, ge::pack_rgb(122, 76, 42));  // walnut stock
            shaded_box(fb, cx - 14, base - 48, cx - 2, base - 24, dark_steel, true);
            shaded_box(fb, cx + 2, base - 48, cx + 14, base - 24, dark_steel, true);
            shaded_box(fb, cx - 3, base - 49, cx + 3, base - 24, mid_steel);                 // center sight rib
            shaded_box(fb, cx - 17, base - 34 + pump, cx + 17, base - 24 + pump, polymer, true);
            draw_gloved_hand(fb, cx - 10, base - 25 + pump, 16, 20, glove, cuff);
            if (d.overcharge_seconds > 0.0) shaded_box(fb, cx - 2, base - 44, cx + 2, base - 30, glow_col);
            if (d.weapon_flash > 0.35) {
                draw_muzzle_star(fb, cx - 8, base - 52, 10, flash_outer, flash_inner);
                draw_muzzle_star(fb, cx + 8, base - 52, 10, flash_outer, flash_inner);
            }
            break;
        }
        case 2: {  // Rotary Chaingun: 4 orbiting shaded barrels + feed belt
            const int spin = static_cast<int>(std::sin(d.weapon_spin) * 3.0);
            shaded_box(fb, cx - 22, base - 24, cx + 22, h + 16, polymer);
            shaded_box(fb, cx - 18, base - 42, cx + 18, base - 22, dark_steel, true);
            for (int b = 0; b < 4; ++b) {
                const double a = d.weapon_spin + b * 1.5707963;
                const int bx = cx + static_cast<int>(std::cos(a) * 11.0);
                const int depth_tint = std::sin(a) > 0.0 ? 1 : 0;
                shaded_box(fb, bx - 3, base - 54, bx + 3, base - 22, depth_tint ? bright_steel : mid_steel, true);
            }
            shaded_box(fb, cx - 20, base - 36, cx + 20, base - 31, ge::pack_rgb(215, 130, 45), true);  // barrel clamp
            shaded_box(fb, cx - 28, base - 20, cx - 18, base - 10, ge::pack_rgb(190, 155, 55));        // brass belt
            draw_gloved_hand(fb, cx + 16, base - 20, 14, 18, glove, cuff);
            if (d.weapon_flash > 0.25) draw_muzzle_star(fb, cx + spin, base - 58, 9, flash_outer, flash_inner);
            break;
        }
        case 3: {  // Rocket Launcher: titanium launch tube, scope, hazard rings
            shaded_box(fb, cx - 22, base - 40, cx + 22, h + 16, ge::pack_rgb(68, 86, 66), true);
            shaded_box(fb, cx - 19, base - 50, cx + 19, base - 38, mid_steel, true);
            shaded_box(fb, cx - 11, base - 50, cx + 11, base - 43, ge::pack_rgb(18, 20, 24));
            shaded_box(fb, cx - 26, base - 42, cx - 18, base - 26, dark_steel, true);  // side optics
            shaded_disc(fb, cx - 22, base - 34, 3, ge::pack_rgb(130, 255, 140), ge::pack_rgb(30, 110, 45));
            shaded_box(fb, cx - 22, base - 22, cx + 22, base - 17, ge::pack_rgb(200, 60, 48), true);
            draw_gloved_hand(fb, cx, base - 18, 18, 18, glove, cuff);
            if (d.weapon_flash > 0.4) draw_muzzle_star(fb, cx, base - 55, 13, ge::pack_rgb(255, 140, 40), flash_inner);
            break;
        }
        default: {  // Tactical Pistol: blowback slide, sight post, magazine swap
            const int slide = static_cast<int>(d.weapon_slide * 7.0);
            if (mag_drop > 1.0) shaded_box(fb, cx - 4, base - 18 + static_cast<int>(mag_drop), cx + 4, base + 4 + static_cast<int>(mag_drop), mid_steel);
            shaded_box(fb, cx - 9, base - 26, cx + 9, h + 16, polymer);
            draw_gloved_hand(fb, cx, base - 20, 20, 20, glove, cuff);
            shaded_box(fb, cx - 7, base - 44 + slide, cx + 7, base - 24 + slide, mid_steel, true);
            if (slide > 2) shaded_box(fb, cx + 1, base - 36 + slide, cx + 6, base - 30 + slide, bright_steel);  // ejection port
            shaded_box(fb, cx - 2, base - 47 + slide, cx + 2, base - 44 + slide, glow_col);  // tritium front sight
            if (d.weapon_flash > 0.45) draw_muzzle_star(fb, cx, base - 50, 9, flash_outer, flash_inner);
            break;
        }
    }
}

}  // namespace game
