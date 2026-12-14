#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace game::core {

class SplashScreen {
public:
    SplashScreen();
    ~SplashScreen();

    SplashScreen(const SplashScreen&) = delete;
    SplashScreen& operator=(const SplashScreen&) = delete;
    SplashScreen(SplashScreen&&) = delete;
    SplashScreen& operator=(SplashScreen&&) = delete;

    void setStatus(std::string_view status, float progress);
    void close();

private:
#ifdef _WIN32
    void runWindowThread();

    std::thread m_Thread;
    std::mutex m_Mutex;
    std::condition_variable m_ReadyCv;
    bool m_Ready = false;
    bool m_Closed = false;
    void* m_Hwnd = nullptr;
    std::wstring m_StatusText = L"Starting up";
    float m_TargetProgress = 0.08f;
    std::atomic<bool> m_CloseRequested{false};
#endif
};

} // namespace game::core
