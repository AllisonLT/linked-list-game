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

#include "core/ShaderProgram.hpp"

#include <filesystem>

namespace game::core {

class TextureRenderer {
public:
    explicit TextureRenderer(const std::filesystem::path& imagePath);
    ~TextureRenderer();

    TextureRenderer(const TextureRenderer&) = delete;
    TextureRenderer& operator=(const TextureRenderer&) = delete;

    void draw(float x, float y, float width, float height) const;

private:
    ShaderProgram m_Shader;
    GLuint m_Texture = 0;
    GLuint m_VertexArray = 0;
    GLuint m_VertexBuffer = 0;
};

} // namespace game::core
