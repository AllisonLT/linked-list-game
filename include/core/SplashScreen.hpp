/*
 * LinkedListGame - A Random Linked List Game
 * Copyright (C) 2026 Zi Ye
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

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
