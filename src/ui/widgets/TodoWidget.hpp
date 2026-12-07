#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <string>
#include <cstdio>

namespace auradesk {

class TodoWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Today's Focus");

        auto& tasks = StorageManager::Instance().Tasks();
        int completed = 0;

        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 32)));

        for (auto& task : tasks) {
            bool done = task.value("completed", false);
            if (done) completed++;

            ImGui::PushID(task["id"].get<std::string>().c_str());

            if (ImGui::Checkbox("", &done)) {
                task["completed"] = done;
                StorageManager::Instance().MarkDirty();
            }
            ImGui::SameLine();

            std::string title = task.value("title", "");
            if (done) {
                ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "%s", title.c_str());
            } else {
                ImGui::Text("%s", title.c_str());
            }

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (ImGui::SmallButton("X")) {
                tasks.erase(task);
                StorageManager::Instance().MarkDirty();
                ImGui::PopStyleColor();
                ImGui::PopID();
                break;
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        }

        char counter[32];
        std::snprintf(counter, sizeof(counter), "%d/%zu", completed, tasks.size());
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddText(ImVec2(static_cast<float>(x + w - 40), static_cast<float>(y + 8)),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3])),
                    counter);

        static char inputBuf[128] = "";
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + h - 32)));
        ImGui::SetNextItemWidth(static_cast<float>(w - 80));
        if (ImGui::InputText("##newtask", inputBuf, sizeof(inputBuf),
                             ImGuiInputTextFlags_EnterReturnsTrue)) {
            AddTask(inputBuf);
            inputBuf[0] = '\0';
        }
        ImGui::SameLine();
        if (ImGui::Button("+", ImVec2(28, 0))) {
            if (inputBuf[0]) {
                AddTask(inputBuf);
                inputBuf[0] = '\0';
            }
        }
    }

private:
    void AddTask(const char* title) {
        auto& tasks = StorageManager::Instance().Tasks();
        json t;
        char idBuf[32];
        std::snprintf(idBuf, sizeof(idBuf), "t_%d", static_cast<int>(tasks.size()) + 1);
        t["id"] = idBuf;
        t["workspace_id"] = StorageManager::Instance().Settings().value("active_workspace_id", "");
        t["title"] = title;
        t["completed"] = false;
        t["created_at"] = "2026-12-07";
        tasks.push_back(t);
        StorageManager::Instance().MarkDirty();
    }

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