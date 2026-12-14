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
