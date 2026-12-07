#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace auradesk {

class ProductivityGaugeWidget {
public:
    ProductivityGaugeWidget() = default;

    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Produktivitas Hari Ini");

        auto& storage = StorageManager::Instance();
        auto& tasks = storage.Tasks();
        auto& habits = storage.Habits();
        auto& logs = storage.LearningLogs();

        int completedTasks = 0;
        for (auto& t : tasks) {
            if (t.value("completed", false)) completedTasks++;
        }

        int focusMins = 0;
        if (logs.is_object()) {
            for (auto& [date, val] : logs.items()) {
                if (val.is_object() && val.contains("minutes") && val["minutes"].is_number())
                    focusMins += val["minutes"].get<int>();
            }
        }

        int habitsDone = 0;
        for (auto& hh : habits) {
            if (hh.contains("completed_dates") && hh["completed_dates"].is_array())
                habitsDone += static_cast<int>(hh["completed_dates"].size());
        }

        const int targetTasks = static_cast<int>(tasks.size()) > 0 ? static_cast<int>(tasks.size()) : 1;
        const float taskPct = std::min(1.0f, static_cast<float>(completedTasks) / targetTasks);
        const float focusPct = std::min(1.0f, static_cast<float>(focusMins) / 480.0f);
        const float habitPct = std::min(1.0f, static_cast<float>(habitsDone) / 7.0f);

        m_percentComplete = taskPct * 0.50f + focusPct * 0.30f + habitPct * 0.20f;

        DrawSemiCircularArc(x, y, w, h);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float cx = static_cast<float>(x + w / 2);
        const float cy = static_cast<float>(y + h / 2 + 10);
        const ImU32 accCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));
        const ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));

        char pctBuf[16];
        std::snprintf(pctBuf, sizeof(pctBuf), "%d%%", static_cast<int>(m_percentComplete * 100.0f));
        ImVec2 ts = ImGui::CalcTextSize(pctBuf);
        dl->AddText(ImVec2(cx - ts.x / 2, cy - ts.y / 2), accCol, pctBuf);

        dl->AddText(ImVec2(static_cast<float>(x) + 12, static_cast<float>(y + h) - 54), txtCol, "Tugas");
        char tBuf[16]; std::snprintf(tBuf, sizeof(tBuf), "%d", completedTasks);
        dl->AddText(ImVec2(static_cast<float>(x + w) - 30, static_cast<float>(y + h) - 54), accCol, tBuf);

        dl->AddText(ImVec2(static_cast<float>(x) + 12, static_cast<float>(y + h) - 36), txtCol, "Fokus (mnt)");
        char fBuf[16]; std::snprintf(fBuf, sizeof(fBuf), "%d", focusMins);
        dl->AddText(ImVec2(static_cast<float>(x + w) - 40, static_cast<float>(y + h) - 36), accCol, fBuf);

        dl->AddText(ImVec2(static_cast<float>(x) + 12, static_cast<float>(y + h) - 18), txtCol, "Habit");
        char hBuf[16]; std::snprintf(hBuf, sizeof(hBuf), "%d/7", habitsDone);
        dl->AddText(ImVec2(static_cast<float>(x + w) - 40, static_cast<float>(y + h) - 18), accCol, hBuf);
    }

private:
    void DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
        dl->AddText(ImVec2(p0.x + 8, p0.y + 8),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3])),
                    title);
    }

    void DrawSemiCircularArc(int x, int y, int w, int h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float cx = static_cast<float>(x + w / 2);
        const float cy = static_cast<float>(y + h / 2 + 10);
        const float radius = static_cast<float>(std::min(w, h)) * 0.28f;
        const float PI = 3.14159265f;
        const float a0 = PI;
        const float a1 = 2.0f * PI;

        dl->PathClear();
        dl->PathArcTo(ImVec2(cx, cy), radius, a0, a1, 40);
        dl->PathStroke(ImGui::GetColorU32(ImVec4(0.25f, 0.25f, 0.28f, 1.0f)), 0, 12.0f);

        const float aEnd = a0 + (a1 - a0) * m_percentComplete;
        dl->PathClear();
        dl->PathArcTo(ImVec2(cx, cy), radius, a0, aEnd, 40);
        dl->PathStroke(ImGui::GetColorU32(ImVec4(0.20f, 0.60f, 0.90f, 1.0f)), 0, 12.0f);
    }

    float m_percentComplete = 0.0f;
};

} // namespace auradesk
