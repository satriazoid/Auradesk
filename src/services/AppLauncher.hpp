#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <windows.h>
#include <imgui.h>
#include <string>
#include <vector>
#include <cstdio>

namespace auradesk {

class AppLauncher {
public:
    AppLauncher() = default;

    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Quick Launch");

        auto& quick = StorageManager::Instance().QuickLaunch();
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + 34)));

        int idx = 0;
        for (auto& item : quick) {
            std::string name = item.value("name", "");
            std::string path = item.value("path", "");
            if (name.empty()) name = path;
            ImGui::PushID(idx++);
            if (ImGui::Button(name.c_str(), ImVec2(static_cast<float>(w - 24), 0))) {
                Launch(path);
            }
            ImGui::PopID();
        }

        static char nameBuf[64] = "";
        static char pathBuf[256] = "";
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + h) - 56));
        ImGui::SetNextItemWidth(static_cast<float>(w - 24));
        ImGui::InputTextWithHint("##qlname", "Nama", nameBuf, sizeof(nameBuf));
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 12), static_cast<float>(y + h) - 30));
        ImGui::SetNextItemWidth(static_cast<float>(w - 56));
        ImGui::InputTextWithHint("##qlpath", "C:\path\app.exe", pathBuf, sizeof(pathBuf));
        ImGui::SameLine();
        if (ImGui::Button("+##ql", ImVec2(32, 0))) {
            if (pathBuf[0]) {
                json entry;
                entry["name"] = nameBuf[0] ? nameBuf : pathBuf;
                entry["path"] = pathBuf;
                quick.push_back(entry);
                StorageManager::Instance().MarkDirty();
                nameBuf[0] = '\0';
                pathBuf[0] = '\0';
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
        dl->AddText(ImVec2(p0.x + 8, p0.y + 8),
                    ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3])),
                    title);
    }

    void Launch(const std::string& path) {
        int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
        std::wstring wide(static_cast<size_t>(len > 0 ? len - 1 : 0), L'\0');
        if (len > 0) MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide.data(), len);
        ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
};

} // namespace auradesk
