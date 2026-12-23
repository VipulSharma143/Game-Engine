// SORTED Studio: standalone Unreal/RE/Decima-inspired diagnostic, render-pass,
// level-audit, and scalability benchmarking tool built strictly on ge_engine.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <queue>
#include <set>
#include <string>
#include <vector>

#include "engine/core/Time.hpp"
#include "engine/platform/FrameDump.hpp"
#include "engine/renderer/Lighting.hpp"
#include "engine/renderer/PostProcess.hpp"
#include "engine/renderer/Quality.hpp"
#include "engine/renderer/Renderer.hpp"
#include "engine/renderer/Scanner.hpp"
#include "engine/resources/AssetPath.hpp"
#include "engine/resources/ResourceManager.hpp"
#include "engine/world/LevelLoader.hpp"

namespace {

namespace fs = std::filesystem;

void print_usage() {
    std::puts(
        "SORTED Studio: engine inspection, render-pass preview & scalability profiler\n"
        "Usage: sorted-studio [options]\n"
        "  --inspect-level NAME|FILE    audit level geometry, reachability, lights, and balance\n"
        "  --render-passes NAME|FILE    render diagnostic passes (depth, lit, bloom, final) to PPM\n"
        "  --out-dir DIR                output directory for --render-passes (default: out/studio)\n"
        "  --quality low|medium|high|ultra  preset for --render-passes (default: ultra)\n"
        "  --benchmark-presets          compare Low/Medium/High/Ultra per-pass CPU timings\n"
        "  --level NAME|FILE            level used by --benchmark-presets (default: built-in)\n"
        "  --assets DIR                 override assets directory\n"
        "  --width N --height N         framebuffer dimensions (default: 320x200)\n"
        "  --frames N                   frames per preset in --benchmark-presets (default: 60)\n"
        "  -h, --help                   show this help");
}

ge::Level load_level_arg(const char* name_or_path, const char* assets_override, const char* argv0, bool& ok) {
    ok = true;
    if (!name_or_path || std::strcmp(name_or_path, "builtin") == 0) return ge::test_level();
    std::optional<fs::path> assets = assets_override ? std::optional<fs::path>(assets_override) : ge::find_assets_dir(argv0);
    std::string error;
    std::optional<ge::Level> loaded;
    if (assets && ge::looks_like_assets_dir(*assets)) {
        ge::ResourceManager rm(*assets);
        loaded = rm.load_level(name_or_path, error);
    } else {
        loaded = ge::load_level_file(name_or_path, error);
    }
    if (!loaded) {
        std::fprintf(stderr, "error: %s\n", error.c_str());
        ok = false;
        return {};
    }
    return *loaded;
}

int inspect_level(const ge::Level& level) {
    const int w = level.map.width(), h = level.map.height();
    int open_cells = 0, doors = 0, locked_doors = 0, secrets = 0;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::uint8_t id = level.map.cell(x, y);
            if (id == 0) ++open_cells;
            else if (id == ge::kDoorId) ++doors;
            else if (id == ge::kLockedDoorId) ++locked_doors;
            else if (id == ge::kSecretWallId) ++secrets;
        }
    }

    std::set<std::pair<int, int>> seen;
    std::queue<std::pair<int, int>> q;
    const std::pair<int, int> start{static_cast<int>(level.spawn.x), static_cast<int>(level.spawn.y)};
    seen.insert(start);
    q.push(start);
    while (!q.empty()) {
        const auto [cx, cy] = q.front();
        q.pop();
        for (const auto& [dx, dy] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
            const int nx = cx + dx, ny = cy + dy;
            const std::uint8_t id = level.map.cell(nx, ny);
            const bool passable = (id == 0 || ge::is_door_wall(id));
            if (passable && seen.insert({nx, ny}).second) q.push({nx, ny});
        }
    }

    int unreachable_entities = 0;
    for (const auto& e : level.enemy_spawns)
        if (!seen.count({static_cast<int>(e.position.x), static_cast<int>(e.position.y)})) ++unreachable_entities;
    for (const auto& p : level.pickups)
        if (!seen.count({static_cast<int>(p.position.x), static_cast<int>(p.position.y)})) ++unreachable_entities;

    std::printf("SORTED Studio Level Audit: %s\n", level.name.c_str());
    std::printf("  dimensions : %dx%d (%d open tiles, theme=%s, waves=%d)\n", w, h, open_cells, level.theme.c_str(), level.waves_to_win);
    std::printf("  doors      : %d standard, %d locked, %d secret push-walls\n", doors, locked_doors, secrets);
    std::printf("  entities   : %zu enemies, %zu targets, %zu pickups, %zu dynamic lights\n",
                level.enemy_spawns.size(), level.target_spawns.size(), level.pickups.size(), level.lights.size());
    std::printf("  reachability: %zu cells reachable from spawn, %d unreachable markers\n", seen.size(), unreachable_entities);
    return unreachable_entities == 0 ? 0 : 2;
}

int render_passes(const ge::Level& level, const fs::path& out_dir, ge::QualityPreset preset, int w, int h) {
    std::error_code ec;
    fs::create_directories(out_dir, ec);

    const ge::TextureSet tex = ge::TextureSet::make_procedural(level.theme);
    std::vector<ge::PointLight> lights;
    for (const auto& l : level.lights) lights.push_back({l.position, 4.8, 0.9, 0xFFFFB860u, 0.0, 0.0});
    if (lights.empty()) lights.push_back({{level.spawn.x + 1.5, level.spawn.y}, 4.5, 0.9, 0xFFFFC070u, 0.0, 0.0});

    const ge::Camera cam = ge::Camera::from_angle(level.spawn, level.spawn_angle, 66.0);
    ge::Renderer renderer;
    renderer.set_textures(&tex);
    renderer.set_lights(lights, 0.0);

    // Pass 1: Depth visualization.
    ge::Framebuffer fb(w, h);
    renderer.set_settings(ge::quality_preset_settings(ge::QualityPreset::Low));
    renderer.set_defer_post_process(true);
    renderer.render(level.map, cam, fb);
    ge::Framebuffer depth_fb(w, h);
    for (int x = 0; x < w; ++x) {
        const double d = renderer.depth()[static_cast<std::size_t>(x)];
        const unsigned v = std::isfinite(d) ? static_cast<unsigned>(std::clamp(255.0 / (1.0 + d * 0.25), 0.0, 255.0)) : 0u;
        depth_fb.fill_column(x, 0, h, ge::pack_rgb(v, v, v));
    }
    if (auto s = ge::write_ppm(depth_fb, (out_dir / "01_depth.ppm").string()); !s) { std::fprintf(stderr, "error: %s\n", s.message.c_str()); return 1; }

    // Pass 2: Pre-PostFX lit scene (reflections + AO + normals + lights + scanner ring).
    ge::TacticalScanner scanner;
    scanner.trigger(level.spawn);
    scanner.step(0.22);
    renderer.set_scanner(&scanner);
    renderer.set_settings(ge::quality_preset_settings(preset));
    renderer.set_defer_post_process(true);
    renderer.render(level.map, cam, fb);
    if (auto s = ge::write_ppm(fb, (out_dir / "02_lit_scene.ppm").string()); !s) { std::fprintf(stderr, "error: %s\n", s.message.c_str()); return 1; }

    // Pass 3: Bloom extract preview.
    ge::PostProcess pp;
    ge::Framebuffer bloom_fb(w, h);
    pp.extract_bloom_preview(fb, bloom_fb);
    if (auto s = ge::write_ppm(bloom_fb, (out_dir / "03_bloom_extract.ppm").string()); !s) { std::fprintf(stderr, "error: %s\n", s.message.c_str()); return 1; }

    // Pass 4: Final post-processed frame.
    renderer.apply_post_process(fb);
    if (auto s = ge::write_ppm(fb, (out_dir / "04_final_postfx.ppm").string()); !s) { std::fprintf(stderr, "error: %s\n", s.message.c_str()); return 1; }

    std::printf("SORTED Studio exported 4 diagnostic passes (%s) to %s\n",
                ge::quality_preset_name(preset), out_dir.string().c_str());
    return 0;
}

int benchmark_presets(const ge::Level& level, int w, int h, int frames) {
    const ge::TextureSet tex = ge::TextureSet::make_procedural(level.theme);
    std::vector<ge::PointLight> lights;
    for (const auto& l : level.lights) lights.push_back({l.position, 4.8, 0.9, 0xFFFFB860u, 0.0, 0.0});
    if (lights.empty()) lights.push_back({{level.spawn.x + 1.5, level.spawn.y}, 4.5, 0.9, 0xFFFFC070u, 0.0, 0.0});

    ge::Framebuffer fb(w, h);
    ge::Renderer renderer;
    renderer.set_textures(&tex);
    renderer.set_lights(lights, 0.0);
    renderer.set_profiling(true);

    std::printf("SORTED Studio Preset Benchmark: %s (%dx%d, %d frames)\n", level.name.c_str(), w, h, frames);
    for (ge::QualityPreset p : {ge::QualityPreset::Low, ge::QualityPreset::Medium, ge::QualityPreset::High, ge::QualityPreset::Ultra}) {
        renderer.set_settings(ge::quality_preset_settings(p));
        double sum_floor = 0.0, sum_wall = 0.0, sum_refl = 0.0, sum_post = 0.0, sum_total = 0.0;
        std::uint64_t hash = 0;
        for (int i = 0; i < frames; ++i) {
            const ge::Camera cam = ge::Camera::from_angle(level.spawn, level.spawn_angle + i * 0.03, 66.0);
            renderer.render(level.map, cam, fb);
            const ge::RenderTimings& t = renderer.timings();
            sum_floor += t.floor_ms;
            sum_wall += t.walls_ms;
            sum_refl += t.reflections_ms;
            sum_post += t.postfx_ms;
            sum_total += t.total_ms;
            hash = hash * 1099511628211ull + fb.checksum();
        }
        const double inv = 1.0 / static_cast<double>(frames);
        std::printf("  %-6s: total %.3f ms (floor %.3f | walls %.3f | refl %.3f | postfx %.3f) checksum=%016llx\n",
                    ge::quality_preset_name(p), sum_total * inv, sum_floor * inv, sum_wall * inv,
                    sum_refl * inv, sum_post * inv, static_cast<unsigned long long>(hash));
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    enum class Mode { None, Inspect, Passes, Benchmark } mode = Mode::None;
    const char* level_arg = nullptr;
    const char* assets_dir = nullptr;
    fs::path out_dir = "out/studio";
    ge::QualityPreset preset = ge::QualityPreset::Ultra;
    int width = 320, height = 200, frames = 60;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        auto next = [&]() -> const char* { return (i + 1 < argc) ? argv[++i] : nullptr; };
        if (std::strcmp(a, "-h") == 0 || std::strcmp(a, "--help") == 0) { print_usage(); return 0; }
        if (std::strcmp(a, "--inspect-level") == 0) { mode = Mode::Inspect; level_arg = next(); }
        else if (std::strcmp(a, "--render-passes") == 0) { mode = Mode::Passes; level_arg = next(); }
        else if (std::strcmp(a, "--benchmark-presets") == 0) { mode = Mode::Benchmark; }
        else if (std::strcmp(a, "--level") == 0) { level_arg = next(); }
        else if (std::strcmp(a, "--assets") == 0) { assets_dir = next(); }
        else if (std::strcmp(a, "--out-dir") == 0) { if (const char* v = next()) out_dir = v; }
        else if (std::strcmp(a, "--quality") == 0) {
            const char* v = next();
            if (!v || !ge::parse_quality_preset(v, preset)) { std::fprintf(stderr, "invalid --quality\n"); return 64; }
        }
        else if (std::strcmp(a, "--width") == 0) { if (const char* v = next()) width = std::atoi(v); }
        else if (std::strcmp(a, "--height") == 0) { if (const char* v = next()) height = std::atoi(v); }
        else if (std::strcmp(a, "--frames") == 0) { if (const char* v = next()) frames = std::atoi(v); }
        else { std::fprintf(stderr, "unknown argument: %s\n", a); print_usage(); return 64; }
    }
    if (mode == Mode::None || width < 16 || height < 16 || frames < 1) {
        if (mode == Mode::None) print_usage();
        return mode == Mode::None ? 0 : 64;
    }

    bool ok = true;
    const ge::Level level = load_level_arg(level_arg, assets_dir, argv[0], ok);
    if (!ok) return 1;

    switch (mode) {
        case Mode::Inspect: return inspect_level(level);
        case Mode::Passes: return render_passes(level, out_dir, preset, width, height);
        case Mode::Benchmark: return benchmark_presets(level, width, height, frames);
        case Mode::None: return 0;
    }
    return 0;
}
