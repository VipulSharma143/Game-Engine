#include "game/SpriteArt.hpp"

#include <cstdint>
#include <string_view>
#include <utility>

namespace game {

namespace {
#include "SpriteArt.inc"

template <std::size_t R, std::size_t P>
ge::SpriteImage build(const std::string_view (&rows)[R], const std::pair<char, std::uint32_t> (&palette)[P]) {
    return ge::SpriteImage::from_ascii(rows, palette);
}
}  // namespace

SpriteArt SpriteArt::make() {
    SpriteArt a;
    for (int k = 0; k < ge::kEnemyKindCount; ++k) {
        const auto kind = static_cast<ge::EnemyKind>(k);
        for (int pose = 0; pose < kPoseCount; ++pose) a.enemy[k][pose] = make_humanoid_sprite(kind, pose);
        a.corpse[k] = make_humanoid_corpse(kind);
    }
    a.shotgun_icon = build(kShotgunIconRows, kShotgunIconPalette);
    a.chaingun_icon = build(kChaingunIconRows, kChaingunIconPalette);
    a.launcher_icon = build(kLauncherIconRows, kLauncherIconPalette);
    a.armor_icon = build(kArmorIconRows, kArmorIconPalette);
    a.powerup_icon = build(kPowerupIconRows, kPowerupIconPalette);
    return a;
}

const ge::SpriteImage* SpriteArt::pickup_icon(ge::PickupKind kind) const noexcept {
    switch (kind) {
        case ge::PickupKind::Shotgun: return &shotgun_icon;
        case ge::PickupKind::Chaingun: return &chaingun_icon;
        case ge::PickupKind::Launcher: return &launcher_icon;
        case ge::PickupKind::Armor: return &armor_icon;
        case ge::PickupKind::Powerup: return &powerup_icon;
        default: return nullptr;
    }
}

}  // namespace game
