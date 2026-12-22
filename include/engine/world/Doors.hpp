#pragma once
// Animated sliding doors and secret push-walls for GridMap.

#include <vector>

#include "engine/world/World.hpp"

namespace ge {

class DoorSystem {
public:
    static constexpr double kOpenSpeed = 1.6;  // full open in ~0.625 s

    // Begins sliding the door at (x, y) open. Returns true if newly triggered.
    bool trigger(GridMap& map, int x, int y);

    // Advances all active doors. Returns true if any door crossed the passability threshold or finished.
    bool step(GridMap& map, double dt);

    void clear() noexcept { doors_.clear(); }
    std::size_t active_count() const noexcept { return doors_.size(); }

private:
    struct DoorAnim {
        int x = 0;
        int y = 0;
        float open = 0.0f;
        bool was_passable = false;
    };
    std::vector<DoorAnim> doors_;
};

}  // namespace ge
