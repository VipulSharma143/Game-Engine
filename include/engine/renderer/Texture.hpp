#pragma once
// Square power-of-two RGBA textures and the built-in procedural texture set.
// Everything is generated from integer hashes at startup, so the engine needs no asset files
// and the output is identical on every platform.

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "engine/renderer/Framebuffer.hpp"

namespace ge {

class Texture {
public:
    static constexpr int kSize = 64;  // width = height, must stay a power of two

    Texture() : pixels_(static_cast<std::size_t>(kSize) * kSize, 0xFF000000u) {}

    // Coordinates wrap in both directions.
    std::uint32_t at(int x, int y) const noexcept {
        return pixels_[static_cast<std::size_t>((y & (kSize - 1)) * kSize + (x & (kSize - 1)))];
    }
    void set(int x, int y, std::uint32_t c) noexcept {
        pixels_[static_cast<std::size_t>((y & (kSize - 1)) * kSize + (x & (kSize - 1)))] = c;
    }
    // Precomputed signed horizontal luminance gradient [-127, 127] for bump/normal lighting.
    int bump_at(int x, int y) const noexcept {
        if (bump_.empty()) return 0;
        return bump_[static_cast<std::size_t>((y & (kSize - 1)) * kSize + (x & (kSize - 1)))];
    }
    void compute_normals();
    const std::vector<std::uint32_t>& pixels() const noexcept { return pixels_; }

private:
    std::vector<std::uint32_t> pixels_;
    std::vector<std::int8_t> bump_;
};

// Wall textures indexed by wall id (1-9 walls, 10 door, 11 locked door, 12-17 extra walls), two floor variants (laid
// out as a checkerboard) and one ceiling texture. `theme` picks the floor and ceiling ("default", "foundry", "cavern"
// or "lab"; an unknown name gives the default); the walls are the same in every theme.
class TextureSet {
public:
    static TextureSet make_procedural(std::string_view theme = "default");

    const Texture& wall(std::uint8_t id) const noexcept { return walls_[id < walls_.size() ? id : 0]; }
    const Texture& floor(int variant) const noexcept { return floors_[static_cast<std::size_t>(variant & 1)]; }
    const Texture& ceiling() const noexcept { return ceiling_; }
    // Both floor variants back to back (2 * kSize * kSize texels): variant v starts at v * kSize * kSize. The
    // floor-row kernels pick the variant per pixel from the cell parity, which needs one contiguous block.
    const std::uint32_t* floor_atlas() const noexcept { return floor_atlas_.data(); }
    int floor_reflectivity() const noexcept { return floor_reflectivity_; }
    std::uint32_t horizon_color() const noexcept { return horizon_color_; }

private:
    std::array<Texture, 19> walls_;  // 0 missing, 1-9/12-17 walls, 10 door, 11 locked door, 18 secret wall
    std::array<Texture, 2> floors_;
    Texture ceiling_;
    std::vector<std::uint32_t> floor_atlas_;  // floors_[0] then floors_[1], built by make_procedural
    int floor_reflectivity_ = 95;
    std::uint32_t horizon_color_ = 0xFF141A2Au;
};

// Deterministic integer hash used by the generators (exposed for tests).
std::uint32_t texture_hash(std::uint32_t x, std::uint32_t y, std::uint32_t seed) noexcept;

}  // namespace ge
