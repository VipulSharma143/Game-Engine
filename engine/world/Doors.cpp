#include "engine/world/Doors.hpp"

#include <algorithm>

namespace ge {

bool DoorSystem::trigger(GridMap& map, int x, int y) {
    const std::uint8_t id = map.cell(x, y);
    if (!is_door_wall(id)) return false;
    for (const DoorAnim& d : doors_)
        if (d.x == x && d.y == y) return false;
    if (map.door_open(x, y) >= 1.0f) return false;
    doors_.push_back({x, y, map.door_open(x, y), false});
    return true;
}

bool DoorSystem::step(GridMap& map, double dt) {
    bool topology_changed = false;
    for (std::size_t i = 0; i < doors_.size();) {
        DoorAnim& d = doors_[i];
        d.open = std::min(1.0f, d.open + static_cast<float>(kOpenSpeed * dt));
        map.set_door_open(d.x, d.y, d.open);
        const bool passable = d.open >= 0.85f;
        if (passable && !d.was_passable) {
            d.was_passable = true;
            topology_changed = true;
        }
        if (d.open >= 1.0f) {
            map.set_cell(d.x, d.y, 0);
            doors_[i] = doors_.back();
            doors_.pop_back();
            topology_changed = true;
        } else {
            ++i;
        }
    }
    return topology_changed;
}

}  // namespace ge
