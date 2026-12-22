#include "engine/renderer/Lighting.hpp"

#include <algorithm>
#include <cmath>

#include "engine/renderer/Framebuffer.hpp"

namespace ge {

double light_strength_at(const PointLight& light, double time) noexcept {
    double s = light.intensity;
    if (light.flicker_amp > 0.0) {
        const double wave = std::sin(time * 9.0 + light.flicker_phase) * 0.6 +
                            std::sin(time * 23.0 + light.flicker_phase * 2.1) * 0.4;
        s *= std::max(0.1, 1.0 + light.flicker_amp * wave);
    }
    return s;
}

void evaluate_lights(Vec2 world_pos, std::span<const PointLight> lights, double time,
                     unsigned& add_r, unsigned& add_g, unsigned& add_b) noexcept {
    double r = 0.0, g = 0.0, b = 0.0;
    for (const PointLight& l : lights) {
        if (l.radius <= 0.0 || l.intensity <= 0.0) continue;
        const double dx = world_pos.x - l.position.x;
        const double dy = world_pos.y - l.position.y;
        const double d2 = dx * dx + dy * dy;
        const double r2 = l.radius * l.radius;
        if (d2 >= r2) continue;
        const double t = 1.0 - std::sqrt(d2) / l.radius;
        const double w = t * t * light_strength_at(l, time);
        r += static_cast<double>(red_of(l.color)) * w;
        g += static_cast<double>(green_of(l.color)) * w;
        b += static_cast<double>(blue_of(l.color)) * w;
    }
    add_r = static_cast<unsigned>(std::min(255.0, r));
    add_g = static_cast<unsigned>(std::min(255.0, g));
    add_b = static_cast<unsigned>(std::min(255.0, b));
}

}  // namespace ge
