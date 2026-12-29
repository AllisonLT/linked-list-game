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

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace game::core {

struct HintEntry {
    std::string title;
    std::vector<std::string> lines;
};

enum class HintDrawerAction {
    UnlockedAndOpened,
    LockedAndClosed,
    Opened,
    Closed,
    LockedBlocked,
};

class HintDrawerState {
public:
    HintDrawerState()
        : m_Hints(defaultPlaceholderHints()) {}

    explicit HintDrawerState(std::vector<HintEntry> hints)
        : m_Hints(hints.empty() ? defaultPlaceholderHints() : std::move(hints)) {}

    [[nodiscard]] static std::vector<HintEntry> defaultPlaceholderHints() {
        return {
            {
                .title = "[01] PLACEHOLDER HINT",
                .lines = {
                    "Placeholder hint #1.",
                    "Clamp a node into curr or",
                    "temp to inspect and rewire",
                    "its outgoing next link.",
                },
            },
            {
                .title = "[02] PLACEHOLDER HINT",
                .lines = {
                    "Placeholder hint #2.",
                    "Use ADVANCE to step along",
                    "node->next, or Scissors to",
                    "set a pointer to nullptr.",
                },
            },
            {
                .title = "[03] PLACEHOLDER HINT",
                .lines = {
                    "Placeholder hint #3.",
                    "Level-specific hint text",
                    "will appear here once",
                    "puzzles are implemented.",
                },
            },
        };
    }

    HintDrawerAction interactWithKey() noexcept {
        if (!m_Unlocked) {
            m_Unlocked = true;
            m_Open = true;
            return HintDrawerAction::UnlockedAndOpened;
        }
        m_Unlocked = false;
        m_Open = false;
        return HintDrawerAction::LockedAndClosed;
    }

    HintDrawerAction interactWithoutKey() noexcept {
        if (!m_Unlocked) {
            return HintDrawerAction::LockedBlocked;
        }
        m_Open = !m_Open;
        return m_Open ? HintDrawerAction::Opened : HintDrawerAction::Closed;
    }

    bool previousHint() noexcept {
        if (m_CurrentIndex == 0) {
            return false;
        }
        --m_CurrentIndex;
        return true;
    }

    bool nextHint() noexcept {
        if (m_CurrentIndex + 1 >= m_Hints.size()) {
            return false;
        }
        ++m_CurrentIndex;
        return true;
    }

    void setHints(std::vector<HintEntry> hints) {
        m_Hints = hints.empty() ? defaultPlaceholderHints() : std::move(hints);
        m_CurrentIndex = std::min(m_CurrentIndex, m_Hints.size() - 1);
    }

    void reset() noexcept {
        m_Unlocked = false;
        m_Open = false;
        m_CurrentIndex = 0;
    }

    [[nodiscard]] bool unlocked() const noexcept {
        return m_Unlocked;
    }

    [[nodiscard]] bool open() const noexcept {
        return m_Open;
    }

    [[nodiscard]] std::size_t currentIndex() const noexcept {
        return m_CurrentIndex;
    }

    [[nodiscard]] std::size_t hintCount() const noexcept {
        return m_Hints.size();
    }

    [[nodiscard]] bool hasPrevious() const noexcept {
        return m_CurrentIndex > 0;
    }

    [[nodiscard]] bool hasNext() const noexcept {
        return m_CurrentIndex + 1 < m_Hints.size();
    }

    [[nodiscard]] const HintEntry& currentHint() const noexcept {
        return m_Hints.at(m_CurrentIndex);
    }

private:
    std::vector<HintEntry> m_Hints;
    std::size_t m_CurrentIndex = 0;
    bool m_Unlocked = false;
    bool m_Open = false;
};

} // namespace game::core
