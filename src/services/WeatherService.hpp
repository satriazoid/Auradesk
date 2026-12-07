#pragma once
#include "../Theme.hpp"
#include "../../core/StorageManager.hpp"
#include <imgui.h>
#include <winhttp.h>
#include <nlohmann/json.hpp>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <memory>
#include <ctime>
#include <cstdio>
#include <process.h>

#pragma comment(lib, "winhttp.lib")

namespace auradesk {

class WeatherService {
public:
    WeatherService() = default;
    ~WeatherService() { StopAsyncThread(); }

    WeatherService(const WeatherService&) = delete;
    WeatherService& operator=(const WeatherService&) = delete;

    void StartAsyncThread() {
        bool expected = false;
        if (!m_running.compare_exchange_strong(expected, true)) return;
        m_thread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, &WeatherService::ThreadProc, this, 0, nullptr));
    }

    void StopAsyncThread() {
        if (!m_running.exchange(false)) return;
        if (m_thread) {
            WaitForSingleObject(m_thread, 5000);
            CloseHandle(m_thread);
            m_thread = nullptr;
        }
    }

    std::shared_ptr<json> GetCurrentWeather() {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_snapshot.empty()) return nullptr;
        return std::make_shared<json>(m_snapshot);
    }

private:
    static unsigned __stdcall ThreadProc(void* p) {
        auto* self = static_cast<WeatherService*>(p);
        self->FetchWeather();
        while (self->m_running.load()) {
            for (int i = 0; i < 1800 && self->m_running.load(); i++) Sleep(1000); // 30 min refresh
            if (self->m_running.load()) self->FetchWeather();
        }
        return 0;
    }

    static std::string CityFromSettings() {
        auto& s = StorageManager::Instance().Settings();
        if (s.contains("city") && s["city"].is_string()) return s["city"].get<std::string>();
        return "Medan";
    }

    void FetchWeather() {
        const std::string city = CityFromSettings();

        HINTERNET hSession = WinHttpOpen(L"AuraDesk/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                         WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) return;
        WinHttpSetTimeouts(hSession, 5000, 5000, 5000, 10000);

        HINTERNET hConnect = WinHttpConnect(hSession, L"api.open-meteo.com",
                                            INTERNET_DEFAULT_HTTPS_PORT, 0);
        HINTERNET hRequest = nullptr;
        std::string body;

        if (hConnect) {
            const wchar_t* url = L"/v1/forecast?latitude=3.5952&longitude=98.6722"
                                 L"&current=temperature_2m,relative_humidity_2m,wind_speed_10m,weather_code";
            hRequest = WinHttpOpenRequest(hConnect, L"GET", url, nullptr,
                                          WINHTTP_NO_REFERRER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                          WINHTTP_FLAG_SECURE);
        }
        if (hRequest) {
            if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                   WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                WinHttpReceiveResponse(hRequest, nullptr)) {
                DWORD avail = 0;
                while (m_running.load() && WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                    std::vector<char> buf(avail);
                    DWORD read = 0;
                    if (!WinHttpReadData(hRequest, buf.data(), avail, &read)) break;
                    body.append(buf.data(), read);
                }
            }
        }
        if (hRequest) WinHttpCloseHandle(hRequest);
        if (hConnect) WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);

        if (body.empty()) return;
        try {
            json parsed = json::parse(body);
            if (!parsed.contains("current")) return;

            json snap = json::object();
            snap["city"] = city;
            snap["temperature_2m"] = parsed["current"].value("temperature_2m", 0.0);
            snap["relative_humidity_2m"] = parsed["current"].value("relative_humidity_2m", 0);
            snap["wind_speed_10m"] = parsed["current"].value("wind_speed_10m", 0.0);
            snap["weather_code"] = parsed["current"].value("weather_code", 0);

            std::time_t t = std::time(nullptr);
            std::tm tmv{};
            localtime_s(&tmv, &t);
            char tbuf[16];
            std::snprintf(tbuf, sizeof(tbuf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
            snap["updated_at"] = tbuf;

            std::lock_guard<std::mutex> lk(m_mtx);
            m_snapshot = snap;
        } catch (...) {
            // keep last good snapshot
        }
    }

    std::atomic<bool> m_running{false};
    HANDLE m_thread = nullptr;
    std::mutex m_mtx;
    json m_snapshot = json::object();
};

} // namespace auradesk
