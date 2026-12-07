#pragma once
#include "../Theme.hpp"
#include <imgui.h>
#include <windows.h>
#include <string>
#include <cstdio>

namespace auradesk {

class ClockWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h);

        std::time_t t = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &t);

        char timeBuf[16];
        std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &local);

        char dateBuf[64];
        std::strftime(dateBuf, sizeof(dateBuf), "%A, %d %B %Y", &local);

        const char* greeting = GetGreeting(local.tm_hour);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));
        const ImU32 acc = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));

        dl->AddText(ImVec2(p0.x + 16, p0.y + 8), acc, greeting);
        dl->AddText(ImVec2(p0.x + 16, p0.y + h / 2 - 16), col, timeBuf);
        dl->AddText(ImVec2(p0.x + 16, p1.y - 28), col, dateBuf);
    }

private:
    static const char* GetGreeting(int hour) {
        if (hour < 11) return "Selamat Pagi";
        if (hour < 15) return "Selamat Siang";
        if (hour < 18) return "Selamat Sore";
        return "Selamat Malam";
    }

    void DrawCard(const Theme& theme, int x, int y, int w, int h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
    }
};

} // namespace auradesk