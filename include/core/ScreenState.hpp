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

#include <array>
#include <string>
#include <string_view>

namespace game::core {

enum class AppScreen {
    Intro,
    Sandbox,
};

enum class IntroOption {
    Tutorial = 0,
    Levels = 1,
    Sandbox = 2,
};

struct IntroOptionInfo {
    IntroOption id;
    std::string_view title;
    std::string_view description;
    std::string_view badge;
    bool available;
};

inline constexpr std::array<IntroOptionInfo, 3> INTRO_OPTIONS{{
    {
        .id = IntroOption::Tutorial,
        .title = "Tutorial",
        .description = "Learn pointer basics",
        .badge = "[COMING SOON]",
        .available = false,
    },
    {
        .id = IntroOption::Levels,
        .title = "Levels",
        .description = "Solve list puzzles",
        .badge = "[COMING SOON]",
        .available = false,
    },
    {
        .id = IntroOption::Sandbox,
        .title = "Sandbox",
        .description = "Build & test freely",
        .badge = "[PLAY]",
        .available = true,
    },
}};

class ScreenController {
public:
    [[nodiscard]] AppScreen currentScreen() const noexcept {
        return m_Screen;
    }

    [[nodiscard]] const std::string& statusMessage() const noexcept {
        return m_StatusMessage;
    }

    bool selectIntroOption(IntroOption option) {
        switch (option) {
        case IntroOption::Sandbox:
            m_Screen = AppScreen::Sandbox;
            m_StatusMessage.clear();
            return true;
        case IntroOption::Tutorial:
            m_StatusMessage = "Tutorial mode is coming soon - try Sandbox!";
            return false;
        case IntroOption::Levels:
            m_StatusMessage = "Levels mode is coming soon - try Sandbox!";
            return false;
        }
        return false;
    }

    void returnToIntro() noexcept {
        m_Screen = AppScreen::Intro;
        m_StatusMessage.clear();
    }

    void clearStatusMessage() noexcept {
        m_StatusMessage.clear();
    }

private:
    AppScreen m_Screen = AppScreen::Intro;
    std::string m_StatusMessage;
};

} // namespace game::core
