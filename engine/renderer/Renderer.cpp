#include "engine/renderer/Renderer.hpp"

#include <algorithm>
#include <limits>

#include <cmath>

#include "engine/core/Time.hpp"
#include "engine/optimized/OptimizedRoutines.hpp"
#include "engine/renderer/Raycaster.hpp"

namespace ge {
namespace {

constexpr std::uint32_t kCeiling = pack_rgb(40, 44, 64);
constexpr std::uint32_t kFloor = pack_rgb(70, 70, 70);

struct Rgb { unsigned r, g, b; };
constexpr Rgb kWallColors[19] = {
    {255, 0, 255},                  // 0 unused (empty cell)
    {200, 60, 60},  {60, 190, 60},  {70, 90, 220},  {210, 190, 60}, {60, 190, 190},
    {190, 70, 190}, {230, 230, 230}, {230, 140, 50}, {140, 90, 50},
    {120, 80, 40},  {170, 40, 40},  // 10 door, 11 locked door
    {50, 150, 120}, {220, 190, 30}, {100, 130, 80}, {150, 85, 50}, {220, 80, 20}, {130, 200, 240},  // 12-17
    {200, 60, 60},                  // 18 secret wall
};

std::uint32_t shade_wall(std::uint8_t id, bool y_side, double distance) noexcept {
    const Rgb base = kWallColors[id < 19 ? id : 0];
    double light = 1.0 / (1.0 + distance * distance * 0.02);
    if (y_side) light *= 0.7;
    light = clamp(light, 0.08, 1.0);
    return pack_rgb(static_cast<unsigned>(base.r * light), static_cast<unsigned>(base.g * light),
                    static_cast<unsigned>(base.b * light));
}

// Pulls a pixel 45% of the way to bright yellow; used for the selected wall.
constexpr std::uint32_t highlight_pixel(std::uint32_t c) noexcept {
    return pack_rgb((red_of(c) * 141u + 255u * 115u) >> 8, (green_of(c) * 141u + 220u * 115u) >> 8, (blue_of(c) * 141u + 40u * 115u) >> 8);
}

}  // namespace

void Renderer::render(const GridMap& map, const Camera& camera, Framebuffer& target) {
    if (textures_) render_textured(map, camera, target);
    else render_flat(map, camera, target);
}

void Renderer::render_flat(const GridMap& map, const Camera& camera, Framebuffer& target) {
    const int w = target.width();
    const int h = target.height();
    if (w <= 0 || h <= 0) return;
    if (depth_.size() != static_cast<std::size_t>(w)) {
        depth_.assign(static_cast<std::size_t>(w), 0.0);
        camera_x_.resize(static_cast<std::size_t>(w));
        for (int x = 0; x < w; ++x) camera_x_[static_cast<std::size_t>(x)] = 2.0 * (x + 0.5) / w - 1.0;
    }

    constexpr double kNoHit = std::numeric_limits<double>::infinity();
    const int half = h / 2;
    for (int x = 0; x < w; ++x) {
        const Vec2 ray = camera.direction + camera.plane * camera_x_[static_cast<std::size_t>(x)];
        const RayHit hit = cast_ray(map, camera.position, ray);
        if (!hit.hit) {
            depth_[static_cast<std::size_t>(x)] = kNoHit;
            target.fill_column(x, 0, half, kCeiling);
            target.fill_column(x, half, h, kFloor);
            continue;
        }
        const double dist = std::max(hit.distance, 1e-4);
        depth_[static_cast<std::size_t>(x)] = dist;
        const double half_line = std::min(0.5 * h / dist, static_cast<double>(h));
        const int top = half - static_cast<int>(half_line);
        const int bottom = half + static_cast<int>(half_line);
        target.fill_column(x, 0, top, kCeiling);
        std::uint32_t color = shade_wall(hit.wall_id, hit.y_side, dist);
        if (hit.cell_x == highlight_x_ && hit.cell_y == highlight_y_) color = highlight_pixel(color);
        target.fill_column(x, top, bottom, color);
        target.fill_column(x, bottom, h, kFloor);
    }
}

}  // namespace ge

namespace ge {
namespace {

// Fog colour; each pixel is blended towards it by opt::fog_blend (NASM SSE2/AVX2 or C++).
constexpr std::uint32_t kFogColor = 0xFF080A12u;  // pack_rgb(8, 10, 18)

// light is 0..256: 256 = unshaded, 0 = fully fogged.
inline int light_for(double distance, double side_factor) noexcept {
    const double l = side_factor / (1.0 + distance * distance * 0.02);
    return static_cast<int>(clamp(l, 0.0, 1.0) * 256.0);
}

inline std::uint32_t scale_rgb(std::uint32_t c, unsigned mul256) noexcept {
    return pack_rgb((red_of(c) * mul256) >> 8, (green_of(c) * mul256) >> 8, (blue_of(c) * mul256) >> 8);
}

inline std::uint32_t add_rgb_clamped(std::uint32_t c, int dr, int dg, int db) noexcept {
    const int r = std::clamp(static_cast<int>(red_of(c)) + dr, 0, 255);
    const int g = std::clamp(static_cast<int>(green_of(c)) + dg, 0, 255);
    const int b = std::clamp(static_cast<int>(blue_of(c)) + db, 0, 255);
    return pack_rgb(static_cast<unsigned>(r), static_cast<unsigned>(g), static_cast<unsigned>(b));
}

void apply_bump_column(std::uint32_t* col, int n, const Texture& tex, int tx, double tpos, double step,
                       int light, bool lit_boost) noexcept {
    const int strength = lit_boost ? (light * 3) / 4 : light / 2;
    double tp = tpos;
    for (int i = 0; i < n; ++i, tp += step) {
        const int bump = tex.bump_at(tx, static_cast<int>(tp));
        if (bump == 0) continue;
        const int delta = (bump * strength) >> 8;
        col[static_cast<std::size_t>(i)] = add_rgb_clamped(col[static_cast<std::size_t>(i)], delta, delta, delta);
    }
}

}  // namespace

void Renderer::apply_post_process(Framebuffer& target) {
    const double t0 = profiling_ ? monotonic_seconds() : 0.0;
    post_process_.apply(target, settings_);
    if (profiling_) timings_.postfx_ms = (monotonic_seconds() - t0) * 1000.0;
}

void Renderer::render_textured(const GridMap& map, const Camera& camera, Framebuffer& target) {
    const int w = target.width();
    const int h = target.height();
    if (w <= 0 || h <= 0) return;
    if (depth_.size() != static_cast<std::size_t>(w)) {
        depth_.assign(static_cast<std::size_t>(w), 0.0);
        camera_x_.resize(static_cast<std::size_t>(w));
        for (int x = 0; x < w; ++x) camera_x_[static_cast<std::size_t>(x)] = 2.0 * (x + 0.5) / w - 1.0;
    }

    const double t_start = profiling_ ? monotonic_seconds() : 0.0;
    const TextureSet& tex = *textures_;
    const int half = h / 2;
    const std::uint32_t fog_col = settings_.atmospheric_haze ? tex.horizon_color() : kFogColor;
    std::span<std::uint32_t> px = target.pixels();

    // ---- floor and ceiling, one horizontal span per row (NASM or C++ kernel) --------------------
    const double t_floor0 = profiling_ ? monotonic_seconds() : 0.0;
    const Vec2 left = camera.direction - camera.plane;
    const Vec2 span = camera.plane * 2.0;
    for (int y = 0; y < h; ++y) {
        const bool is_floor = y >= half;
        const double p = is_floor ? (y + 0.5 - half) : (half - y - 0.5);
        if (p <= 0.0) continue;
        const double row_distance = 0.5 * h / p;
        const int light = light_for(row_distance, 1.0);
        const double fx = camera.position.x + row_distance * (left.x + span.x * 0.5 / w);
        const double fy = camera.position.y + row_distance * (left.y + span.y * 0.5 / w);
        const double sx = row_distance * span.x / w;
        const double sy = row_distance * span.y / w;
        std::uint32_t* row = px.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(w);
        const auto params = opt::make_floor_span_params(is_floor ? tex.floor_atlas() : tex.ceiling().pixels().data(), fx, fy, sx, sy,
                                                        is_floor ? 1u : 0u);
        opt::floor_span(row, static_cast<std::size_t>(w), params);
        opt::fog_blend(row, row, static_cast<std::size_t>(w), static_cast<std::uint32_t>(light), fog_col);
        if (settings_.dynamic_lights && !lights_.empty()) {
            const double s2 = sx * sx + sy * sy;
            if (s2 > 1e-12) {
                for (const PointLight& l : lights_) {
                    if (l.radius <= 0.0 || l.intensity <= 0.0) continue;
                    const double dx = l.position.x - fx;
                    const double dy = l.position.y - fy;
                    const double tc = (dx * sx + dy * sy) / s2;
                    const double perp2 = dx * dx + dy * dy - tc * tc * s2;
                    const double r2 = l.radius * l.radius;
                    if (perp2 >= r2) continue;
                    const double half_span = std::sqrt((r2 - perp2) / s2);
                    const int x0 = std::max(0, static_cast<int>(std::floor(tc - half_span)));
                    const int x1 = std::min(w, static_cast<int>(std::ceil(tc + half_span)));
                    const double strength = light_strength_at(l, light_time_);
                    const double lr = static_cast<double>(red_of(l.color)) * strength;
                    const double lg = static_cast<double>(green_of(l.color)) * strength;
                    const double lb = static_cast<double>(blue_of(l.color)) * strength;
                    for (int x = x0; x < x1; ++x) {
                        const double px_x = fx + static_cast<double>(x) * sx - l.position.x;
                        const double px_y = fy + static_cast<double>(x) * sy - l.position.y;
                        const double d2 = px_x * px_x + px_y * px_y;
                        if (d2 >= r2) continue;
                        const double t = 1.0 - std::sqrt(d2) / l.radius;
                        const double k = t * t;
                        const std::uint32_t c = row[static_cast<std::size_t>(x)];
                        row[static_cast<std::size_t>(x)] = pack_rgb(std::min(255u, red_of(c) + static_cast<unsigned>(lr * k)),
                                                                    std::min(255u, green_of(c) + static_cast<unsigned>(lg * k)),
                                                                    std::min(255u, blue_of(c) + static_cast<unsigned>(lb * k)));
                    }
                }
            }
        }
        if (scanner_ && scanner_->active()) {
            const double s2 = sx * sx + sy * sy;
            const double max_r = scanner_->radius() + 0.55;
            if (s2 > 1e-12) {
                const double dx = scanner_->origin().x - fx;
                const double dy = scanner_->origin().y - fy;
                const double tc = (dx * sx + dy * sy) / s2;
                const double perp2 = dx * dx + dy * dy - tc * tc * s2;
                if (perp2 < max_r * max_r) {
                    const double half_span = std::sqrt((max_r * max_r - perp2) / s2);
                    const int x0 = std::max(0, static_cast<int>(std::floor(tc - half_span)));
                    const int x1 = std::min(w, static_cast<int>(std::ceil(tc + half_span)));
                    for (int x = x0; x < x1; ++x) {
                        const double intensity = scanner_->ring_intensity({fx + x * sx, fy + x * sy});
                        if (intensity <= 0.0) continue;
                        const int add = static_cast<int>(intensity * 180.0);
                        row[static_cast<std::size_t>(x)] = add_rgb_clamped(row[static_cast<std::size_t>(x)], add / 4, add, add);
                    }
                }
            }
        }
    }
    const double t_floor1 = profiling_ ? monotonic_seconds() : 0.0;

    // ---- walls, planar floor reflections, and contact AO ------------------------------------
    constexpr double kNoHit = std::numeric_limits<double>::infinity();
    double refl_acc = 0.0;
    const int floor_refl_scale = (settings_.reflections && settings_.reflection_strength > 0)
                                     ? (settings_.reflection_strength * tex.floor_reflectivity()) / 255
                                     : 0;
    for (int x = 0; x < w; ++x) {
        const Vec2 ray = camera.direction + camera.plane * camera_x_[static_cast<std::size_t>(x)];
        const RayHit hit = cast_ray(map, camera.position, ray);
        if (!hit.hit) {
            depth_[static_cast<std::size_t>(x)] = kNoHit;
            continue;
        }
        const double dist = std::max(hit.distance, 1e-4);
        depth_[static_cast<std::size_t>(x)] = dist;

        const double line_height = h / dist;
        const double top_f = half - line_height * 0.5;
        const int y0 = std::max(0, static_cast<int>(std::floor(top_f)));
        const int bottom = static_cast<int>(std::ceil(half + line_height * 0.5));
        const int y1 = std::min(h, bottom);
        const Texture& t = tex.wall(hit.wall_id);
        const int tx = static_cast<int>(wall_texture_u(camera.position, ray, hit) * Texture::kSize);
        const int light = light_for(dist, hit.y_side ? 0.75 : 1.0);
        const double step = Texture::kSize / line_height;
        const double tpos = (y0 + 0.5 - top_f) * step;
        const int n = y1 - y0;
        if (n <= 0) continue;
        column_.resize(static_cast<std::size_t>(n));
        opt::wall_span(column_.data(), static_cast<std::size_t>(n),
                       opt::make_wall_span_params(t.pixels().data(), tpos, step, static_cast<std::uint32_t>(tx)));
        if (settings_.normal_shading) apply_bump_column(column_.data(), n, t, tx, tpos, step, light, !lights_.empty());
        opt::fog_blend(column_.data(), column_.data(), static_cast<std::size_t>(n), static_cast<std::uint32_t>(light), fog_col);
        const Vec2 hit_pos = camera.position + ray * dist;
        if (settings_.dynamic_lights && !lights_.empty()) {
            unsigned ar = 0, ag = 0, ab = 0;
            evaluate_lights(hit_pos, lights_, light_time_, ar, ag, ab);
            if ((ar | ag | ab) != 0u)
                opt::tint(column_.data(), static_cast<std::size_t>(n), opt::make_tint_params(256, 256, 256, ar, ag, ab));
        }
        if (scanner_ && scanner_->active()) {
            const double ring = scanner_->ring_intensity(hit_pos);
            if (ring > 0.0) {
                const unsigned add = static_cast<unsigned>(ring * 190.0);
                opt::tint(column_.data(), static_cast<std::size_t>(n), opt::make_tint_params(256, 256, 256, add / 4u, add, add));
            }
        }
        if (settings_.contact_ao && bottom <= h) {
            const int ao_rows = std::clamp(static_cast<int>(line_height * 0.14), 1, 10);
            const int start = std::max(0, n - ao_rows);
            for (int i = start; i < n; ++i) {
                const unsigned mul = static_cast<unsigned>(168 + (88 * (n - 1 - i)) / ao_rows);
                column_[static_cast<std::size_t>(i)] = scale_rgb(column_[static_cast<std::size_t>(i)], mul);
            }
        }
        if (hit.cell_x == highlight_x_ && hit.cell_y == highlight_y_)
            for (int i = 0; i < n; ++i) column_[static_cast<std::size_t>(i)] = highlight_pixel(column_[static_cast<std::size_t>(i)]);
        for (int i = 0; i < n; ++i)
            px[static_cast<std::size_t>(y0 + i) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] = column_[static_cast<std::size_t>(i)];

        if (floor_refl_scale > 0 && bottom < h) {
            const double tr0 = profiling_ ? monotonic_seconds() : 0.0;
            const int refl_len = std::min(h - bottom, n);
            for (int k = 0; k < refl_len; ++k) {
                const unsigned alpha = static_cast<unsigned>(floor_refl_scale * (refl_len - k) / refl_len);
                if (alpha < 4u) break;
                const unsigned inv = 256u - alpha;
                const std::uint32_t wall_px = column_[static_cast<std::size_t>(n - 1 - k)];
                const std::size_t idx = static_cast<std::size_t>(bottom + k) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x);
                const std::uint32_t floor_px = px[idx];
                px[idx] = pack_rgb((red_of(floor_px) * inv + red_of(wall_px) * alpha) >> 8,
                                   (green_of(floor_px) * inv + green_of(wall_px) * alpha) >> 8,
                                   (blue_of(floor_px) * inv + blue_of(wall_px) * alpha) >> 8);
            }
            if (profiling_) refl_acc += (monotonic_seconds() - tr0) * 1000.0;
        }
        if (settings_.contact_ao && bottom < h) {
            const int ao_rows = std::min(h - bottom, std::clamp(static_cast<int>(line_height * 0.14), 1, 10));
            for (int k = 0; k < ao_rows; ++k) {
                const unsigned mul = static_cast<unsigned>(164 + (92 * k) / std::max(1, ao_rows));
                const std::size_t idx = static_cast<std::size_t>(bottom + k) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x);
                px[idx] = scale_rgb(px[idx], mul);
            }
        }
    }
    const double t_wall1 = profiling_ ? monotonic_seconds() : 0.0;
    if (!defer_post_process_) apply_post_process(target);
    if (profiling_) {
        timings_.floor_ms = (t_floor1 - t_floor0) * 1000.0;
        timings_.reflections_ms = refl_acc;
        timings_.walls_ms = std::max(0.0, (t_wall1 - t_floor1) * 1000.0 - refl_acc);
        timings_.total_ms = (monotonic_seconds() - t_start) * 1000.0;
    }
}

}  // namespace ge
