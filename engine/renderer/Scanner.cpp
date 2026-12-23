#include "engine/renderer/Scanner.hpp"

#include <algorithm>
#include <cmath>

namespace ge {

void TacticalScanner::trigger(Vec2 origin) noexcept {
    origin_ = origin;
    radius_ = 0.2;
    active_ = true;
}

void TacticalScanner::step(double dt) noexcept {
    if (!active_) return;
    radius_ += kSpeed * dt;
    if (radius_ >= kMaxRadius) {
        active_ = false;
        radius_ = 0.0;
    }
}

double TacticalScanner::alpha() const noexcept {
    if (!active_) return 0.0;
    return std::clamp(1.0 - radius_ / kMaxRadius, 0.0, 1.0);
}

double TacticalScanner::ring_intensity(Vec2 world_pos) const noexcept {
    if (!active_) return 0.0;
    const double dx = world_pos.x - origin_.x;
    const double dy = world_pos.y - origin_.y;
    const double dist = std::sqrt(dx * dx + dy * dy);
    const double band = std::fabs(dist - radius_);
    if (band >= 0.55) return 0.0;
    return (1.0 - band / 0.55) * alpha();
}

bool TacticalScanner::reveals(Vec2 world_pos) const noexcept {
    if (!active_) return false;
    const double dx = world_pos.x - origin_.x;
    const double dy = world_pos.y - origin_.y;
    return dx * dx + dy * dy <= (radius_ + 0.5) * (radius_ + 0.5);
}

}  // namespace ge
