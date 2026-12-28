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

enum class CodeEntryKind {
    Statement,
    Comment,
    Error,
};

struct CodeEntry {
    std::string text;
    CodeEntryKind kind = CodeEntryKind::Statement;
};

class CodeLog {
public:
    static constexpr std::size_t MAX_ENTRIES = 200;

    void push(
        std::string text,
        CodeEntryKind kind = CodeEntryKind::Statement,
        std::size_t visibleLines = 6) {
        if (m_Entries.size() >= MAX_ENTRIES) {
            m_Entries.erase(m_Entries.begin());
        }
        m_Entries.push_back(CodeEntry{.text = std::move(text), .kind = kind});
        m_ScrollOffset = maxScrollOffset(visibleLines);
    }

    void clear() noexcept {
        m_Entries.clear();
        m_ScrollOffset = 0;
    }

    void scrollBy(int deltaLines, std::size_t visibleLines) noexcept {
        const std::size_t maxOffset = maxScrollOffset(visibleLines);
        if (deltaLines < 0) {
            const auto step = static_cast<std::size_t>(-deltaLines);
            m_ScrollOffset = step >= m_ScrollOffset ? 0 : (m_ScrollOffset - step);
        } else if (deltaLines > 0) {
            const auto step = static_cast<std::size_t>(deltaLines);
            m_ScrollOffset = std::min(maxOffset, m_ScrollOffset + step);
        } else {
            m_ScrollOffset = std::min(maxOffset, m_ScrollOffset);
        }
    }

    [[nodiscard]] const std::vector<CodeEntry>& entries() const noexcept {
        return m_Entries;
    }

    [[nodiscard]] bool empty() const noexcept {
        return m_Entries.empty();
    }

    [[nodiscard]] std::size_t size() const noexcept {
        return m_Entries.size();
    }

    [[nodiscard]] std::size_t scrollOffset() const noexcept {
        return m_ScrollOffset;
    }

    [[nodiscard]] std::size_t maxScrollOffset(std::size_t visibleLines) const noexcept {
        if (m_Entries.size() <= visibleLines) {
            return 0;
        }
        return m_Entries.size() - visibleLines;
    }

private:
    std::vector<CodeEntry> m_Entries;
    std::size_t m_ScrollOffset = 0;
};

} // namespace game::core
