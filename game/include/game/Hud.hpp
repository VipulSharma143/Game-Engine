#pragma once
// 2D overlay drawn on top of the 3D view: crosshair, counters, banner, weapon, debug text.

#include <cstddef>
#include <string>
#include <vector>

#include "engine/renderer/Framebuffer.hpp"

namespace game {

struct HudData {
    int weapon = 0;                // WeaponId in hand
    const char* weapon_name = "";
    unsigned owned_weapons = 1;    // bit per WeaponId
    int ammo = 0;
    int magazine = 0;
    int reserve = -1;              // spare rounds, -1 = unlimited
    bool reloading = false;
    double reload_fraction = 0.0;  // 0..1 while reloading
    double weapon_flash = 0.0;     // 0..1, recoil and muzzle flash
    double weapon_recoil = 0.0;
    double weapon_slide = 0.0;
    double weapon_spin = 0.0;
    double walk_bob = 0.0;
    double hit_marker = 0.0;       // 0..1, > 0 shows a red hit marker
    int score = 0;
    int health = 100;
    int max_health = 100;
    int armor = 0;
    int max_armor = 100;
    double overcharge_seconds = 0.0;
    int keys = 0;
    int wave = 1;
    int waves_to_win = 3;
    int stage = 1;
    int stage_count = 1;
    int secrets_found = 0;
    int secrets_total = 0;
    unsigned shots = 0;
    unsigned hits = 0;
    const char* level_name = "";
    std::vector<std::string> feed;  // recent event messages, oldest first
    int targets_left = 0;
    bool between_waves = false;
    bool debug = false;
    double fps = 0.0;
    double frame_ms = 0.0;
    std::size_t entities = 0;
    const char* backend = "";
    const char* quality_name = "HIGH";
    bool reflections_on = true;
    bool bloom_on = false;
    bool scan_active = false;
    int menu_row = 0;
    bool menu_controls = false;
};

void draw_weapon_view(ge::Framebuffer& fb, double flash, bool reloading, int weapon = 0);
void draw_animated_weapon_view(ge::Framebuffer& fb, const HudData& hud);
void draw_hud(ge::Framebuffer& fb, const HudData& hud);

// Full-screen overlays: they darken the scene behind them.
void draw_menu_screen(ge::Framebuffer& fb, const HudData& hud);
void draw_pause_screen(ge::Framebuffer& fb);
void draw_pause_screen(ge::Framebuffer& fb, const HudData& hud);
void draw_intermission_screen(ge::Framebuffer& fb, const HudData& hud);
void draw_victory_screen(ge::Framebuffer& fb, const HudData& hud);
void draw_gameover_screen(ge::Framebuffer& fb, const HudData& hud);

// Red flash over the whole view when the player is hit (amount 0..1).
void tint_red(ge::Framebuffer& fb, double amount);
// Warm orange wash for a nearby explosion (amount 0..1).
void tint_warm(ge::Framebuffer& fb, double amount);

}  // namespace game
