#include "game/Hud.hpp"

#include "engine/optimized/OptimizedRoutines.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "engine/renderer/TextRenderer.hpp"

namespace game {
namespace {

void fill_rect(ge::Framebuffer& fb, int x0, int y0, int x1, int y1, std::uint32_t c) {
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) fb.set_pixel(x, y, c);
}

void fill_disc(ge::Framebuffer& fb, int cx, int cy, int r, std::uint32_t c) {
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x)
            if (x * x + y * y <= r * r) fb.set_pixel(cx + x, cy + y, c);
}

}  // namespace

void draw_weapon_view(ge::Framebuffer& fb, double flash, bool reloading, int weapon) {
    const int w = fb.width(), h = fb.height();
    const int cx = w / 2;
    const std::uint32_t metal = ge::pack_rgb(70, 72, 80), light = ge::pack_rgb(120, 124, 135), dark = ge::pack_rgb(55, 57, 64);
    const std::uint32_t flash_outer = ge::pack_rgb(255, 210, 90), flash_inner = ge::pack_rgb(255, 255, 220);
    switch (weapon) {
        case 1: {  // shotgun: two fat barrels over a wooden pump grip
            const int kick = static_cast<int>(flash * 12.0) + (reloading ? 18 : 0);
            const int base = h + kick;
            fill_rect(fb, cx - 18, base - 22, cx + 18, h, ge::pack_rgb(120, 78, 42));            // wooden stock
            fill_rect(fb, cx - 18, base - 22, cx + 18, base - 20, ge::pack_rgb(170, 120, 70));
            fill_rect(fb, cx - 14, base - 46, cx - 2, base - 22, dark);                           // left barrel
            fill_rect(fb, cx + 2, base - 46, cx + 14, base - 22, dark);                           // right barrel
            fill_rect(fb, cx - 14, base - 46, cx - 12, base - 22, light);
            fill_rect(fb, cx + 2, base - 46, cx + 4, base - 22, light);
            fill_rect(fb, cx - 16, base - 32, cx + 16, base - 26, metal);                         // pump band
            if (flash > 0.4) {
                fill_disc(fb, cx - 8, base - 50, 10, flash_outer);
                fill_disc(fb, cx + 8, base - 50, 10, flash_outer);
                fill_disc(fb, cx, base - 52, 8, flash_inner);
            }
            break;
        }
        case 2: {  // chaingun: a bundle of barrels that shakes while firing
            const int shake = flash > 0.3 ? static_cast<int>(flash * 4.0) % 2 : 0;
            const int base = h + (reloading ? 18 : 0);
            fill_rect(fb, cx - 16, base - 20, cx + 16, h, metal);
            fill_rect(fb, cx - 16, base - 20, cx + 16, base - 18, light);
            for (int b = 0; b < 3; ++b) {
                const int bx = cx - 12 + b * 9 + shake;
                fill_rect(fb, bx, base - 44, bx + 6, base - 20, b % 2 ? dark : ge::pack_rgb(90, 92, 102));
                fill_rect(fb, bx, base - 44, bx + 2, base - 20, light);
            }
            fill_rect(fb, cx - 16, base - 34, cx + 16, base - 30, ge::pack_rgb(200, 120, 40));    // orange ring
            if (flash > 0.3) {
                fill_disc(fb, cx + shake * 3 - 3, base - 48, 5, flash_outer);
                fill_disc(fb, cx + shake * 3 + 3, base - 49, 3, flash_inner);
            }
            break;
        }
        case 3: {  // rocket launcher: a wide tube on the shoulder
            const int kick = static_cast<int>(flash * 8.0) + (reloading ? 16 : 0);
            const int base = h + kick;
            fill_rect(fb, cx - 20, base - 36, cx + 20, h, ge::pack_rgb(60, 80, 62));              // green tube
            fill_rect(fb, cx - 20, base - 36, cx + 20, base - 33, ge::pack_rgb(110, 140, 112));
            fill_rect(fb, cx - 16, base - 44, cx + 16, base - 36, dark);                          // muzzle ring
            fill_rect(fb, cx - 10, base - 44, cx + 10, base - 40, ge::pack_rgb(20, 20, 24));      // dark opening
            fill_rect(fb, cx - 20, base - 20, cx + 20, base - 17, ge::pack_rgb(200, 60, 50));     // red band
            if (flash > 0.5) {
                fill_disc(fb, cx, base - 48, 13, ge::pack_rgb(255, 150, 50));
                fill_disc(fb, cx, base - 48, 7, flash_inner);
            }
            break;
        }
        default: {  // pistol
            const int kick = static_cast<int>(flash * 6.0) + (reloading ? 14 : 0);
            const int base = h + kick;
            fill_rect(fb, cx - 14, base - 22, cx + 14, h, metal);                                  // body
            fill_rect(fb, cx - 14, base - 22, cx + 14, base - 20, light);                          // top highlight
            fill_rect(fb, cx - 4, base - 40, cx + 4, base - 22, dark);                             // barrel
            fill_rect(fb, cx - 4, base - 40, cx - 2, base - 22, ge::pack_rgb(100, 104, 114));
            if (flash > 0.6) {  // muzzle flash
                fill_disc(fb, cx, base - 44, 7, flash_outer);
                fill_disc(fb, cx, base - 44, 3, flash_inner);
            }
            break;
        }
    }
}

void draw_hud(ge::Framebuffer& fb, const HudData& d) {
    const int w = fb.width(), h = fb.height();
    const std::uint32_t white = ge::pack_rgb(235, 235, 235);
    const std::uint32_t yellow = ge::pack_rgb(250, 220, 90);
    const std::uint32_t red = ge::pack_rgb(255, 70, 60);

    // Crosshair (gap in the middle) and hit marker.
    const int cx = w / 2, cy = h / 2;
    const std::uint32_t cross = d.hit_marker > 0.0 ? red : white;
    for (int i = 3; i <= 6; ++i) {
        fb.set_pixel(cx - i, cy, cross); fb.set_pixel(cx + i, cy, cross);
        fb.set_pixel(cx, cy - i, cross); fb.set_pixel(cx, cy + i, cross);
    }
    if (d.hit_marker > 0.0)
        for (int i = 2; i <= 5; ++i) {
            fb.set_pixel(cx - i, cy - i, red); fb.set_pixel(cx + i, cy - i, red);
            fb.set_pixel(cx - i, cy + i, red); fb.set_pixel(cx + i, cy + i, red);
        }

    char buf[64];
    if (d.stage_count > 1) std::snprintf(buf, sizeof buf, "STAGE %d/%d  WAVE %d", d.stage, d.stage_count, d.wave);
    else std::snprintf(buf, sizeof buf, "WAVE %d", d.wave);
    ge::draw_text_shadowed(fb, 4, 4, buf, yellow);
    std::snprintf(buf, sizeof buf, "TARGETS %d", d.targets_left);
    ge::draw_text_shadowed(fb, 4, 14, buf, white);
    if (d.secrets_total > 0) {
        std::snprintf(buf, sizeof buf, "SECRETS %d/%d", d.secrets_found, d.secrets_total);
        ge::draw_text_shadowed(fb, 4, 24, buf, ge::pack_rgb(180, 210, 255));
    }

    std::snprintf(buf, sizeof buf, "SCORE %05d", d.score);
    ge::draw_text_shadowed(fb, w - ge::text_width(buf) - 4, 4, buf, white);

    // Armor & Health bars above the ammo line.
    if (d.armor > 0) {
        const int bar_w = 60;
        const int filled = d.max_armor > 0 ? std::clamp(d.armor * bar_w / d.max_armor, 0, bar_w) : 0;
        const std::uint32_t armor_col = ge::pack_rgb(90, 175, 255);
        std::snprintf(buf, sizeof buf, "ARMOR %d", d.armor);
        ge::draw_text_shadowed(fb, 4, h - 50, buf, armor_col);
        fill_rect(fb, 4, h - 40, 4 + bar_w, h - 37, ge::pack_rgb(30, 35, 45));
        fill_rect(fb, 4, h - 40, 4 + filled, h - 37, armor_col);
    }
    if (d.overcharge_seconds > 0.0) {
        std::snprintf(buf, sizeof buf, "2X OVERCHARGE %.1FS", d.overcharge_seconds);
        ge::draw_text_shadowed(fb, (w - ge::text_width(buf)) / 2, 14, buf, ge::pack_rgb(255, 220, 70));
    }
    {
        const int bar_w = 60;
        const int filled = d.max_health > 0 ? std::clamp(d.health * bar_w / d.max_health, 0, bar_w) : 0;
        const std::uint32_t colour = d.health > 50 ? ge::pack_rgb(80, 220, 90) : d.health > 25 ? ge::pack_rgb(240, 200, 60) : ge::pack_rgb(240, 60, 50);
        std::snprintf(buf, sizeof buf, "HEALTH %d", d.health);
        ge::draw_text_shadowed(fb, 4, h - 34, buf, colour);
        fill_rect(fb, 4, h - 24, 4 + bar_w, h - 20, ge::pack_rgb(40, 40, 40));
        fill_rect(fb, 4, h - 24, 4 + filled, h - 20, colour);
    }
    if (d.keys > 0) {
        std::snprintf(buf, sizeof buf, "KEYS %d", d.keys);
        ge::draw_text_shadowed(fb, (w - ge::text_width(buf)) / 2, 4, buf, ge::pack_rgb(110, 180, 255));
    }

    // Weapon bar: slot numbers 1-4, owned ones lit, the one in hand highlighted.
    const int wy = d.armor > 0 ? h - 74 : h - 58;
    for (int i = 0; i < 4; ++i) {
        const bool owned = ((d.owned_weapons >> static_cast<unsigned>(i)) & 1u) != 0;
        const bool current = i == d.weapon;
        const int x = 4 + i * 14;
        fill_rect(fb, x, wy, x + 12, wy + 12, current ? yellow : owned ? ge::pack_rgb(90, 96, 110) : ge::pack_rgb(35, 36, 42));
        char digit[2] = {static_cast<char>('1' + i), 0};
        ge::draw_text(fb, x + 4, wy + 2, digit, current ? ge::pack_rgb(20, 20, 20) : owned ? white : ge::pack_rgb(80, 82, 90));
    }
    ge::draw_text_shadowed(fb, 4, wy + 14, d.weapon_name, yellow);

    if (d.reloading) {
        ge::draw_text_shadowed(fb, 4, h - 12, "RELOADING", red);
        const int bar = static_cast<int>(d.reload_fraction * 40.0);
        fill_rect(fb, 4, h - 18, 4 + 40, h - 15, ge::pack_rgb(40, 40, 40));
        fill_rect(fb, 4, h - 18, 4 + bar, h - 15, yellow);
    } else if (d.reserve < 0) {
        std::snprintf(buf, sizeof buf, "AMMO %02d/%02d", d.ammo, d.magazine);
        ge::draw_text_shadowed(fb, 4, h - 12, buf, d.ammo <= 3 ? red : white);
    } else {
        std::snprintf(buf, sizeof buf, "AMMO %02d  RESERVE %d", d.ammo, d.reserve);
        ge::draw_text_shadowed(fb, 4, h - 12, buf, d.ammo + d.reserve <= 3 ? red : white);
    }

    if (d.between_waves) {
        const char* msg = "WAVE CLEARED!";
        ge::draw_text_shadowed(fb, (w - ge::text_width(msg, 2)) / 2, h / 4, msg, yellow, 2);
    }

    // Event feed, newest at the bottom, right-aligned above the ammo line.
    int fy = h - 12 - 10 * static_cast<int>(d.feed.size());
    for (const std::string& line : d.feed) {
        ge::draw_text_shadowed(fb, w - ge::text_width(line) - 4, fy, line, ge::pack_rgb(190, 230, 255));
        fy += 10;
    }

    if (d.debug) {
        std::snprintf(buf, sizeof buf, "FPS %.0f  %.1f MS", d.fps, d.frame_ms);
        ge::draw_text_shadowed(fb, w - ge::text_width(buf) - 4, 16, buf, ge::pack_rgb(120, 255, 120));
        std::snprintf(buf, sizeof buf, "ENTITIES %zu", d.entities);
        ge::draw_text_shadowed(fb, w - ge::text_width(buf) - 4, 26, buf, ge::pack_rgb(120, 255, 120));
        std::snprintf(buf, sizeof buf, "FOG: %s", d.backend);
        ge::draw_text_shadowed(fb, w - ge::text_width(buf) - 4, 36, buf, ge::pack_rgb(120, 255, 120));
    }
}

namespace {

void dim(ge::Framebuffer& fb, int percent) {
    for (std::uint32_t& px : fb.pixels())
        px = ge::pack_rgb(ge::red_of(px) * static_cast<unsigned>(percent) / 100, ge::green_of(px) * static_cast<unsigned>(percent) / 100,
                          ge::blue_of(px) * static_cast<unsigned>(percent) / 100);
}

void centered(ge::Framebuffer& fb, int y, const std::string& text, std::uint32_t color, int scale = 1) {
    ge::draw_text_shadowed(fb, (fb.width() - ge::text_width(text, scale)) / 2, y, text, color, scale);
}

}  // namespace

void draw_menu_screen(ge::Framebuffer& fb, const HudData& d) {
    dim(fb, 45);
    const int h = fb.height();
    centered(fb, h / 5, "FUNKSHOT", ge::pack_rgb(250, 220, 90), 3);
    centered(fb, h / 5 + 32, "TARGET RANGE", ge::pack_rgb(235, 235, 235), 2);
    centered(fb, h / 2 - 4, std::string("LEVEL: ") + d.level_name, ge::pack_rgb(190, 230, 255));
    char buf[48];
    std::snprintf(buf, sizeof buf, "CLEAR %d WAVES TO WIN", d.waves_to_win);
    centered(fb, h / 2 + 8, buf, ge::pack_rgb(190, 230, 255));
    centered(fb, h * 3 / 4 - 6, "PRESS ENTER OR CLICK TO START", ge::pack_rgb(120, 255, 120));
    centered(fb, h * 3 / 4 + 6, "Q QUIT", ge::pack_rgb(200, 200, 200));
}

void draw_pause_screen(ge::Framebuffer& fb) {
    dim(fb, 40);
    const int h = fb.height();
    centered(fb, h / 3, "PAUSED", ge::pack_rgb(250, 220, 90), 3);
    centered(fb, h / 2 + 8, "ESC OR ENTER RESUME", ge::pack_rgb(235, 235, 235));
    centered(fb, h / 2 + 20, "Q QUIT", ge::pack_rgb(200, 200, 200));
}

void draw_intermission_screen(ge::Framebuffer& fb, const HudData& d) {
    dim(fb, 38);
    const int h = fb.height();
    centered(fb, h / 5, "STAGE CLEAR!", ge::pack_rgb(250, 220, 90), 2);
    char buf[64];
    std::snprintf(buf, sizeof buf, "STAGE %d OF %d: %s", d.stage, d.stage_count, d.level_name);
    centered(fb, h / 5 + 24, buf, ge::pack_rgb(190, 230, 255));
    std::snprintf(buf, sizeof buf, "SCORE %05d", d.score);
    centered(fb, h / 2 - 8, buf, ge::pack_rgb(235, 235, 235), 2);
    if (d.secrets_total > 0) {
        std::snprintf(buf, sizeof buf, "SECRETS %d OF %d", d.secrets_found, d.secrets_total);
        centered(fb, h / 2 + 12, buf, ge::pack_rgb(180, 210, 255));
    }
    centered(fb, h * 3 / 4 - 6, "ENTER NEXT STAGE", ge::pack_rgb(120, 255, 120));
    centered(fb, h * 3 / 4 + 6, "Q QUIT", ge::pack_rgb(200, 200, 200));
}

void draw_victory_screen(ge::Framebuffer& fb, const HudData& d) {
    dim(fb, 40);
    const int h = fb.height();
    centered(fb, h / 5, "YOU WIN!", ge::pack_rgb(250, 220, 90), 3);
    char buf[64];
    std::snprintf(buf, sizeof buf, "SCORE %05d", d.score);
    centered(fb, h / 2 - 14, buf, ge::pack_rgb(235, 235, 235), 2);
    const unsigned accuracy = d.shots == 0 ? 0 : (d.hits * 100u) / d.shots;
    std::snprintf(buf, sizeof buf, "ACCURACY %u%%  %u OF %u SHOTS", accuracy, d.hits, d.shots);
    centered(fb, h / 2 + 8, buf, ge::pack_rgb(190, 230, 255));
    centered(fb, h * 3 / 4 - 6, "ENTER PLAY AGAIN", ge::pack_rgb(120, 255, 120));
    centered(fb, h * 3 / 4 + 6, "Q QUIT", ge::pack_rgb(200, 200, 200));
}

void draw_gameover_screen(ge::Framebuffer& fb, const HudData& d) {
    dim(fb, 35);
    const int h = fb.height();
    centered(fb, h / 5, "YOU DIED", ge::pack_rgb(255, 70, 60), 3);
    char buf[64];
    std::snprintf(buf, sizeof buf, "SCORE %05d  WAVE %d", d.score, d.wave);
    centered(fb, h / 2 - 6, buf, ge::pack_rgb(235, 235, 235), 1);
    centered(fb, h * 3 / 4 - 6, "ENTER TRY AGAIN", ge::pack_rgb(120, 255, 120));
    centered(fb, h * 3 / 4 + 6, "Q QUIT", ge::pack_rgb(200, 200, 200));
}

// Both flashes are a per-channel scale and add over the whole frame: one NASM/C++ kernel call (ge::opt::tint).
void tint_red(ge::Framebuffer& fb, double amount) {
    const unsigned add = static_cast<unsigned>(std::clamp(amount, 0.0, 1.0) * 110.0);
    const unsigned dim = (200u - add / 2) * 256u / 200u;  // green and blue keep (200 - add/2)/200 of their value
    const auto p = ge::opt::make_tint_params(256, dim, dim, add, 0, 0);
    ge::opt::tint(fb.pixels().data(), fb.pixels().size(), p);
}

void tint_warm(ge::Framebuffer& fb, double amount) {
    const unsigned a = static_cast<unsigned>(std::clamp(amount, 0.0, 1.0) * 90.0);
    const auto p = ge::opt::make_tint_params(256, 256, (200u - a / 2) * 256u / 200u, a, a * 6 / 10, 0);
    ge::opt::tint(fb.pixels().data(), fb.pixels().size(), p);
}

}  // namespace game
