#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <string>
#include <cstdio>

namespace auradesk {

class KanbanWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Project Command Center");

        auto& projects = StorageManager::Instance().Projects();
        const char* colNames[] = { "Backlog", "In Progress", "Completed" };
        const char* colKeys[] = { "backlog", "in_progress", "completed" };

        int colW = (w - 24) / 3;
        int startY = y + 32;

        for (int col = 0; col < 3; col++) {
            int cx = x + 12 + col * colW;
            int itemCount = 0;

            ImGui::SetCursorPos(ImVec2(static_cast<float>(cx), static_cast<float>(startY)));
            ImGui::Text("%s (%d)", colNames[col], itemCount);
            ImGui::Separator();

            for (auto& proj : projects) {
                std::string status = proj.value("status", "backlog");
                if (status != colKeys[col]) continue;
                itemCount++;

                ImGui::PushID(proj["id"].get<std::string>().c_str());
                ImGui::Button(proj.value("title", "").c_str(), ImVec2(static_cast<float>(colW - 8), 0));

                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
                    ImGui::SetDragDropPayload("PROJ", &proj, sizeof(json));
                    ImGui::Text("%s", proj.value("title", "").c_str());
                }

                if (ImGui::BeginDragDropTarget()) {
                    if (ImGui::AcceptDragDropPayload("PROJ")) {
                        // Move project to this column
                        proj["status"] = colKeys[col];
                        StorageManager::Instance().MarkDirty();
                    }
                    ImGui::EndDragDropTarget();
                }

                ImGui::PopID();
            }

            if (ImGui::Button("+##add", ImVec2(static_cast<float>(colW - 8), 0))) {
                ImGui::OpenPopup("##newproj");
            }
        }

        static char projTitle[64] = "";
        if (ImGui::BeginPopup("##newproj")) {
            ImGui::InputText("##ptitle", projTitle, sizeof(projTitle));
            if (ImGui::Button("Add##proj", ImVec2(80, 0))) {
                if (projTitle[0]) {
                    json p;
                    char idBuf[32];
                    std::snprintf(idBuf, sizeof(idBuf), "prj_%d", static_cast<int>(projects.size()) + 1);
                    p["id"] = idBuf;
                    p["workspace_id"] = StorageManager::Instance().Settings().value("active_workspace_id", "");
                    p["title"] = projTitle;
                    p["status"] = "backlog";
                    p["progress"] = 0;
                    projects.push_back(p);
                    StorageManager::Instance().MarkDirty();
                    projTitle[0] = '\0';
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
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