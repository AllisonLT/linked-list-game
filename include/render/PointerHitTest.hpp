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

namespace game::render {

inline bool isPointInsidePointerHitArea(
    float sourceX,
    float sourceY,
    float destinationX,
    float destinationY,
    float x,
    float y,
    float radius) {
    const float directionX = destinationX - sourceX;
    const float directionY = destinationY - sourceY;
    const float lengthSquared = directionX * directionX + directionY * directionY;
    if (lengthSquared == 0.0f) {
        const float offsetX = x - sourceX;
        const float offsetY = y - sourceY;
        return offsetX * offsetX + offsetY * offsetY <= radius * radius;
    }

    const float projection = std::clamp(
        ((x - sourceX) * directionX + (y - sourceY) * directionY) / lengthSquared,
        0.0f,
        1.0f);
    const float closestX = sourceX + projection * directionX;
    const float closestY = sourceY + projection * directionY;
    const float offsetX = x - closestX;
    const float offsetY = y - closestY;
    return offsetX * offsetX + offsetY * offsetY <= radius * radius;
}

} // namespace game::render
