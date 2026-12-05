#pragma once
#include <cstdint>

namespace auradesk {

enum class ThemeType : uint8_t {
    Light,
    Dark
};

struct ColorPalette {
    float bg[4];       // Background (Warm Cream / Dark Charcoal)
    float card[4];     // Card background
    float text[4];     // Text color
    float accent[4];   // Accent (Sage Green / Pastel Blue)
    float border[4];   // Border color
    float rounding;    // Card corner rounding
};

class Theme {
public:
    Theme(ThemeType t = ThemeType::Light) : current(t) {
        SetTheme(t);
    }

    void SetTheme(ThemeType t) {
        current = t;
        if (t == ThemeType::Light) {
            // Warm Cream / Sage Green / Earthy Pastel
            bg     = {0.96f, 0.94f, 0.89f, 1.0f};
            card   = {0.98f, 0.97f, 0.94f, 1.0f};
            text   = {0.20f, 0.20f, 0.20f, 1.0f};
            accent = {0.55f, 0.65f, 0.50f, 1.0f};
            border = {0.85f, 0.83f, 0.80f, 1.0f};
            rounding = 8.0f;
        } else {
            // Dark Slate / Charcoal
            bg     = {0.12f, 0.12f, 0.14f, 1.0f};
            card   = {0.16f, 0.16f, 0.18f, 1.0f};
            text   = {0.90f, 0.90f, 0.90f, 1.0f};
            accent = {0.45f, 0.55f, 0.70f, 1.0f};
            border = {0.25f, 0.25f, 0.28f, 1.0f};
            rounding = 8.0f;
        }
    }

    ThemeType GetThemeType() const { return current; }
    const ColorPalette& GetPalette() const { return *this; }
    operator const ColorPalette&() const { return *this; }

    // Access palette members directly
    const float* Bg() const { return bg; }
    const float* Card() const { return card; }
    const float* Text() const { return text; }
    const float* Accent() const { return accent; }
    const float* Border() const { return border; }
    float Rounding() const { return rounding; }

private:
    ThemeType current;
    float bg[4], card[4], text[4], accent[4], border[4], rounding;
};

} // namespace auradesk