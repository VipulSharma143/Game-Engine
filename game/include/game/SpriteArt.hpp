#pragma once
// The game's pixel art, built once from rows of text (see SpriteArt.inc): one picture per enemy kind (two walking
// frames) and one icon per weapon pickup.

#include "engine/renderer/SpriteImage.hpp"
#include "engine/world/World.hpp"

namespace game {

struct SpriteArt {
    static constexpr int kPoseCount = 4;  // 0 WalkA, 1 WalkB, 2 Attack, 3 Hurt
    ge::SpriteImage enemy[ge::kEnemyKindCount][kPoseCount];
    ge::SpriteImage corpse[ge::kEnemyKindCount];
    ge::SpriteImage shotgun_icon, chaingun_icon, launcher_icon, armor_icon, powerup_icon;

    static SpriteArt make();
    // The icon for a pickup, or nullptr for pickups drawn as plain gems.
    const ge::SpriteImage* pickup_icon(ge::PickupKind kind) const noexcept;
};

// Procedural shaded humanoid sprite builder (implemented in HumanoidArt.cpp).
ge::SpriteImage make_humanoid_sprite(ge::EnemyKind kind, int pose);
ge::SpriteImage make_humanoid_corpse(ge::EnemyKind kind);

}  // namespace game
