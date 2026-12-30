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

#include "render/NodeLayout.hpp"
#include "view/NodeViewState.hpp"

namespace game::render {

inline bool isPointInsideCard(const view::NodeViewState& node, float x, float y) {
    const NodeLayout layout = makeNodeLayout(node.x, node.y);
    const bool insideCard =
        x >= layout.card.x && x <= layout.card.x + layout.card.width &&
        y >= layout.card.y && y <= layout.card.y + layout.card.height;
    const float dockX = x - layout.referenceDock.centerX;
    const float dockY = y - layout.referenceDock.centerY;
    const bool insideReferenceDock =
        dockX * dockX + dockY * dockY < layout.referenceDock.radius * layout.referenceDock.radius;
    return insideCard && !insideReferenceDock;
}

inline bool isPointInsideNextOutput(const view::NodeViewState& node, float x, float y) {
    const NodeLayout layout = makeNodeLayout(node.x, node.y);
    const float offsetX = x - layout.outputSocket.centerX;
    const float offsetY = y - layout.outputSocket.centerY;
    return offsetX * offsetX + offsetY * offsetY <=
           layout.outputSocket.radius * layout.outputSocket.radius;
}

inline bool isPointInsideNextInput(const view::NodeViewState& node, float x, float y) {
    return isPointInsideCard(node, x, y);
}

} // namespace game::render
