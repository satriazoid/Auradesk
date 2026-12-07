#pragma once
#include <nlohmann/json.hpp>
#include <windows.h>
#include <string>
#include <fstream>
#include <chrono>
#include <thread>

namespace auradesk {

using json = nlohmann::json;

class StorageManager {
public:
    static StorageManager& Instance() {
        static StorageManager inst;
        return inst;
    }

    void Load() {
        m_path = GetDataPath();
        std::ifstream f(m_path);
        if (f.is_open()) {
            try {
                f >> m_data;
            } catch (...) {
                m_data = json::object();
            }
        }
        EnsureDefaults();
    }

    void MarkDirty() {
        m_dirty = true;
        m_lastChange = std::chrono::steady_clock::now();
    }

    void Tick() {
        if (!m_dirty) return;
        const auto now = std::chrono::steady_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastChange).count();
        if (elapsed >= 2000) {
            Save();
            m_dirty = false;
        }
    }

    void Save() {
        CreateDirectoryW(GetDataDir().c_str(), nullptr);
        std::ofstream f(m_path);
        if (f.is_open()) {
            f << m_data.dump(2);
        }
    }

    json& Data() { return m_data; }
    const json& Data() const { return m_data; }

    json& Settings() { return m_data["settings"]; }
    json& Workspaces() { return m_data["workspaces"]; }
    json& Tasks() { return m_data["tasks"]; }
    json& Schedules() { return m_data["schedules"]; }
    json& Projects() { return m_data["projects"]; }
    json& Habits() { return m_data["habits"]; }
    json& StickyNotes() { return m_data["sticky_notes"]; }
    json& QuickLaunch() { return m_data["quick_launch"]; }
    json& LearningLogs() { return m_data["learning_logs"]; }
    json& Agendas() { return m_data["agendas"]; }

private:
    StorageManager() = default;

    std::wstring GetDataDir() const {
        wchar_t* appData = nullptr;
        size_t len = 0;
        _wdupenv_s(&appData, &len, L"APPDATA");
        std::wstring dir = appData ? appData : L".";
        if (appData) free(appData);
        dir += L"\\AuraDesk";
        return dir;
    }

    std::string GetDataPath() const {
        std::wstring dir = GetDataDir();
        std::wstring file = dir + L"\\auradesk_data.json";
        int size = WideCharToMultiByte(CP_UTF8, 0, file.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string result(size > 0 ? size - 1 : 0, '\0');
        if (size > 0) WideCharToMultiByte(CP_UTF8, 0, file.c_str(), -1, result.data(), size, nullptr, nullptr);
        return result;
    }

    void EnsureDefaults() {
        if (!m_data.contains("settings")) m_data["settings"] = json::object();
        if (!m_data.contains("workspaces")) m_data["workspaces"] = json::array();
        if (!m_data.contains("tasks")) m_data["tasks"] = json::array();
        if (!m_data.contains("schedules")) m_data["schedules"] = json::array();
        if (!m_data.contains("projects")) m_data["projects"] = json::array();
        if (!m_data.contains("habits")) m_data["habits"] = json::array();
        if (!m_data.contains("sticky_notes")) m_data["sticky_notes"] = json::array();
        if (!m_data.contains("quick_launch")) m_data["quick_launch"] = json::array();
        if (!m_data.contains("learning_logs")) m_data["learning_logs"] = json::object();
        if (!m_data.contains("agendas")) m_data["agendas"] = json::object();

        auto& s = m_data["settings"];
        if (!s.contains("theme")) s["theme"] = "light";
        if (!s.contains("privacy_mode")) s["privacy_mode"] = false;
        if (!s.contains("active_workspace_id")) s["active_workspace_id"] = "";
    }

    json m_data = json::object();
    std::string m_path;
    bool m_dirty = false;
    std::chrono::steady_clock::time_point m_lastChange{};
};

} // namespace auradesk