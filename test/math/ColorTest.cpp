#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "math/Color.h"

using namespace dtp;

TEST_CASE("Color - relative luminance of black and white", "[Color]") {
    REQUIRE(relativeLuminance(RGB_BLACK) == Catch::Approx(0.0));
    REQUIRE(relativeLuminance(RGB_WHITE) == Catch::Approx(1.0));
}

TEST_CASE("Color - contrast ratio known values", "[Color]") {
    REQUIRE(contrastRatio(RGB_BLACK, RGB_WHITE) == Catch::Approx(21.0));
    REQUIRE(contrastRatio(RGB_WHITE, RGB_BLACK) == Catch::Approx(21.0));
    REQUIRE(contrastRatio({0x77, 0x77, 0x77}, RGB_WHITE) == Catch::Approx(4.48).margin(0.01));
    REQUIRE(contrastRatio({0x63, 0x63, 0x63}, {0x3c, 0x3f, 0x41}) == Catch::Approx(1.77).margin(0.01));
}

TEST_CASE("Color - rgb to hsl known values", "[Color]") {
    const Hsl red = rgbToHsl({255, 0, 0});
    REQUIRE(red.hue == Catch::Approx(0.0));
    REQUIRE(red.saturation == Catch::Approx(1.0));
    REQUIRE(red.lightness == Catch::Approx(0.5));

    const Hsl grey = rgbToHsl({128, 128, 128});
    REQUIRE(grey.saturation == Catch::Approx(0.0));
    REQUIRE(grey.lightness == Catch::Approx(128 / 255.0));
}

TEST_CASE("Color - hsl round trip keeps the colour", "[Color]") {
    for (const Rgb& c : {Rgb{0x89, 0xab, 0x8e}, Rgb{0x63, 0x63, 0x63}, Rgb{0xab, 0x8b, 0xb5}, Rgb{0x90, 0xb0, 0xe6}, Rgb{0x6c, 0x30, 0xb8}, Rgb{255, 0, 255},
                         RGB_BLACK, RGB_WHITE}) {
        REQUIRE(hslToRgb(rgbToHsl(c)) == c);
    }
}

TEST_CASE("Color - isDarkBackground", "[Color]") {
    REQUIRE(isDarkBackground({0x3c, 0x3f, 0x41}));
    REQUIRE_FALSE(isDarkBackground(RGB_WHITE));
}

TEST_CASE("Color - ensureContrast keeps a colour that already passes", "[Color]") {
    const Rgb date{0x6c, 0x30, 0xb8};
    REQUIRE(ensureContrast(date, RGB_WHITE) == date);
}

TEST_CASE("Color - ensureContrast lightens on dark, keeps hue", "[Color]") {
    const Rgb date{0x6c, 0x30, 0xb8};
    const Rgb dark{0x3c, 0x3f, 0x41};
    const Rgb adjusted = ensureContrast(date, dark);

    REQUIRE(contrastRatio(adjusted, dark) >= WCAG_AA_CONTRAST);
    REQUIRE(rgbToHsl(adjusted).lightness > rgbToHsl(date).lightness);
    REQUIRE(rgbToHsl(adjusted).hue == Catch::Approx(rgbToHsl(date).hue).margin(2.0));
}

TEST_CASE("Color - ensureContrast darkens on light, keeps hue", "[Color]") {
    const Rgb category{0x90, 0xb0, 0xe6};
    const Rgb adjusted = ensureContrast(category, RGB_WHITE);

    REQUIRE(contrastRatio(adjusted, RGB_WHITE) >= WCAG_AA_CONTRAST);
    REQUIRE(rgbToHsl(adjusted).lightness < rgbToHsl(category).lightness);
    REQUIRE(rgbToHsl(adjusted).hue == Catch::Approx(rgbToHsl(category).hue).margin(2.0));
}

TEST_CASE("Color - ensureContrast is the smallest passing step", "[Color]") {
    const Rgb category{0x90, 0xb0, 0xe6};
    const Rgb adjusted = ensureContrast(category, RGB_WHITE);
    Hsl previous = rgbToHsl(adjusted);
    previous.lightness += LIGHTNESS_STEP;  // one step less dark must still fail

    REQUIRE(contrastRatio(hslToRgb(previous), RGB_WHITE) < WCAG_AA_CONTRAST);
}

TEST_CASE("Color - ensureContrast returns an extreme if unreachable", "[Color]") {
    const Rgb darkGrey{0x33, 0x33, 0x33};  // only black on white reaches 21:1
    REQUIRE(ensureContrast({0x55, 0x55, 0x55}, darkGrey, 21.0) == RGB_WHITE);
    REQUIRE(ensureContrast({0xaa, 0xaa, 0xaa}, RGB_WHITE, 21.0) == RGB_BLACK);
}
