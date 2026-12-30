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

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>

namespace game::core {

struct Theme;

struct ViewportRect {
    int x = 0;
    int y = 0;
    int width = 1280;
    int height = 720;
};

class Window {
public:
    static constexpr float TARGET_WIDTH = 1920.0f;
    static constexpr float TARGET_HEIGHT = 1080.0f;
    static constexpr float TARGET_ASPECT = TARGET_WIDTH / TARGET_HEIGHT;

    Window(int width, int height, const std::string& title, const Theme& theme);
    ~Window();

    bool shouldClose() const;
    void show();
    void setTitle(const std::string& title) const;
    void swapBuffers();
    void pollEvents();

    void beginRender();
    void endRender();

    GLFWwindow* getNativeWindow() const { return m_Window; }
    const ViewportRect& getViewport() const { return m_Viewport; }

private:
    void updateViewport(int windowWidth, int windowHeight);
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* m_Window = nullptr;
    const Theme& m_Theme;
    ViewportRect m_Viewport;
};

} // namespace game::core
