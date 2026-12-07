#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <windows.h>
#include <mmsystem.h>
#include <string>
#include <cstdio>

#pragma comment(lib, "winmm.lib")

namespace auradesk {

class PomodoroWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h);

        if (m_running) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - m_start).count();
            if (elapsed >= m_remaining) {
                m_running = false;
                MessageBeep(MB_OK);
            }
        }

        int remaining = m_remaining;
        if (m_running) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - m_start).count();
            remaining = m_remaining - static_cast<int>(elapsed);
            if (remaining < 0) remaining = 0;
        }

        int mins = remaining / 60;
        int secs = remaining % 60;
        char timeBuf[8];
        std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", mins, secs);

        float cx = static_cast<float>(x + w / 2);
        float cy = static_cast<float>(y + h / 2 + 8);
        float radius = static_cast<float>(w < h ? w : h) / 2.0f - 24.0f;
        if (radius < 10.0f) radius = 10.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 ringBg = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3]));
        const ImU32 ringFg = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));
        const ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));

        dl->PathArcTo(ImVec2(cx, cy), radius, -3.14159265f * 0.5f, 3.14159265f * 1.5f, 64);
        dl->PathStroke(ringBg, 0, 6.0f);

        float progress = 1.0f - static_cast<float>(remaining) / static_cast<float>(m_total);
        if (progress > 0.0f) {
            float endAngle = -3.14159265f * 0.5f + progress * 6.2831853f;
            dl->PathArcTo(ImVec2(cx, cy), radius, -3.14159265f * 0.5f, endAngle, 64);
            dl->PathStroke(ringFg, 0, 6.0f);
        }

        ImVec2 textSize = ImGui::CalcTextSize(timeBuf);
        dl->AddText(ImVec2(cx - textSize.x / 2.0f, cy - textSize.y / 2.0f), txtCol, timeBuf);

        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 8), static_cast<float>(y + h - 30)));
        if (ImGui::Button(m_running ? "Pause" : "Start", ImVec2(48, 0))) {
            if (m_running) {
                m_running = false;
            } else {
                m_start = std::chrono::steady_clock::now();
                m_running = true;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset", ImVec2(48, 0))) {
            m_running = false;
            m_remaining = m_total;
        }
        ImGui::SameLine();
        if (ImGui::Button("Skip", ImVec2(40, 0))) {
            m_running = false;
            m_remaining = 0;
        }
    }

private:
    void DrawCard(const Theme& theme, int x, int y, int w, int h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
    }

    bool m_running = false;
    int m_total = 25 * 60;
    int m_remaining = 25 * 60;
    std::chrono::steady_clock::time_point m_start{};
};

} // namespace auradesk