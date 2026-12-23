#pragma once

#include <span>
#include <vector>

#include "engine/renderer/Camera.hpp"
#include "engine/renderer/Framebuffer.hpp"
#include "engine/renderer/Lighting.hpp"
#include "engine/renderer/PostProcess.hpp"
#include "engine/renderer/Quality.hpp"
#include "engine/renderer/Scanner.hpp"
#include "engine/renderer/Texture.hpp"
#include "engine/world/World.hpp"

namespace ge {

struct RenderTimings {
    double floor_ms = 0.0;
    double walls_ms = 0.0;
    double reflections_ms = 0.0;
    double postfx_ms = 0.0;
    double total_ms = 0.0;
};

// CPU raycasting renderer. Owns a per-column depth buffer that is sized once
// and reused; render() performs no heap allocation once the size is stable.
class Renderer {
public:
    // With a texture set, walls, floor and ceiling are textured and fade into fog with
    // distance. Without one (the default), the flat-shaded renderer is used.
    void set_textures(const TextureSet* textures) noexcept { textures_ = textures; }
    bool textured() const noexcept { return textures_ != nullptr; }

    // Optional dynamic point lights for the textured renderer (non-owning span; valid during render()).
    void set_lights(std::span<const PointLight> lights, double time = 0.0) noexcept {
        lights_ = lights;
        light_time_ = time;
    }
    void clear_lights() noexcept { lights_ = {}; }

    // Scalability & AAA visual effects (reflections, contact AO, bump shading, bloom, ACES tonemap).
    void set_settings(const RenderSettings& settings) noexcept { settings_ = settings; }
    const RenderSettings& settings() const noexcept { return settings_; }

    // Optional Decima-style tactical scan wave (non-owning pointer; valid during render()).
    void set_scanner(const TacticalScanner* scanner) noexcept { scanner_ = scanner; }
    void clear_scanner() noexcept { scanner_ = nullptr; }

    // When true, render() leaves bloom & tonemap for apply_post_process(target) after draw_sprites().
    void set_defer_post_process(bool defer) noexcept { defer_post_process_ = defer; }
    void apply_post_process(Framebuffer& target);

    // Optional per-pass CPU timing measurement for engine diagnostics / Inspector.
    void set_profiling(bool enabled) noexcept { profiling_ = enabled; }
    const RenderTimings& timings() const noexcept { return timings_; }

    // Tints the wall faces of one map cell (the editor's selection). Pass a cell outside the map to clear it.
    void set_highlight_cell(int x, int y) noexcept { highlight_x_ = x; highlight_y_ = y; }
    void clear_highlight() noexcept { highlight_x_ = highlight_y_ = -1; }

    void render(const GridMap& map, const Camera& camera, Framebuffer& target);

    // Perpendicular wall distance per column from the last render (infinity if no hit).
    const std::vector<double>& depth() const noexcept { return depth_; }

private:
    void render_textured(const GridMap& map, const Camera& camera, Framebuffer& target);
    void render_flat(const GridMap& map, const Camera& camera, Framebuffer& target);

    std::vector<double> depth_;
    std::vector<double> camera_x_;       // precomputed normalized column offsets [-1, 1]
    std::vector<std::uint32_t> column_;  // scratch for one wall column
    const TextureSet* textures_ = nullptr;
    std::span<const PointLight> lights_;
    double light_time_ = 0.0;
    const TacticalScanner* scanner_ = nullptr;
    RenderSettings settings_ = quality_preset_settings(QualityPreset::Low);
    PostProcess post_process_;
    bool defer_post_process_ = false;
    bool profiling_ = false;
    RenderTimings timings_{};
    int highlight_x_ = -1;
    int highlight_y_ = -1;
};

}  // namespace ge
