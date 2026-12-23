#include "engine/renderer/PostProcess.hpp"

#include <algorithm>
#include <cmath>

#include "engine/optimized/OptimizedRoutines.hpp"

namespace ge {
namespace {

std::uint8_t aces_channel(int c) noexcept {
    // Narkowicz 2015 ACES filmic curve normalized to [0, 255] with gentle shadow preservation.
    const double x = static_cast<double>(c) / 255.0 * 1.15;
    const double y = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    const double blended = 0.35 * (static_cast<double>(c) / 255.0) + 0.65 * std::clamp(y, 0.0, 1.0);
    return static_cast<std::uint8_t>(std::clamp(std::lround(blended * 255.0), 0L, 255L));
}

}  // namespace

PostProcess::PostProcess() {
    for (int i = 0; i < 256; ++i) aces_lut_[static_cast<std::size_t>(i)] = aces_channel(i);
}

void PostProcess::ensure_buffers(int w, int h) {
    if (width_ == w && height_ == h) return;
    width_ = w;
    height_ = h;
    const int hw = std::max(1, w / 2);
    const int hh = std::max(1, h / 2);
    half_a_.resize(static_cast<std::size_t>(hw) * static_cast<std::size_t>(hh));
    half_b_.resize(static_cast<std::size_t>(hw) * static_cast<std::size_t>(hh));
    bloom_full_.resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    vignette_.resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));

    const double inv_hw = 2.0 / static_cast<double>(w);
    const double inv_hh = 2.0 / static_cast<double>(h);
    for (int y = 0; y < h; ++y) {
        const double ny = (y + 0.5) * inv_hh - 1.0;
        for (int x = 0; x < w; ++x) {
            const double nx = (x + 0.5) * inv_hw - 1.0;
            const double r2 = nx * nx + ny * ny;
            const double vig = std::clamp(1.0 - r2 * 0.14, 0.72, 1.0);
            vignette_[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] =
                static_cast<std::uint16_t>(std::lround(vig * 256.0));
        }
    }
}

void PostProcess::build_bloom(const std::uint32_t* src, int w, int h) {
    const std::size_t sw = static_cast<std::size_t>(w);
    const int hw = std::max(1, w / 2);
    const int hh = std::max(1, h / 2);
    const std::size_t shw = static_cast<std::size_t>(hw);
    constexpr unsigned kThresh = 188u;

    // 1. Bright-pass extract + 2x2 downsample.
    for (int hy = 0; hy < hh; ++hy) {
        const std::size_t sy0 = static_cast<std::size_t>(std::min(h - 1, hy * 2));
        const std::size_t sy1 = static_cast<std::size_t>(std::min(h - 1, hy * 2 + 1));
        for (int hx = 0; hx < hw; ++hx) {
            const std::size_t sx0 = static_cast<std::size_t>(std::min(w - 1, hx * 2));
            const std::size_t sx1 = static_cast<std::size_t>(std::min(w - 1, hx * 2 + 1));
            const std::uint32_t p[4] = {
                src[sy0 * sw + sx0], src[sy0 * sw + sx1],
                src[sy1 * sw + sx0], src[sy1 * sw + sx1],
            };
            unsigned r = 0, g = 0, b = 0;
            for (std::uint32_t c : p) {
                const unsigned pr = red_of(c), pg = green_of(c), pb = blue_of(c);
                const unsigned mx = std::max({pr, pg, pb});
                if (mx > kThresh) {
                    const unsigned lift = mx - kThresh;
                    r += pr * lift / 68u;
                    g += pg * lift / 68u;
                    b += pb * lift / 68u;
                }
            }
            half_a_[static_cast<std::size_t>(hy) * shw + static_cast<std::size_t>(hx)] =
                pack_rgb(std::min(255u, r >> 2), std::min(255u, g >> 2), std::min(255u, b >> 2));
        }
    }

    // 2. Separable 5-tap horizontal + vertical box blur (two iterations for smooth halo).
    for (int pass = 0; pass < 2; ++pass) {
        for (int hy = 0; hy < hh; ++hy) {
            const std::size_t row = static_cast<std::size_t>(hy) * shw;
            for (int hx = 0; hx < hw; ++hx) {
                unsigned r = 0, g = 0, b = 0;
                for (int k = -2; k <= 2; ++k) {
                    const std::size_t sx = static_cast<std::size_t>(std::clamp(hx + k, 0, hw - 1));
                    const std::uint32_t c = half_a_[row + sx];
                    r += red_of(c); g += green_of(c); b += blue_of(c);
                }
                half_b_[row + static_cast<std::size_t>(hx)] = pack_rgb(r / 5u, g / 5u, b / 5u);
            }
        }
        for (int hy = 0; hy < hh; ++hy) {
            for (int hx = 0; hx < hw; ++hx) {
                unsigned r = 0, g = 0, b = 0;
                for (int k = -2; k <= 2; ++k) {
                    const std::size_t sy = static_cast<std::size_t>(std::clamp(hy + k, 0, hh - 1));
                    const std::uint32_t c = half_b_[sy * shw + static_cast<std::size_t>(hx)];
                    r += red_of(c); g += green_of(c); b += blue_of(c);
                }
                half_a_[static_cast<std::size_t>(hy) * shw + static_cast<std::size_t>(hx)] = pack_rgb(r / 5u, g / 5u, b / 5u);
            }
        }
    }

    // 3. Nearest upsample into bloom_full_ (alpha = 0 so dst alpha stays untouched).
    for (int y = 0; y < h; ++y) {
        const std::size_t hy = static_cast<std::size_t>(std::min(hh - 1, y / 2));
        const std::uint32_t* hrow = half_a_.data() + hy * shw;
        std::uint32_t* dst = bloom_full_.data() + static_cast<std::size_t>(y) * sw;
        for (int x = 0; x < w; ++x) dst[x] = hrow[std::min(hw - 1, x / 2)] & 0x00FFFFFFu;
    }
}

void PostProcess::extract_bloom_preview(const Framebuffer& source, Framebuffer& dest) {
    const int w = source.width(), h = source.height();
    if (w <= 0 || h <= 0) return;
    ensure_buffers(w, h);
    build_bloom(source.pixels().data(), w, h);
    dest.resize(w, h);
    auto out = dest.pixels();
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = 0xFF000000u | bloom_full_[i];
}

void PostProcess::apply(Framebuffer& target, const RenderSettings& settings) {
    const int w = target.width(), h = target.height();
    if (w <= 0 || h <= 0 || (!settings.bloom && !settings.tonemap)) return;
    ensure_buffers(w, h);
    std::span<std::uint32_t> px = target.pixels();

    if (settings.bloom) {
        build_bloom(px.data(), w, h);
        opt::bloom_add(px.data(), bloom_full_.data(), px.size(), 135u);
    }
    if (settings.tonemap) {
        for (std::size_t i = 0; i < px.size(); ++i) {
            const std::uint32_t c = px[i];
            const unsigned v = vignette_[i];
            const unsigned r = (aces_lut_[red_of(c)] * v) >> 8;
            const unsigned g = (aces_lut_[green_of(c)] * v) >> 8;
            const unsigned b = (aces_lut_[blue_of(c)] * v) >> 8;
            px[i] = pack_rgb(r, g, b);
        }
    }
}

}  // namespace ge
