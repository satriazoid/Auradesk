#pragma once
#include "Theme.hpp"
#include "widgets/ClockWidget.hpp"
#include "widgets/TodoWidget.hpp"
#include "widgets/ScheduleWidget.hpp"
#include "widgets/PomodoroWidget.hpp"
#include "widgets/KanbanWidget.hpp"
#include "widgets/CalendarWidget.hpp"
#include "widgets/HabitHeatmapWidget.hpp"
#include "widgets/ProductivityGaugeWidget.hpp"
#include <imgui.h>

namespace auradesk {

class MainDashboard {
public:
    MainDashboard();
    ~MainDashboard();

    void Draw(const Theme& theme, int width, int height);

private:
    void DrawRow1(const Theme& theme, int x, int y, int w, int h);
    void DrawRow2(const Theme& theme, int x, int y, int w, int h);
    void DrawRow3(const Theme& theme, int x, int y, int w, int h);
    void DrawRow4(const Theme& theme, int x, int y, int w, int h);
    void DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title);

    ClockWidget m_clock;
    TodoWidget m_todo;
    ScheduleWidget m_schedule;
    PomodoroWidget m_pomodoro;
    KanbanWidget m_kanban;
    CalendarWidget m_calendar;
    HabitHeatmapWidget m_habits;
    ProductivityGaugeWidget m_roadmap;
};

inline MainDashboard::MainDashboard() {}
inline MainDashboard::~MainDashboard() {}

inline void MainDashboard::Draw(const Theme& theme, int width, int height) {
    const int rowH = height / 4;

    DrawRow1(theme, 0, 0, width, rowH);
    DrawRow2(theme, 0, rowH, width, rowH);
    DrawRow3(theme, 0, rowH * 2, width, rowH);
    DrawRow4(theme, 0, rowH * 3, width, rowH);
}

inline void MainDashboard::DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p0(static_cast<float>(x), static_cast<float>(y));
    const ImVec2 p1(static_cast<float>(x + w), static_cast<float>(y + h));

    dl->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Card()[0], theme.Card()[1], theme.Card()[2], theme.Card()[3])), theme.Rounding());
    dl->AddRect(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Border()[0], theme.Border()[1], theme.Border()[2], theme.Border()[3])), theme.Rounding());

    const float pad = 8.0f;
    dl->AddText(ImVec2(p0.x + pad, p0.y + pad),
                ImGui::ColorConvertFloat4ToU32(ImVec4(theme.Text()[0], theme.Text()[1], theme.Text()[2], theme.Text()[3])),
                title);
}

inline void MainDashboard::DrawRow1(const Theme& theme, int x, int y, int w, int h) {
    m_clock.Draw(theme, x + 0, y, w * 4 / 12 - 4, h - 4);
    DrawCard(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4, "Weather");
    DrawCard(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4, "Workspace");
}

inline void MainDashboard::DrawRow2(const Theme& theme, int x, int y, int w, int h) {
    m_todo.Draw(theme, x + 0, y, w * 4 / 12 - 4, h - 4);
    m_schedule.Draw(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4);
    DrawCard(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4, "Sticky Notes");
}

inline void MainDashboard::DrawRow3(const Theme& theme, int x, int y, int w, int h) {
    m_pomodoro.Draw(theme, x + 0, y, w * 3 / 12 - 4, h - 4);
    m_kanban.Draw(theme, x + w * 3 / 12, y, w * 6 / 12 - 4, h - 4);
    DrawCard(theme, x + w * 9 / 12, y, w * 3 / 12 - 4, h - 4, "Launch");
}

inline void MainDashboard::DrawRow4(const Theme& theme, int x, int y, int w, int h) {
    m_calendar.Draw(theme, x + 0, y, w * 4 / 12 - 4, h - 4);
    m_roadmap.Draw(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4);
    m_habits.Draw(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4);
}

} // namespace auradesk