#pragma once
// Dynamic point lights evaluated per world sample (walls, floors, ceilings, sprites).

#include <cstdint>
#include <span>

#include "engine/core/Math.hpp"

namespace ge {

struct PointLight {
    Vec2 position{};
    double radius = 4.5;
    double intensity = 1.0;             // 1.0 = full color addition at center
    std::uint32_t color = 0xFFFFB060u;  // 0xAARRGGBB
    double flicker_phase = 0.0;
    double flicker_amp = 0.0;           // 0..0.5 deterministic modulation
};

// Accumulates additive RGB lighting in [0, 255] at `world_pos`.
void evaluate_lights(Vec2 world_pos, std::span<const PointLight> lights, double time,
                     unsigned& add_r, unsigned& add_g, unsigned& add_b) noexcept;

// Computes an effective intensity multiplier (including flicker) at `time`.
double light_strength_at(const PointLight& light, double time) noexcept;

}  // namespace ge
