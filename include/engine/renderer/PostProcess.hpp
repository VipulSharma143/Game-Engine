#pragma once
// Modern CPU post-processing volume: separable bright-pass bloom (with NASM SIMD combine)
// plus ACES filmic tone curve and smooth radial vignette. Reuses internal buffers with zero
// per-frame heap allocations once framebuffer dimensions stabilize.

#include <array>
#include <cstdint>
#include <vector>

#include "engine/renderer/Framebuffer.hpp"
#include "engine/renderer/Quality.hpp"

namespace ge {

class PostProcess {
public:
    PostProcess();

    void apply(Framebuffer& target, const RenderSettings& settings);

    // Optional debug inspection: writes only the extracted/blurred bloom buffer into `target`.
    void extract_bloom_preview(const Framebuffer& source, Framebuffer& dest);

private:
    void ensure_buffers(int w, int h);
    void build_bloom(const std::uint32_t* src, int w, int h);

    int width_ = 0;
    int height_ = 0;
    std::array<std::uint8_t, 256> aces_lut_{};
    std::vector<std::uint32_t> half_a_;
    std::vector<std::uint32_t> half_b_;
    std::vector<std::uint32_t> bloom_full_;
    std::vector<std::uint16_t> vignette_;  // fixed-point [0..256] multiplier per pixel
};

}  // namespace ge
