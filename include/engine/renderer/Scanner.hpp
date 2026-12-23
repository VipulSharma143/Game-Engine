#pragma once
// Decima/Odradek-inspired tactical scan pulse: expands across the world to reveal
// walls, hidden doors, enemies, and pickups in range.

#include "engine/core/Math.hpp"

namespace ge {

class TacticalScanner {
public:
    static constexpr double kSpeed = 15.0;      // cells per second
    static constexpr double kMaxRadius = 18.0;  // cells

    void trigger(Vec2 origin) noexcept;
    void step(double dt) noexcept;
    void clear() noexcept { active_ = false; radius_ = 0.0; }

    bool active() const noexcept { return active_; }
    Vec2 origin() const noexcept { return origin_; }
    double radius() const noexcept { return radius_; }
    double alpha() const noexcept;

    // Ring intensity [0..1] at a world coordinate along the expanding wave front.
    double ring_intensity(Vec2 world_pos) const noexcept;
    // True when `world_pos` has been swept by the active scan pulse.
    bool reveals(Vec2 world_pos) const noexcept;

private:
    Vec2 origin_{};
    double radius_ = 0.0;
    bool active_ = false;
};

}  // namespace ge
