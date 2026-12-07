#pragma once
#include <cstdint>
#include <cstring>

namespace auradesk {

enum class ThemeType : uint8_t {
    Light,
    Dark
};

struct ColorPalette {
    float bg[4];
    float card[4];
    float text[4];
    float accent[4];
    float border[4];
    float rounding;
};

class Theme {
public:
    Theme(ThemeType t = ThemeType::Light) : current(t) {
        SetTheme(t);
    }

    void SetTheme(ThemeType t) {
        current = t;
        if (t == ThemeType::Light) {
            bg[0] = 0.96f; bg[1] = 0.94f; bg[2] = 0.89f; bg[3] = 1.0f;
            card[0] = 0.98f; card[1] = 0.97f; card[2] = 0.94f; card[3] = 1.0f;
            text[0] = 0.20f; text[1] = 0.20f; text[2] = 0.20f; text[3] = 1.0f;
            accent[0] = 0.55f; accent[1] = 0.65f; accent[2] = 0.50f; accent[3] = 1.0f;
            border[0] = 0.85f; border[1] = 0.83f; border[2] = 0.80f; border[3] = 1.0f;
            rounding = 8.0f;
        } else {
            bg[0] = 0.12f; bg[1] = 0.12f; bg[2] = 0.14f; bg[3] = 1.0f;
            card[0] = 0.16f; card[1] = 0.16f; card[2] = 0.18f; card[3] = 1.0f;
            text[0] = 0.90f; text[1] = 0.90f; text[2] = 0.90f; text[3] = 1.0f;
            accent[0] = 0.45f; accent[1] = 0.55f; accent[2] = 0.70f; accent[3] = 1.0f;
            border[0] = 0.25f; border[1] = 0.25f; border[2] = 0.28f; border[3] = 1.0f;
            rounding = 8.0f;
        }
    }

    ThemeType GetThemeType() const { return current; }

    const float* Bg() const { return bg; }
    const float* Card() const { return card; }
    const float* Text() const { return text; }
    const float* Accent() const { return accent; }
    const float* Border() const { return border; }
    float Rounding() const { return rounding; }

private:
    ThemeType current;
    float bg[4];
    float card[4];
    float text[4];
    float accent[4];
    float border[4];
    float rounding;
};

} // namespace auradesk