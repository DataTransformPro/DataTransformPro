#ifndef DTP_COLOR_H
#define DTP_COLOR_H

#include <algorithm>
#include <cmath>

namespace dtp {

// WCAG 2 AA minimum contrast ratio for normal text
constexpr double WCAG_AA_CONTRAST = 4.5;

// lightness change per ensureContrast() step - small so the adjusted colour stays close to the original
constexpr double LIGHTNESS_STEP = 0.01;

// 8-bit sRGB colour, each channel 0-255
struct Rgb {
    int red = 0;
    int green = 0;
    int blue = 0;

    bool operator==(const Rgb&) const = default;
};

// hue 0-360 degrees, saturation and lightness 0-1
struct Hsl {
    double hue = 0.0;
    double saturation = 0.0;
    double lightness = 0.0;
};

constexpr Rgb RGB_WHITE{255, 255, 255};
constexpr Rgb RGB_BLACK{0, 0, 0};

// WCAG 2 relative luminance: 0 (black) to 1 (white)
inline double relativeLuminance(const Rgb& color) {
    auto linear = [](int channel) {
        const double c = channel / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.red) + 0.7152 * linear(color.green) + 0.0722 * linear(color.blue);
}

// WCAG 2 contrast ratio: 1 (same luminance) to 21 (black on white); order of arguments does not matter
inline double contrastRatio(const Rgb& a, const Rgb& b) {
    const double la = relativeLuminance(a);
    const double lb = relativeLuminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

inline Hsl rgbToHsl(const Rgb& color) {
    const double r = color.red / 255.0;
    const double g = color.green / 255.0;
    const double b = color.blue / 255.0;
    const double maxC = std::max({r, g, b});
    const double minC = std::min({r, g, b});
    const double delta = maxC - minC;

    Hsl hsl;
    hsl.lightness = (maxC + minC) / 2.0;
    if (delta == 0.0) return hsl;  // grey - no hue or saturation

    hsl.saturation = delta / (1.0 - std::abs(2.0 * hsl.lightness - 1.0));
    if (maxC == r)
        hsl.hue = 60.0 * std::fmod((g - b) / delta, 6.0);
    else if (maxC == g)
        hsl.hue = 60.0 * ((b - r) / delta + 2.0);
    else
        hsl.hue = 60.0 * ((r - g) / delta + 4.0);
    if (hsl.hue < 0.0) hsl.hue += 360.0;
    return hsl;
}

inline Rgb hslToRgb(const Hsl& hsl) {
    const double l = std::clamp(hsl.lightness, 0.0, 1.0);
    const double s = std::clamp(hsl.saturation, 0.0, 1.0);
    const double c = (1.0 - std::abs(2.0 * l - 1.0)) * s;
    const double h = std::fmod(hsl.hue, 360.0) / 60.0;
    const double x = c * (1.0 - std::abs(std::fmod(h, 2.0) - 1.0));
    const double m = l - c / 2.0;

    double r = 0.0, g = 0.0, b = 0.0;
    if (h < 1.0) {
        r = c, g = x;
    } else if (h < 2.0) {
        r = x, g = c;
    } else if (h < 3.0) {
        g = c, b = x;
    } else if (h < 4.0) {
        g = x, b = c;
    } else if (h < 5.0) {
        r = x, b = c;
    } else {
        r = c, b = x;
    }
    auto channel = [m](double v) { return static_cast<int>(std::lround(std::clamp(v + m, 0.0, 1.0) * 255.0)); };
    return {channel(r), channel(g), channel(b)};
}

// true if text on this background needs to be light (white contrasts more than black)
inline bool isDarkBackground(const Rgb& background) {
    return contrastRatio(RGB_WHITE, background) >= contrastRatio(RGB_BLACK, background);
}

/**
 * Returns foreground unchanged if it already has minRatio contrast against background. Otherwise
 * moves its HSL lightness (hue and saturation kept) towards white on a dark background or black
 * on a light one, and returns the first colour that reaches minRatio. If none does, returns
 * white or black - the most contrast possible in that direction.
 */
inline Rgb ensureContrast(const Rgb& foreground, const Rgb& background, double minRatio = WCAG_AA_CONTRAST) {
    if (contrastRatio(foreground, background) >= minRatio) return foreground;

    const bool lighten = isDarkBackground(background);
    Hsl hsl = rgbToHsl(foreground);
    while (lighten ? hsl.lightness < 1.0 : hsl.lightness > 0.0) {
        hsl.lightness = std::clamp(hsl.lightness + (lighten ? LIGHTNESS_STEP : -LIGHTNESS_STEP), 0.0, 1.0);
        const Rgb candidate = hslToRgb(hsl);
        if (contrastRatio(candidate, background) >= minRatio) return candidate;
    }
    return lighten ? RGB_WHITE : RGB_BLACK;
}

}  // namespace dtp

#endif
