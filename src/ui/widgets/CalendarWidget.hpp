#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <string>
#include <vector>
#include <cstdio>
#include <ctime>

namespace auradesk {

class CalendarWidget {
public:
    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h);

        std::time_t t = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &t);
        if (!m_init) {
            m_year = local.tm_year + 1900;
            m_month = local.tm_mon + 1;
            m_todayYear = m_year;
            m_todayMonth = m_month;
            m_todayDay = local.tm_mday;
            m_selectedDay = m_todayDay;
            m_init = true;
        }

        auto& storage = StorageManager::Instance();
        auto& agenda = storage.Agendas();
        const std::string selKey = FormatDate(m_selectedDay, m_month, m_year);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));
        const ImU32 accCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));
        const ImU32 dimCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3]));

        // Header: < Bulan Tahun >
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + 8), static_cast<float>(y + 5)));
        if (ImGui::Button("<##cal", ImVec2(0, 0))) {
            m_month--; if (m_month < 1) { m_month = 12; m_year--; }
        }
        ImGui::SameLine();
        static const char* months[] = { "JANUARI","FEBRUARI","MARET","APRIL","MEI","JUNI","JULI","AGUSTUS","SEPTEMBER","OKTOBER","NOVEMBER","DESEMBER" };
        char label[32];
        std::snprintf(label, sizeof(label), "%s %d", months[m_month - 1], m_year);
        ImGui::SameLine();
        ImVec2 ls = ImGui::CalcTextSize(label);
        dl->AddText(ImVec2(static_cast<float>(x + w / 2) - ls.x / 2, static_cast<float>(y + 12)), accCol, label);
        ImGui::SameLine();
        ImGui::SetCursorPos(ImVec2(static_cast<float>(x + w - 34), static_cast<float>(y + 5)));
        if (ImGui::Button(">##cal", ImVec2(0, 0))) {
            m_month++; if (m_month > 12) { m_month = 1; m_year++; }
        }

        // Week names
        static const char* days[] = { "Sen","Sel","Rab","Kam","Jum","Sab","Min" };
        const float gridX = static_cast<float>(x + 10);
        const float gridW = static_cast<float>(w - 20);
        const float cellW = gridW / 7.0f;
        float rowY = static_cast<float>(y + 34);
        for (int i = 0; i < 7; i++) {
            ImVec2 ts = ImGui::CalcTextSize(days[i]);
            dl->AddText(ImVec2(gridX + i * cellW + (cellW - ts.x) / 2, rowY), dimCol, days[i]);
        }
        rowY += 20.0f;

        // Days grid — Senin sebagai hari pertama
        const int firstWd = WeekdayOfFirst(m_month, m_year); // 0=Senin
        const int nDays = DaysInMonth(m_month, m_year);
        const float cellH = 20.0f;
        for (int d = 1; d <= nDays; d++) {
            const int idx = firstWd + d - 1;
            const int col = idx % 7;
            const int row = idx / 7;
            const float cx = gridX + col * cellW;
            const float cy = rowY + row * cellH;
            const bool isToday = (d == m_todayDay && m_month == m_todayMonth && m_year == m_todayYear);
            const bool isSel = (d == m_selectedDay);
            const std::string key = FormatDate(d, m_month, m_year);
            const bool hasEvent = agenda.contains(key) && agenda[key].is_array() && !agenda[key].empty();

            char dayBuf[4];
            std::snprintf(dayBuf, sizeof(dayBuf), "%d", d);
            ImVec2 ts = ImGui::CalcTextSize(dayBuf);
            const float tx = cx + (cellW - ts.x) / 2;
            const float ty = cy + (cellH - ts.y) / 2;

            ImGui::SetCursorScreenPos(ImVec2(cx, cy));
            ImGui::PushID(d);
            if (ImGui::InvisibleButton("##day", ImVec2(cellW, cellH))) {
                m_selectedDay = d;
            }
            const bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();

            if (isSel) {
                dl->AddRectFilled(ImVec2(cx + 2, cy + 1), ImVec2(cx + cellW - 2, cy + cellH - 1), accCol, 4.0f);
            } else if (hovered) {
                dl->AddRectFilled(ImVec2(cx + 2, cy + 1), ImVec2(cx + cellW - 2, cy + cellH - 1), dimCol, 4.0f);
            } else if (isToday) {
                dl->AddRect(ImVec2(cx + 2, cy + 1), ImVec2(cx + cellW - 2, cy + cellH - 1), accCol, 4.0f);
            }
            const ImU32 fg = isSel
                ? ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, 1))
                : txtCol;
            dl->AddText(ImVec2(tx, ty), fg, dayBuf);
            if (hasEvent && !isSel) {
                dl->AddCircleFilled(ImVec2(cx + cellW / 2, cy + cellH - 3), 2.0f,
                                    ImGui::ColorConvertFloat4ToU32(ImVec4(0.95f, 0.60f, 0.20f, 1.0f)));
            }
        }

        // Agenda panel bawah
        const int gridRows = (firstWd + nDays - 1) / 7 + 1;
        float agY = rowY + gridRows * cellH + 6.0f;
        float agH = static_cast<float>(y + h) - agY - 8.0f;
        if (agH > 22.0f) {
            char agTitle[48];
            std::snprintf(agTitle, sizeof(agTitle), "Agenda %d %s", m_selectedDay, months[m_month - 1]);
            dl->AddText(ImVec2(gridX, agY), accCol, agTitle);
            agY += 18.0f;

            ImGui::SetCursorScreenPos(ImVec2(gridX, agY));
            ImGui::BeginChild("##agenda", ImVec2(gridW, agH - 20.0f), ImGuiChildFlags_None);
            if (agenda.contains(selKey) && agenda[selKey].is_array()) {
                int idx = 0;
                for (auto it = agenda[selKey].begin(); it != agenda[selKey].end(); ++it, ++idx) {
                    std::string item = it.value().get<std::string>();
                    ImGui::PushID(idx);
                    ImGui::BulletText("%s", item.c_str());
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                    if (ImGui::SmallButton("X")) {
                        agenda[selKey].erase(it);
                        if (agenda[selKey].empty()) agenda.erase(selKey);
                        storage.MarkDirty();
                        ImGui::PopStyleColor();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
            }
            static char newAgenda[96] = "";
            ImGui::SetNextItemWidth(gridW - 34.0f);
            if (ImGui::InputText("##newagenda", newAgenda, sizeof(newAgenda), ImGuiInputTextFlags_EnterReturnsTrue)) {
                AddAgenda(agenda, selKey, newAgenda);
                newAgenda[0] = '\0';
            }
            ImGui::SameLine();
            if (ImGui::Button("+#ag", ImVec2(26, 0))) {
                if (newAgenda[0]) {
                    AddAgenda(agenda, selKey, newAgenda);
                    newAgenda[0] = '\0';
                }
            }
            ImGui::EndChild();
        }
    }

private:
    void AddAgenda(json& agenda, const std::string& key, const char* text) {
        if (!agenda.contains(key) || !agenda[key].is_array()) agenda[key] = json::array();
        agenda[key].push_back(text);
        StorageManager::Instance().MarkDirty();
    }

    static bool IsLeapYear(int y) {
        return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    }

    static int DaysInMonth(int m, int y) {
        static const int d[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
        if (m == 2 && IsLeapYear(y)) return 29;
        return d[m - 1];
    }

    // 0 = Senin ... 6 = Minggu
    static int WeekdayOfFirst(int m, int y) {
        std::tm tm{};
        tm.tm_mday = 1;
        tm.tm_mon = m - 1;
        tm.tm_year = y - 1900;
        std::mktime(&tm);
        int wd = tm.tm_wday; // 0=Minggu
        return (wd + 6) % 7;
    }

    static std::string FormatDate(int d, int m, int y) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
        return buf;
    }

    void DrawCard(const Theme& theme, int x, int y, int w, int h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
        const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));
        dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
        dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());
    }

    bool m_init = false;
    int m_year = 2026, m_month = 12;
    int m_todayYear = 0, m_todayMonth = 0, m_todayDay = 0;
    int m_selectedDay = 1;
};

} // namespace auradesk
