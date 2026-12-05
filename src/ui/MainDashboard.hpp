#pragma once
#include "Theme.hpp"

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
};

inline MainDashboard::MainDashboard() {}
inline MainDashboard::~MainDashboard() {}

inline void MainDashboard::Draw(const Theme& theme, int width, int height) {
    // 12-column grid: each col = width / 12
    const int colW = width / 12;
    const int rowH = height / 4;

    DrawRow1(theme, 0, 0, width, rowH);
    DrawRow2(theme, 0, rowH, width, rowH);
    DrawRow3(theme, 0, rowH * 2, width, rowH);
    DrawRow4(theme, 0, rowH * 3, width, rowH);
}

inline void MainDashboard::DrawCard(const Theme& theme, int x, int y, int w, int h, const char* title) {
    // Draw rounded card background using theme
    // ImGui::GetWindowDrawList()->AddRectFilled(...)
    // ImGui::PushStyleColor(ImGuiCol_Text, theme.Text());
    // ImGui::Text("%s", title);
    // ImGui::PopStyleColor();
}

inline void MainDashboard::DrawRow1(const Theme& theme, int x, int y, int w, int h) {
    // Col 1-4: Clock & Greeting
    // Col 5-8: Weather
    // Col 9-12: Workspace Switcher + Daily Briefing
    DrawCard(theme, x + 0, y, w * 4 / 12 - 4, h - 4, "Clock");
    DrawCard(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4, "Weather");
    DrawCard(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4, "Workspace");
}

inline void MainDashboard::DrawRow2(const Theme& theme, int x, int y, int w, int h) {
    // Today's Focus (4 cols), Schedule (4 cols), Sticky Notes (4 cols)
    DrawCard(theme, x + 0, y, w * 4 / 12 - 4, h - 4, "Today's Focus");
    DrawCard(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4, "Schedule");
    DrawCard(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4, "Sticky Notes");
}

inline void MainDashboard::DrawRow3(const Theme& theme, int x, int y, int w, int h) {
    // Pomodoro (3 cols), Kanban (6 cols), Quick Launch (3 cols)
    DrawCard(theme, x + 0, y, w * 3 / 12 - 4, h - 4, "Pomodoro");
    DrawCard(theme, x + w * 3 / 12, y, w * 6 / 12 - 4, h - 4, "Kanban");
    DrawCard(theme, x + w * 9 / 12, y, w * 3 / 12 - 4, h - 4, "Launch");
}

inline void MainDashboard::DrawRow4(const Theme& theme, int x, int y, int w, int h) {
    // Calendar (4 cols), Roadmap (4 cols), Habits + Gauge (4 cols)
    DrawCard(theme, x + 0, y, w * 4 / 12 - 4, h - 4, "Calendar");
    DrawCard(theme, x + w * 4 / 12, y, w * 4 / 12 - 4, h - 4, "Roadmap");
    DrawCard(theme, x + w * 8 / 12, y, w * 4 / 12 - 4, h - 4, "Habits");
}

} // namespace auradesk