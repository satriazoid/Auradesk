#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <nlohmann/json.hpp>

namespace auradesk {

class HabitHeatmapWidget {
public:
    HabitHeatmapWidget() = default;

    void Draw(const Theme& theme, int x, int y, int w, int h) {
        DrawCard(theme, x, y, w, h, "Learning Activity");

        auto& storage = StorageManager::Instance();
        auto& habits = storage.Habits();
        auto& learningLogs = storage.LearningLogs();

        // Menit belajar per tanggal dari learning_logs
        std::map<std::string, int> daily;
        if (learningLogs.is_object()) {
            for (auto& [date, val] : learningLogs.items()) {
                int mins = 0;
                if (val.is_number()) mins = val.get<int>();
                else if (val.is_object() && val.contains("minutes") && val["minutes"].is_number())
                    mins = val["minutes"].get<int>();
                daily[date] = mins;
            }
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 txtCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3]));
        const ImU32 dimCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3]));
        const ImU32 accCol = ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Accent()[0], theme.Accent()[1], theme.Accent()[2], theme.Accent()[3]));

        // --- Heatmap 26 minggu x 7 hari (GitHub-style) ---
        std::tm today{};
        {
            std::time_t t = std::time(nullptr);
            localtime_s(&today, &t);
        }
        std::tm start = today;
        start.tm_hour = 12;
        start.tm_mday -= 26 * 7;
        std::mktime(&start);
        while (WeekdayMon0(start) != 0) { start.tm_mday -= 1; std::mktime(&start); }

        const float cell = 11.0f, gap = 3.0f, step = cell + gap;
        const float hmX = static_cast<float>(x + 14);
        float hmY = static_cast<float>(y + 30);

        for (int wk = 0; wk < 26; wk++) {
            for (int dow = 0; dow < 7; dow++) {
                std::tm cur = start;
                cur.tm_mday += wk * 7 + dow;
                std::mktime(&cur);
                if (cur.tm_year > today.tm_year ||
                    (cur.tm_year == today.tm_year && cur.tm_yday > today.tm_yday)) break;

                const std::string key = DateKey(cur.tm_year + 1900, cur.tm_mon + 1, cur.tm_mday);
                int mins = 0;
                auto it = daily.find(key);
                if (it != daily.end()) mins = it->second;

                const ImU32 col = HeatColor(mins);
                const float cx = hmX + wk * step;
                const float cy = hmY + dow * step;
                dl->AddRectFilled(ImVec2(cx, cy), ImVec2(cx + cell, cy + cell), col, 2.0f);
            }
        }
        float hmBottom = hmY + 7 * step;

        dl->AddText(ImVec2(hmX, hmBottom + 2.0f), dimCol, "Kurang");
        for (int i = 0; i < 5; i++) {
            const float lx = hmX + 48.0f + i * (cell + 2.0f);
            dl->AddRectFilled(ImVec2(lx, hmBottom + 3.0f), ImVec2(lx + cell, hmBottom + 3.0f + cell),
                              HeatColor(i * 30), 2.0f);
        }
        dl->AddText(ImVec2(hmX + 48.0f + 5 * (cell + 2.0f) + 6.0f, hmBottom + 2.0f), dimCol, "Lengkap");

        // --- Weekly Habit Tracker (Sen-Min) ---
        float trY = hmBottom + 26.0f;
        if (trY < static_cast<float>(y + 34)) trY = static_cast<float>(y + 34);
        dl->AddText(ImVec2(static_cast<float>(x + 14), trY), accCol, "Weekly Tracker");
        trY += 18.0f;

        static const char* dayNames[7] = { "Sen","Sel","Rab","Kam","Jum","Sab","Min" };
        const float nameW = 60.0f;
        const float trX = static_cast<float>(x + 14);
        const float trW = static_cast<float>(w - 28) - nameW;
        const float tCell = trW / 7.0f;
        for (int i = 0; i < 7; i++) {
            ImVec2 ts = ImGui::CalcTextSize(dayNames[i]);
            dl->AddText(ImVec2(trX + nameW + i * tCell + (tCell - ts.x) / 2, trY), dimCol, dayNames[i]);
        }
        trY += 16.0f;

        int habitsDoneToday = 0;
        for (auto& hh : habits) {
            if (!hh.contains("name")) continue;
            const std::string hname = hh["name"].get<std::string>();
            const float rowH = 20.0f;
            if (trY + rowH > static_cast<float>(y + h) - 120.0f) break;

            ImVec2 ts = ImGui::CalcTextSize(hname.c_str());
            dl->AddText(ImVec2(trX, trY + (rowH - ts.y) / 2), txtCol, hname.c_str());

            auto& doneDates = hh["completed_dates"];
            for (int i = 0; i < 7; i++) {
                std::tm cur = today;
                cur.tm_mday -= (6 - i);
                std::mktime(&cur);
                std::string dk = DateKey(cur.tm_year + 1900, cur.tm_mon + 1, cur.tm_mday);
                bool done = doneDates.is_array() &&
                            std::find(doneDates.begin(), doneDates.end(), json(dk)) != doneDates.end();

                const float ccx = trX + nameW + i * tCell + tCell / 2.0f;
                const float ccy = trY + rowH / 2.0f;

                ImGui::SetCursorScreenPos(ImVec2(ccx - 9.0f, ccy - 9.0f));
                ImGui::PushID((hname + dk).c_str());
                if (ImGui::InvisibleButton("##chk", ImVec2(18, 18))) {
                    if (!doneDates.is_array()) doneDates = json::array();
                    if (done) {
                        for (auto it = doneDates.begin(); it != doneDates.end(); ++it) {
                            if (*it == json(dk)) { doneDates.erase(it); break; }
                        }
                    } else {
                        doneDates.push_back(dk);
                    }
                    storage.MarkDirty();
                    done = !done;
                }
                ImGui::PopID();

                if (done) {
                    dl->AddCircleFilled(ImVec2(ccx, ccy), 6.0f, accCol);
                } else {
                    dl->AddCircle(ImVec2(ccx, ccy), 6.0f, dimCol);
                }
            }
            trY += rowH;
        }

        // --- Gauge kepatuhan mingguan ---
        float gaugeY = static_cast<float>(y + h) - 104.0f;
        int totalSlots = 0, doneSlots = 0;
        for (auto& hh : habits) {
            if (!hh.contains("name")) continue;
            auto& doneDates = hh["completed_dates"];
            for (int i = 0; i < 7; i++) {
                std::tm cur = today;
                cur.tm_mday -= (6 - i);
                std::mktime(&cur);
                std::string dk = DateKey(cur.tm_year + 1900, cur.tm_mon + 1, cur.tm_mday);
                totalSlots++;
                if (doneDates.is_array() &&
                    std::find(doneDates.begin(), doneDates.end(), json(dk)) != doneDates.end())
                    doneSlots++;
            }
        }
        const float pct = totalSlots > 0 ? static_cast<float>(doneSlots) / static_cast<float>(totalSlots) : 0.0f;
        char gBuf[48];
        std::snprintf(gBuf, sizeof(gBuf), "Kepatuhan mingguan %d%% (%d/%d)",
                      static_cast<int>(pct * 100.0f), doneSlots, totalSlots);
        dl->AddText(ImVec2(static_cast<float>(x + 14), gaugeY), txtCol, gBuf);
        gaugeY += 16.0f;
        const float gaugeW = static_cast<float>(w - 28);
        dl->AddRectFilled(ImVec2(static_cast<float>(x + 14), gaugeY),
                          ImVec2(static_cast<float>(x + 14) + gaugeW * pct, gaugeY + 8.0f), accCol, 4.0f);
        dl->AddRect(ImVec2(static_cast<float>(x + 14), gaugeY),
                    ImVec2(static_cast<float>(x + 14) + gaugeW, gaugeY + 8.0f), dimCol, 4.0f);

        // --- Roadmap & Skill Progress (bar horizontal, klik untuk atur) ---
        float rmY = gaugeY + 16.0f;
        dl->AddText(ImVec2(static_cast<float>(x + 14), rmY), accCol, "Roadmap & Skill Progress");
        rmY += 18.0f;
        auto& skills = storage.Data()["skills"];
        static const char* skillNames[] = { "Excel", "SQL", "Python", "Power BI", "English" };
        for (int i = 0; i < 5; i++) {
            if (rmY + 16.0f > static_cast<float>(y + h) - 4.0f) break;
            if (!skills.contains(skillNames[i])) skills[skillNames[i]] = 0;
            int val = skills[skillNames[i]].get<int>();
            val = std::min(100, std::max(0, val));

            dl->AddText(ImVec2(static_cast<float>(x + 14), rmY + 1.0f), txtCol, skillNames[i]);

            const float barX = static_cast<float>(x + 14) + 66.0f;
            const float barW = static_cast<float>(w - 28) - 66.0f - 40.0f;
            const ImU32 barCol = ImGui::ColorConvertFloat4ToU32(
                ImVec4(0.20f + i * 0.06f, 0.70f, 0.45f, 1.0f));
            dl->AddRectFilled(ImVec2(barX, rmY), ImVec2(barX + barW * val / 100.0f, rmY + 12.0f), barCol, 3.0f);
            dl->AddRect(ImVec2(barX, rmY), ImVec2(barX + barW, rmY + 12.0f), dimCol, 3.0f);

            char pBuf[8];
            std::snprintf(pBuf, sizeof(pBuf), "%d%%", val);
            dl->AddText(ImVec2(barX + barW + 6.0f, rmY + 1.0f), txtCol, pBuf);

            ImGui::SetCursorScreenPos(ImVec2(barX, rmY));
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##skill", ImVec2(barW, 12.0f))) {
                val = static_cast<int>((ImGui::GetIO().MousePos.x - barX) / barW * 100.0f);
                skills[skillNames[i]] = std::min(100, std::max(0, val));
                storage.MarkDirty();
            }
            ImGui::PopID();

            rmY += 16.0f;
        }
    }

private:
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

    static std::string DateKey(int y, int m, int d) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
        return buf;
    }

    static int WeekdayMon0(std::tm& t) {
        std::mktime(&t);
        return (t.tm_wday + 6) % 7; // 0=Senin
    }

    static ImU32 HeatColor(int minutes) {
        if (minutes <= 0) return ImGui::ColorConvertFloat4ToU32(ImVec4(0.16f, 0.17f, 0.20f, 1.0f));
        if (minutes < 15) return ImGui::ColorConvertFloat4ToU32(ImVec4(0.15f, 0.45f, 0.25f, 1.0f));
        if (minutes < 30) return ImGui::ColorConvertFloat4ToU32(ImVec4(0.20f, 0.62f, 0.30f, 1.0f));
        if (minutes < 60) return ImGui::ColorConvertFloat4ToU32(ImVec4(0.30f, 0.80f, 0.35f, 1.0f));
        return ImGui::ColorConvertFloat4ToU32(ImVec4(0.40f, 0.95f, 0.45f, 1.0f));
    }
};

} // namespace auradesk
