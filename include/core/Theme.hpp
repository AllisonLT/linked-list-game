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

#include "render/Color.hpp"

#include <filesystem>
#include <vector>

namespace game::core {

struct Theme {
    struct Canvas {
        render::Color letterbox;
        render::Color background;
    };

    struct NodeCard {
        render::Color defaultFill;
        render::Color text;
        render::Color hoverGlow;
        render::Color selectedGlow;
        render::Color tapeSourceGlow;
        render::Color tapeTargetGlow;
        std::vector<render::Color> palette;
    };

    struct Pointer {
        render::Color normal;
        render::Color label;
        render::Color scissorsGlow;
        render::Color scissorsHighlight;
    };

    struct Workbench {
        struct Toolbox {
            render::Color border;
            render::Color surface;
            render::Color button;
            render::Color label;
            render::Color inactiveLabel;
            render::Color selected;
            render::Color error;
            render::Color errorGlow;
        };

        struct Clamp {
            render::Color body;
            render::Color inset;
            render::Color label;
            render::Color slotOutline;
            render::Color dropPreview;
        };

        struct TemplateScroll {
            render::Color shadow;
            render::Color paper;
            render::Color roll;
            render::Color text;
        };

        struct RubbishBin {
            render::Color lid;
            render::Color body;
            render::Color detail;
            render::Color label;
        };

        struct Drawers {
            render::Color frame;
            render::Color face;
            render::Color handle;
            render::Color label;
            render::Color codeBackground;
            render::Color codeHeader;
            render::Color codeBorder;
            render::Color codeText;
            render::Color codeMuted;
            render::Color codeActiveLine;
            render::Color codeErrorLine;
            render::Color codeErrorText;
        };

        render::Color border;
        render::Color surface;
        render::Color title;
        Toolbox toolbox;
        Clamp clamp;
        TemplateScroll templateScroll;
        RubbishBin rubbishBin;
        Drawers drawers;
    };

    Canvas canvas;
    NodeCard nodeCard;
    Pointer pointer;
    Workbench workbench;

    [[nodiscard]] static Theme loadFromFile(const std::filesystem::path& path);
};

} // namespace game::core
