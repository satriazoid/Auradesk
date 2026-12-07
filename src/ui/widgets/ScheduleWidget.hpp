#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <string>
#include <cstdio>
#include <ctime>

namespace auradesk {

class ScheduleWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Today's Schedule");

        auto& schedules = StorageManager::Instance().Schedules();
        std::time_t t = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &t);
        char nowBuf[8];
        std::strftime(nowBuf, sizeof(nowBuf), "%H:%M", &local);
        std::string nowStr = nowBuf;

        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 32)));

        for (auto& sch : schedules) {
            std::string start = sch.value("start_time", "");
            std::string end = sch.value("end_time", "");
            std::string title = sch.value("title", "");
            bool active = (nowStr >= start && nowStr < end);

            ImGui::PushID(sch["id"].get<std::string>().c_str());

            if (active) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                ImVec2 p = ImGui::GetCursorScreenPos();
                dl->AddRectFilled(p, ImVec2(p.x + 4, p.y + ImGui::GetTextLineHeight()),
                                  ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.65f, 0.0f, 1.0f)), 2.0f);
                ImGui::Dummy(ImVec2(8, ImGui::GetTextLineHeight()));
                ImGui::SameLine();
            }

            ImGui::Text("%s-%s", start.c_str(), end.c_str());
            ImGui::SameLine();
            ImGui::Text("%s", title.c_str());
            ImGui::SameLine();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (ImGui::SmallButton("X")) {
                schedules.erase(sch);
                StorageManager::Instance().MarkDirty();
                ImGui::PopStyleColor();
                ImGui::PopID();
                break;
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        }

        static char startBuf[8] = "09:00";
        static char endBuf[8] = "17:00";
        static char titleBuf[64] = "";
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + h - 48)));
        ImGui::SetNextItemWidth(50.0f);
        ImGui::InputText("##st", startBuf, sizeof(startBuf));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(50.0f);
        ImGui::InputText("##et", endBuf, sizeof(endBuf));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(static_cast<float>(w - 140));
        ImGui::InputText("##ttl", titleBuf, sizeof(titleBuf));
        ImGui::SameLine();
        if (ImGui::Button("+##sch", ImVec2(24, 0))) {
            if (titleBuf[0]) {
                json s;
                char idBuf[32];
                std::snprintf(idBuf, sizeof(idBuf), "sch_%d", static_cast<int>(schedules.size()) + 1);
                s["id"] = idBuf;
                s["category"] = "Hari kerja";
                s["start_time"] = startBuf;
                s["end_time"] = endBuf;
                s["title"] = titleBuf;
                s["icon"] = "briefcase";
                schedules.push_back(s);
                StorageManager::Instance().MarkDirty();
                titleBuf[0] = '\0';
            }
        }
    }

private:
    void DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
        if (title[0]) {
            dl->AddText(ImVec2(p0.x + 8, p0.y + 8),
                        ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3])),
                        title);
        }
    }
};

} // namespace auradesk