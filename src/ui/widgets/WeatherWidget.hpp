#pragma once
#include "../Theme.hpp"
#include "../../services/WeatherService.hpp"
#include <imgui.h>
#include <string>
#include <cstdio>

namespace auradesk {

class WeatherWidget {
public:
    WeatherWidget() = default;

    void Start() { m_service.StartAsyncThread(); }

    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Cuaca");

        auto wj = m_service.GetCurrentWeather();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));
        const ImU32 accCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));
        const ImU32 dimCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3]));

        if (!wj) {
            dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 34)), dimCol, "Memuat data cuaca...");
            return;
        }

        const std::string city = wj->value("city", "Medan");
        const double temp = wj->value("temperature_2m", 0.0);
        const int hum = wj->value("relative_humidity_2m", 0);
        const double wind = wj->value("wind_speed_10m", 0.0);
        const int code = wj->value("weather_code", 0);
        const std::string updated = wj->value("updated_at", "");

        char bigBuf[32];
        std::snprintf(bigBuf, sizeof(bigBuf), "%.1f C", temp);
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 30)), accCol, bigBuf);

        char line[64];
        std::snprintf(line, sizeof(line), "%s", ConditionText(code));
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 56)), txtCol, line);

        std::snprintf(line, sizeof(line), "Kota: %s", city.c_str());
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 78)), txtCol, line);

        std::snprintf(line, sizeof(line), "Kelembapan: %d%%", hum);
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 100)), txtCol, line);

        std::snprintf(line, sizeof(line), "Angin: %.1f km/j", wind);
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 122)), txtCol, line);

        std::snprintf(line, sizeof(line), "Update: %s", updated.c_str());
        dl->AddText(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 144)), dimCol, line);
    }

private:
    static const char* ConditionText(int code) {
        if (code == 0) return "Cerah";
        if (code <= 3) return "Berawan";
        if (code <= 48) return "Berkabut";
        if (code <= 57) return "Gerimis";
        if (code <= 67) return "Hujan";
        if (code <= 77) return "Salju";
        if (code <= 82) return "Hujan Deras";
        if (code <= 86) return "Hujan Salju";
        return "Badai";
    }

    void DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
        dl->AddText(ImVec2(p0.x + 8.0f, p0.y + 8.0f),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3])),
                    title);
    }

    WeatherService m_service;
};

} // namespace auradesk
