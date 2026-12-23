#pragma once
// Unreal/RE-inspired scalability presets and modular render pipeline toggles.

#include <cstdint>
#include <string_view>

namespace ge {

enum class QualityPreset : std::uint8_t { Low, Medium, High, Ultra };

struct RenderSettings {
    QualityPreset preset = QualityPreset::High;
    bool dynamic_lights = true;
    bool normal_shading = true;     // height-derived surface bump + specular highlights
    bool contact_ao = true;         // wall-floor ambient occlusion creases
    bool reflections = true;        // planar floor reflections of walls, doors, and sprites
    int reflection_strength = 85;   // 0..255
    bool atmospheric_haze = true;   // horizon sky/fog gradient
    bool bloom = false;             // bright-pass separable blur + SIMD additive glow
    bool tonemap = true;            // filmic ACES curve + subtle radial vignette
    double weather_density = 1.0;   // ambient ash/spore/mote particle multiplier
};

constexpr RenderSettings quality_preset_settings(QualityPreset p) noexcept {
    switch (p) {
        case QualityPreset::Low:
            return {QualityPreset::Low, true, false, false, false, 0, false, false, false, 0.25};
        case QualityPreset::Medium:
            return {QualityPreset::Medium, true, true, false, false, 0, true, false, true, 0.5};
        case QualityPreset::High:
            return {QualityPreset::High, true, true, true, true, 85, true, false, true, 1.0};
        case QualityPreset::Ultra:
            return {QualityPreset::Ultra, true, true, true, true, 120, true, true, true, 1.5};
    }
    return {};
}

constexpr const char* quality_preset_name(QualityPreset p) noexcept {
    switch (p) {
        case QualityPreset::Low: return "LOW";
        case QualityPreset::Medium: return "MEDIUM";
        case QualityPreset::High: return "HIGH";
        case QualityPreset::Ultra: return "ULTRA";
    }
    return "HIGH";
}

inline bool parse_quality_preset(std::string_view s, QualityPreset& out) noexcept {
    if (s == "low" || s == "LOW" || s == "Low") { out = QualityPreset::Low; return true; }
    if (s == "medium" || s == "MEDIUM" || s == "Medium" || s == "med") { out = QualityPreset::Medium; return true; }
    if (s == "high" || s == "HIGH" || s == "High") { out = QualityPreset::High; return true; }
    if (s == "ultra" || s == "ULTRA" || s == "Ultra" || s == "ultra-high") { out = QualityPreset::Ultra; return true; }
    return false;
}

}  // namespace ge
