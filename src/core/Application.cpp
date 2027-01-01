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

#include "core/Application.hpp"
#include "core/Input.hpp"
#include "core/SplashScreen.hpp"
#include "render/PointerHitTest.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace game::core {
namespace {

constexpr float WORKBENCH_X = 60.0f;
constexpr float WORKBENCH_Y = 50.0f;
constexpr float WORKBENCH_WIDTH = Window::TARGET_WIDTH - (2.0f * WORKBENCH_X);
constexpr float WORKBENCH_HEIGHT = (Window::TARGET_HEIGHT * 3.0f) / 5.0f;
constexpr float DRAWER_Y = WORKBENCH_Y + WORKBENCH_HEIGHT;
constexpr float DRAWER_HEIGHT = 50.0f;
constexpr float CODE_DRAWER_X = 80.0f;
constexpr float CODE_DRAWER_WIDTH = 1320.0f;
constexpr float CODE_DRAWER_TRAY_HEIGHT = 248.0f;
constexpr float CODE_DRAWER_HEADER_HEIGHT = 38.0f;
constexpr float CODE_DRAWER_LINE_HEIGHT = 29.0f;
constexpr std::size_t CODE_DRAWER_VISIBLE_LINES = 6;
constexpr render::Rectangle CODE_DRAWER_SCROLL_UP_BUTTON{
    CODE_DRAWER_X + CODE_DRAWER_WIDTH - 226.0f,
    DRAWER_Y + 13.0f,
    56.0f,
    26.0f,
};
constexpr render::Rectangle CODE_DRAWER_SCROLL_DOWN_BUTTON{
    CODE_DRAWER_X + CODE_DRAWER_WIDTH - 162.0f,
    DRAWER_Y + 13.0f,
    56.0f,
    26.0f,
};
constexpr render::Rectangle CODE_DRAWER_CLEAR_BUTTON{
    CODE_DRAWER_X + CODE_DRAWER_WIDTH - 98.0f,
    DRAWER_Y + 13.0f,
    76.0f,
    26.0f,
};
constexpr float RUBBISH_BIN_X = 1660.0f;
constexpr float RUBBISH_BIN_Y = DRAWER_Y + DRAWER_HEIGHT + 34.0f;
constexpr float RUBBISH_BIN_WIDTH = 150.0f;
constexpr float RUBBISH_BIN_HEIGHT = 160.0f;
constexpr render::Rectangle RUBBISH_BIN_DROP_AREA{
    RUBBISH_BIN_X - 12.0f,
    RUBBISH_BIN_Y - 12.0f,
    RUBBISH_BIN_WIDTH + 24.0f,
    RUBBISH_BIN_HEIGHT + 30.0f,
};
constexpr float HINT_DRAWER_X = 1450.0f;
constexpr float HINT_DRAWER_WIDTH = 380.0f;
constexpr float HINT_DRAWER_TRAY_HEIGHT = CODE_DRAWER_TRAY_HEIGHT;
constexpr float HINT_DRAWER_HEADER_HEIGHT = CODE_DRAWER_HEADER_HEIGHT;
constexpr float HINT_DRAWER_LINE_HEIGHT = CODE_DRAWER_LINE_HEIGHT;
constexpr render::Rectangle HINT_DRAWER_PREV_BUTTON{
    HINT_DRAWER_X + HINT_DRAWER_WIDTH - 110.0f,
    DRAWER_Y + 13.0f,
    42.0f,
    26.0f,
};
constexpr render::Rectangle HINT_DRAWER_NEXT_BUTTON{
    HINT_DRAWER_X + HINT_DRAWER_WIDTH - 62.0f,
    DRAWER_Y + 13.0f,
    42.0f,
    26.0f,
};
const std::filesystem::path INITIAL_SANDBOX_PATH{"assets/sandbox/initial.json"};
const std::filesystem::path SANDBOX_SAVE_PATH{"saves/sandbox.json"};
constexpr render::Rectangle INIT_BUTTON{
    WORKBENCH_X,
    Window::TARGET_HEIGHT - 58.0f,
    82.0f,
    34.0f,
};
constexpr render::Rectangle MENU_BUTTON{
    INIT_BUTTON.x + INIT_BUTTON.width + 12.0f,
    INIT_BUTTON.y,
    88.0f,
    INIT_BUTTON.height,
};
constexpr float INTRO_CARD_WIDTH = 340.0f;
constexpr float INTRO_CARD_HEIGHT = 280.0f;
constexpr float INTRO_CARD_GAP = 0.0f;
constexpr float INTRO_CARDS_Y = 415.0f;
constexpr float INTRO_CARDS_START_X =
    (Window::TARGET_WIDTH - ((3.0f * INTRO_CARD_WIDTH) + (2.0f * INTRO_CARD_GAP))) * 0.5f;
constexpr float INTRO_STATUS_DURATION = 2.6f;
constexpr float TOOLBOX_WIDTH = 255.0f;
constexpr float TOOLBOX_HEIGHT = 488.0f;
constexpr float TOOLBOX_X = WORKBENCH_X + WORKBENCH_WIDTH - TOOLBOX_WIDTH - 50.0f;
constexpr float TOOLBOX_Y = WORKBENCH_Y + 120.0f;
constexpr float TOOL_BUTTON_X = TOOLBOX_X + 34.0f;
constexpr float TOOL_BUTTON_Y = TOOLBOX_Y + 79.0f;
constexpr float TOOL_BUTTON_WIDTH = 187.0f;
constexpr float TOOL_BUTTON_HEIGHT = 66.0f;
constexpr float TOOL_BUTTON_GAP = 17.0f;
constexpr float TOOL_ICON_SIZE = 54.0f;
constexpr float HELD_TOOL_ICON_SIZE = 76.0f;
constexpr float CURR_CLAMP_CENTER_X = Window::TARGET_WIDTH / 2.0f;
constexpr float TEMP_CLAMP_CENTER_X = CURR_CLAMP_CENTER_X + 290.0f;
constexpr float CLAMP_Y = WORKBENCH_Y + 55.0f;
constexpr float CLAMP_SLOT_SIZE = render::NODE_CARD_WIDTH;
constexpr render::Rectangle CURR_CLAMP_SLOT{
    CURR_CLAMP_CENTER_X - (CLAMP_SLOT_SIZE / 2.0f),
    WORKBENCH_Y + 135.0f,
    CLAMP_SLOT_SIZE,
    CLAMP_SLOT_SIZE,
};
constexpr render::Rectangle KEY_TOOL_SLOT{
    TOOL_BUTTON_X,
    TOOL_BUTTON_Y + (2.0f * (TOOL_BUTTON_HEIGHT + TOOL_BUTTON_GAP)),
    TOOL_BUTTON_WIDTH,
    TOOL_BUTTON_HEIGHT,
};
constexpr render::Rectangle PAPERCLIP_TOOL_SLOT{
    TOOL_BUTTON_X,
    TOOL_BUTTON_Y + (3.0f * (TOOL_BUTTON_HEIGHT + TOOL_BUTTON_GAP)),
    TOOL_BUTTON_WIDTH,
    TOOL_BUTTON_HEIGHT,
};
constexpr render::Rectangle TEMP_CLAMP_SLOT{
    TEMP_CLAMP_CENTER_X - (CLAMP_SLOT_SIZE / 2.0f),
    WORKBENCH_Y + 135.0f,
    CLAMP_SLOT_SIZE,
    CLAMP_SLOT_SIZE,
};
constexpr render::Rectangle TAPE_TOOL_SLOT{
    TOOL_BUTTON_X,
    TOOL_BUTTON_Y,
    TOOL_BUTTON_WIDTH,
    TOOL_BUTTON_HEIGHT,
};
constexpr render::Rectangle SCISSORS_TOOL_SLOT{
    TOOL_BUTTON_X,
    TOOL_BUTTON_Y + TOOL_BUTTON_HEIGHT + TOOL_BUTTON_GAP,
    TOOL_BUTTON_WIDTH,
    TOOL_BUTTON_HEIGHT,
};
constexpr float ADVANCE_TOOL_WIDTH = 156.0f;
constexpr float ADVANCE_TOOL_HEIGHT = 38.0f;
constexpr float ADVANCE_TOOL_Y = WORKBENCH_Y + 8.0f;
constexpr render::Rectangle CURR_ADVANCE_TOOL_SLOT{
    CURR_CLAMP_CENTER_X - (ADVANCE_TOOL_WIDTH / 2.0f),
    ADVANCE_TOOL_Y,
    ADVANCE_TOOL_WIDTH,
    ADVANCE_TOOL_HEIGHT,
};
constexpr render::Rectangle TEMP_ADVANCE_TOOL_SLOT{
    TEMP_CLAMP_CENTER_X - (ADVANCE_TOOL_WIDTH / 2.0f),
    ADVANCE_TOOL_Y,
    ADVANCE_TOOL_WIDTH,
    ADVANCE_TOOL_HEIGHT,
};
constexpr int CIRCLE_SEGMENTS = 24;
constexpr float PI = 3.14159265358979323846f;
constexpr float ADVANCE_FEEDBACK_DURATION = 0.5f;
constexpr float ADVANCE_ANIMATION_DURATION = 0.18f;
constexpr float SCISSORS_POINTER_HIT_RADIUS = 20.0f;
constexpr float TAPE_DRAG_THRESHOLD = 8.0f;
constexpr float DECK_OFFSET_STEP = 16.0f;
constexpr std::size_t MAX_VISIBLE_DECK_LAYERS = 5;
constexpr float CURR_ADVANCE_STAGING_X = 520.0f;
constexpr float CURR_ADVANCE_STAGING_Y = CURR_CLAMP_SLOT.y + 10.0f;
constexpr float TEMP_ADVANCE_STAGING_X = 1030.0f;
constexpr float TEMP_ADVANCE_STAGING_Y = TEMP_CLAMP_SLOT.y + 245.0f;

constexpr bool isPointInsideRectangle(
    const render::Rectangle& rectangle,
    float x,
    float y) {
    return x >= rectangle.x && x <= rectangle.x + rectangle.width &&
           y >= rectangle.y && y <= rectangle.y + rectangle.height;
}

constexpr float toNormalizedDeviceX(float canvasX) {
    return (canvasX / Window::TARGET_WIDTH) * 2.0f - 1.0f;
}

constexpr float toNormalizedDeviceY(float canvasY) {
    return 1.0f - (canvasY / Window::TARGET_HEIGHT) * 2.0f;
}

constexpr unsigned int introGridHash(int a, int b, unsigned int salt) {
    unsigned int h = static_cast<unsigned int>(a) * 374761393u +
                     static_cast<unsigned int>(b) * 668265263u + salt * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

// Sign of vertical seam between (col, row) and (col + 1, row):
// +1.0f -> left cell has right tab, right cell has left cutout.
// -1.0f -> left cell has right cutout, right cell has left tab.
constexpr float introVerticalEdgeSign(int col, int row) {
    if (row == 0) {
        if (col == -1) {
            return -1.0f; // Tutorial gets a left tab into background col -1
        }
        if (col == 0 || col == 1 || col == 2) {
            return 1.0f; // Tutorial -> Levels -> Sandbox -> background col 3
        }
    }
    return (introGridHash(col, row, 1u) & 1u) == 0u ? 1.0f : -1.0f;
}

// Sign of horizontal seam between (col, row) and (col, row + 1):
// +1.0f -> upper cell has bottom tab, lower cell has top cutout.
// -1.0f -> upper cell has bottom cutout, lower cell has top tab.
constexpr float introHorizontalEdgeSign(int col, int row) {
    return (introGridHash(col, row, 2u) & 1u) == 0u ? 1.0f : -1.0f;
}

// Returns (left, right, top, bottom) where +1 = protruding tab, -1 = concave cutout.
glm::vec4 introPuzzleSides(int col, int row) {
    return {
        -introVerticalEdgeSign(col - 1, row),
        introVerticalEdgeSign(col, row),
        -introHorizontalEdgeSign(col, row - 1),
        introHorizontalEdgeSign(col, row),
    };
}

constexpr render::Rectangle introPuzzleCellRect(int col, int row) {
    return {
        INTRO_CARDS_START_X + static_cast<float>(col) * (INTRO_CARD_WIDTH + INTRO_CARD_GAP),
        INTRO_CARDS_Y + static_cast<float>(row) * (INTRO_CARD_HEIGHT + INTRO_CARD_GAP),
        INTRO_CARD_WIDTH,
        INTRO_CARD_HEIGHT,
    };
}

render::Color pastelColorFromHsv(float hueDegrees, float saturation, float value) {
    const float h = std::fmod(hueDegrees, 360.0f) / 60.0f;
    const float c = value * saturation;
    const float x = c * (1.0f - std::abs(std::fmod(h, 2.0f) - 1.0f));
    const float m = value - c;
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    if (h < 1.0f) {
        r = c;
        g = x;
    } else if (h < 2.0f) {
        r = x;
        g = c;
    } else if (h < 3.0f) {
        g = c;
        b = x;
    } else if (h < 4.0f) {
        g = x;
        b = c;
    } else if (h < 5.0f) {
        r = x;
        b = c;
    } else {
        r = c;
        b = x;
    }
    return {
        .red = std::clamp(r + m, 0.0f, 1.0f),
        .green = std::clamp(g + m, 0.0f, 1.0f),
        .blue = std::clamp(b + m, 0.0f, 1.0f),
        .alpha = 1.0f,
    };
}

} // namespace

Application::Application(SplashScreen* splash) {
    const auto updateSplash = [splash](std::string_view status, float progress) {
        if (splash) {
            splash->setStatus(status, progress);
        }
    };

    updateSplash("Loading theme", 0.10f);
    m_Theme = std::make_unique<Theme>(Theme::loadFromFile("assets/themes/test/colors.json"));

    updateSplash("Initializing OpenGL", 0.25f);
    m_Window = std::make_unique<Window>(1280, 720, "Linked List Game", *m_Theme);
    Input::init(m_Window.get());

    updateSplash("Compiling shaders", 0.40f);
    m_ColorShader = std::make_unique<ShaderProgram>(
        "assets/shaders/solid_color.vert",
        "assets/shaders/solid_color.frag");
    m_NodeCardShader = std::make_unique<ShaderProgram>(
        "assets/shaders/node_card.vert",
        "assets/shaders/node_card.frag");
    m_WoodShader = std::make_unique<ShaderProgram>(
        "assets/shaders/wood.vert",
        "assets/shaders/wood.frag");
    m_RubbishBinShader = std::make_unique<ShaderProgram>(
        "assets/shaders/rubbish_bin.vert",
        "assets/shaders/rubbish_bin.frag");
    m_ScrollShader = std::make_unique<ShaderProgram>(
        "assets/shaders/scroll.vert",
        "assets/shaders/scroll.frag");
    m_TapePointerShader = std::make_unique<ShaderProgram>(
        "assets/shaders/tape_pointer.vert",
        "assets/shaders/tape_pointer.frag");
    m_JigsawPieceShader = std::make_unique<ShaderProgram>(
        "assets/shaders/jigsaw_piece.vert",
        "assets/shaders/jigsaw_piece.frag");

    updateSplash("Loading fonts", 0.55f);
    m_RobotoMonoValueTextRenderer = std::make_unique<TextRenderer>(
        "assets/fonts/RobotoMono-Regular.ttf",
        48);
    m_RobotoMonoPointerTextRenderer = std::make_unique<TextRenderer>(
        "assets/fonts/RobotoMono-Regular.ttf",
        20);
    m_RobotoRegularTextRenderer = std::make_unique<TextRenderer>(
        "assets/fonts/Roboto-Regular.ttf",
        32);
    m_TitleTextRenderer = std::make_unique<TextRenderer>(
        "assets/fonts/Roboto-Regular.ttf",
        84);

    updateSplash("Loading textures", 0.78f);
    m_TapeInactiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/tape_inactive.png");
    m_TapeActiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/tape_active.png");
    m_ScissorsInactiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/scissors_inactive.png");
    m_ScissorsActiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/scissors_active.png");
    m_KeyInactiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/key_inactive.png");
    m_KeyActiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/key_active.png");
    m_PaperclipInactiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/paperclip_inactive.png");
    m_PaperclipActiveTexture = std::make_unique<TextureRenderer>(
        "assets/themes/test/tools/paperclip_active.png");

    updateSplash("Preparing workbench", 0.94f);
    std::error_code error;
    const bool hasSave = std::filesystem::exists(SANDBOX_SAVE_PATH, error);
    if (error) {
        throw std::runtime_error("Failed to inspect sandbox save state: " + error.message());
    }
    loadSandbox(hasSave ? SANDBOX_SAVE_PATH : INITIAL_SANDBOX_PATH);
    if (!hasSave) {
        saveSandbox();
    }
    createRectangleRenderer();
    m_IntroPuzzleSeed = static_cast<unsigned int>(m_RandomEngine());

    updateSplash("Ready", 1.0f);
    render();
    m_Window->show();
    render();
    if (splash) {
        splash->close();
    }
}

Application::~Application() {
    if (m_NodeCardVertexBuffer != 0) {
        glDeleteBuffers(1, &m_NodeCardVertexBuffer);
    }
    if (m_NodeCardVertexArray != 0) {
        glDeleteVertexArrays(1, &m_NodeCardVertexArray);
    }
    if (m_RectangleVertexBuffer != 0) {
        glDeleteBuffers(1, &m_RectangleVertexBuffer);
    }
    if (m_RectangleVertexArray != 0) {
        glDeleteVertexArrays(1, &m_RectangleVertexArray);
    }
}

void Application::processInput() {
    updateInteraction();

    if (Input::isKeyJustPressed(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(m_Window->getNativeWindow(), true);
    }

    if (Input::isMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT)) {
        glm::vec2 mousePos = Input::getMousePosition();
        std::cout << "[Click] Virtual Canvas: (" << mousePos.x << ", " << mousePos.y << ")"
                  << " | Inside Canvas: " << (Input::isMouseInsideCanvas() ? "YES" : "NO") << "\n";
    }
}

void Application::update(float deltaTime) {
    if (m_ScreenController.currentScreen() == AppScreen::Intro) {
        const std::optional<IntroOption> hoveredOption =
            Input::isMouseInsideCanvas()
                ? introOptionAt(Input::getMousePosition().x, Input::getMousePosition().y)
                : std::nullopt;
        constexpr float hoverSpeed = 9.0f;
        for (std::size_t index = 0; index < m_IntroCardHoverAmounts.size(); ++index) {
            const float target =
                hoveredOption && static_cast<std::size_t>(*hoveredOption) == index ? 1.0f : 0.0f;
            float& amount = m_IntroCardHoverAmounts[index];
            if (amount < target) {
                amount = std::min(target, amount + deltaTime * hoverSpeed);
            } else if (amount > target) {
                amount = std::max(target, amount - deltaTime * hoverSpeed);
            }
        }
        if (m_IntroStatusRemaining > 0.0f) {
            m_IntroStatusRemaining = std::max(0.0f, m_IntroStatusRemaining - deltaTime);
            if (m_IntroStatusRemaining == 0.0f) {
                m_ScreenController.clearStatusMessage();
            }
        }

        m_Window->setTitle("LinkedListGame");
        Input::update();
        return;
    }

    const auto updateAdvanceFeedback = [deltaTime](
                                           AdvanceFeedback& feedback,
                                           float& feedbackRemaining) {
        if (feedbackRemaining > 0.0f) {
            feedbackRemaining = std::max(0.0f, feedbackRemaining - deltaTime);
            if (feedbackRemaining == 0.0f) {
                feedback = AdvanceFeedback::None;
            }
        }
    };
    updateAdvanceFeedback(m_CurrAdvanceFeedback, m_CurrAdvanceFeedbackRemaining);
    updateAdvanceFeedback(m_TempAdvanceFeedback, m_TempAdvanceFeedbackRemaining);

    constexpr float drawerAnimationSpeed = 6.5f;
    const auto updateDrawerAmount = [deltaTime](float& openAmount, bool isOpen) {
        const float target = isOpen ? 1.0f : 0.0f;
        if (openAmount < target) {
            openAmount = std::min(target, openAmount + deltaTime * drawerAnimationSpeed);
        } else if (openAmount > target) {
            openAmount = std::max(target, openAmount - deltaTime * drawerAnimationSpeed);
        }
    };
    updateDrawerAmount(m_CodeDrawerOpenAmount, m_CodeDrawerOpen);
    updateDrawerAmount(m_HintDrawerOpenAmount, m_HintDrawer.open());

    if (m_HintLockedFeedbackRemaining > 0.0f) {
        m_HintLockedFeedbackRemaining = std::max(0.0f, m_HintLockedFeedbackRemaining - deltaTime);
    }

    constexpr float binLidAnimationSpeed = 8.5f;
    const float binLidTarget = isRubbishBinDropTarget() ? 1.0f : 0.0f;
    if (m_RubbishBinOpenAmount < binLidTarget) {
        m_RubbishBinOpenAmount =
            std::min(binLidTarget, m_RubbishBinOpenAmount + deltaTime * binLidAnimationSpeed);
    } else if (m_RubbishBinOpenAmount > binLidTarget) {
        m_RubbishBinOpenAmount =
            std::max(binLidTarget, m_RubbishBinOpenAmount - deltaTime * binLidAnimationSpeed);
    }

    if (!m_NodeAnimations.empty()) {
        for (NodeMoveAnimation& animation : m_NodeAnimations) {
            animation.progress = std::min(
                1.0f,
                animation.progress + (deltaTime / ADVANCE_ANIMATION_DURATION));
            const float inv = 1.0f - animation.progress;
            const float eased = 1.0f - (inv * inv * inv);
            view::NodeViewState& visual =
                findNodeVisual(animation.node.example->nodes, animation.node.id);
            visual.x = animation.startX + (animation.targetX - animation.startX) * eased;
            visual.y = animation.startY + (animation.targetY - animation.startY) * eased;
        }
        std::erase_if(
            m_NodeAnimations,
            [](const NodeMoveAnimation& animation) { return animation.progress >= 1.0f; });
    }

    const glm::vec2 mouse = Input::getMousePosition();
    std::ostringstream title;
    title << "Linked List Game | Canvas mouse: (" << static_cast<int>(mouse.x) << ", "
          << static_cast<int>(mouse.y) << ")"
          << (Input::isMouseInsideCanvas() ? "" : " - outside canvas");
    m_Window->setTitle(title.str());

    Input::update();
}

void Application::render() {
    m_Window->beginRender();
    if (m_ScreenController.currentScreen() == AppScreen::Intro) {
        renderIntroScreen();
    } else {
        renderSandboxScreen();
    }
    m_Window->endRender();
}

void Application::renderIntroScreen() const {
    const Theme& theme = *m_Theme;

    const auto drawJigsawPiece = [this](
                                     const render::Rectangle& rect,
                                     const glm::vec4& sides,
                                     const Color& pieceColor,
                                     const Color& glowColor,
                                     float glowRadius,
                                     float elevation,
                                     bool subtle) {
        const float basePad = subtle ? 14.0f : 42.0f;
        const float tabExtra = 62.0f;
        const float padLeft = basePad + (sides.x > 0.5f ? tabExtra : 0.0f);
        const float padRight = (subtle ? 14.0f : 56.0f) + (sides.y > 0.5f ? tabExtra : 0.0f);
        const float padTop = basePad + (sides.z > 0.5f ? tabExtra : 0.0f);
        const float padBottom = (subtle ? 18.0f : 60.0f) + (sides.w > 0.5f ? tabExtra : 0.0f);

        const float left = rect.x - padLeft;
        const float top = rect.y - padTop;
        const float right = rect.x + rect.width + padRight;
        const float bottom = rect.y + rect.height + padBottom;

        const float vertices[] = {
            toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
            toNormalizedDeviceX(right), toNormalizedDeviceY(top), right, top,
            toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
            toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
            toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
            toNormalizedDeviceX(left), toNormalizedDeviceY(bottom), left, bottom,
        };

        m_JigsawPieceShader->use();
        m_JigsawPieceShader->setVec4("u_PieceRect", rect.x, rect.y, rect.width, rect.height);
        m_JigsawPieceShader->setVec4("u_Sides", sides.x, sides.y, sides.z, sides.w);
        m_JigsawPieceShader->setVec4(
            "u_PieceColor",
            pieceColor.red,
            pieceColor.green,
            pieceColor.blue,
            pieceColor.alpha);
        m_JigsawPieceShader->setVec4(
            "u_GlowColor",
            glowColor.red,
            glowColor.green,
            glowColor.blue,
            glowColor.alpha);
        m_JigsawPieceShader->setFloat("u_GlowRadius", glowRadius);
        m_JigsawPieceShader->setFloat("u_Elevation", elevation);
        m_JigsawPieceShader->setFloat("u_Subtle", subtle ? 1.0f : 0.0f);

        glBindVertexArray(m_NodeCardVertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    };

    // 0. Unselectable, randomly tinted very-light pastel background jigsaw pieces
    constexpr Color noGlow{0.0f, 0.0f, 0.0f, 0.0f};
    for (int row = -2; row <= 2; ++row) {
        for (int col = -2; col <= 4; ++col) {
            if (row == 0 && col >= 0 && col <= 2) {
                continue;
            }
            const unsigned int h1 = introGridHash(col, row, m_IntroPuzzleSeed ^ 0x9e3779b9u);
            const unsigned int h2 = introGridHash(col, row, m_IntroPuzzleSeed ^ 0x7f4a7c15u);
            const float hue = static_cast<float>(h1 & 1023u) * (360.0f / 1024.0f);
            const float sat = 0.10f + (static_cast<float>(h2 & 255u) / 255.0f) * 0.11f;
            const float val = 0.92f + (static_cast<float>((h2 >> 8u) & 255u) / 255.0f) * 0.06f;
            const Color pieceColor = pastelColorFromHsv(hue, sat, val);
            drawJigsawPiece(
                introPuzzleCellRect(col, row),
                introPuzzleSides(col, row),
                pieceColor,
                noGlow,
                0.0f,
                0.0f,
                true);
        }
    }

    // 1. Title in the top middle
    constexpr std::string_view title = "LinkedListGame";
    const float titleWidth = m_TitleTextRenderer->measureWidth(title);
    const float titleX = (Window::TARGET_WIDTH - titleWidth) * 0.5f;
    constexpr float titleY = 230.0f;
    m_TitleTextRenderer->draw(
        title,
        titleX + 2.0f,
        titleY + 3.0f,
        1.0f,
        1.0f,
        1.0f,
        0.55f);
    m_TitleTextRenderer->draw(
        title,
        titleX,
        titleY,
        theme.pointer.label.red,
        theme.pointer.label.green,
        theme.pointer.label.blue,
        theme.pointer.label.alpha);

    // 2. Three tightly interlocked interactive jigsaw pieces: Tutorial, Levels, Sandbox
    // Draw hovered piece last so it lifts cleanly above its neighbors.
    const std::vector<Color>& palette = theme.nodeCard.palette;
    const std::array<std::size_t, 3> paletteIndices{3, 2, 0};
    std::array<std::size_t, 3> drawOrder{0, 1, 2};
    std::stable_sort(
        drawOrder.begin(),
        drawOrder.end(),
        [this](std::size_t a, std::size_t b) {
            return m_IntroCardHoverAmounts[a] < m_IntroCardHoverAmounts[b];
        });

    for (const std::size_t index : drawOrder) {
        const IntroOptionInfo& option = INTRO_OPTIONS[index];
        const float hover = m_IntroCardHoverAmounts[index];
        const float easedHover = hover * hover * (3.0f - 2.0f * hover);
        render::Rectangle rect = introCardRect(index);
        rect.y -= easedHover * 5.0f;
        const glm::vec4 sides = introPuzzleSides(static_cast<int>(index), 0);

        const Color pieceColor =
            palette.empty()
                ? theme.nodeCard.defaultFill
                : palette[paletteIndices[index] % palette.size()];

        Color glowColor =
            option.available ? theme.nodeCard.hoverGlow : theme.workbench.toolbox.errorGlow;
        glowColor.alpha = easedHover * 0.85f;
        const float glowRadius = 26.0f;
        const float elevation = easedHover * 0.85f;

        drawJigsawPiece(rect, sides, pieceColor, glowColor, glowRadius, elevation, false);

        // Center the label inside the solid body region (accounting for cutouts)
        const float leftInset = sides.x < -0.5f ? 58.0f : 0.0f;
        const float rightInset = sides.y < -0.5f ? 58.0f : 0.0f;
        const float textAreaLeft = rect.x + leftInset;
        const float textAreaWidth = rect.width - leftInset - rightInset;
        const float labelWidth = m_RobotoMonoValueTextRenderer->measureWidth(option.title);
        const float labelX = textAreaLeft + (textAreaWidth - labelWidth) * 0.5f;
        const float labelY = rect.y + (rect.height + 32.0f) * 0.5f;

        m_RobotoMonoValueTextRenderer->draw(
            option.title,
            labelX + 2.0f,
            labelY + 3.0f,
            0.02f,
            0.04f,
            0.08f,
            0.42f);
        m_RobotoMonoValueTextRenderer->draw(
            option.title,
            labelX,
            labelY,
            theme.nodeCard.text.red,
            theme.nodeCard.text.green,
            theme.nodeCard.text.blue,
            theme.nodeCard.text.alpha);
    }

    // Notification when Tutorial or Levels is clicked
    if (!m_ScreenController.statusMessage().empty() && m_IntroStatusRemaining > 0.0f) {
        const float fade = std::clamp(m_IntroStatusRemaining / 0.45f, 0.0f, 1.0f);
        const std::string& msg = m_ScreenController.statusMessage();
        const float msgW = m_RobotoRegularTextRenderer->measureWidth(msg);
        const float msgX = (Window::TARGET_WIDTH - msgW) * 0.5f;
        constexpr float msgY = 790.0f;
        m_RobotoRegularTextRenderer->draw(
            msg,
            msgX,
            msgY,
            theme.pointer.label.red,
            theme.pointer.label.green,
            theme.pointer.label.blue,
            fade);
    }

    // 3. GPL v3 License note in the bottom-left corner
    constexpr std::string_view licenseNote = "Copyright (C) 2026 Zi Ye  |  GNU GPL v3";
    m_RobotoMonoPointerTextRenderer->draw(
        licenseNote,
        28.0f,
        Window::TARGET_HEIGHT - 24.0f,
        theme.pointer.label.red,
        theme.pointer.label.green,
        theme.pointer.label.blue,
        0.72f);
}

void Application::renderSandboxScreen() const {
    drawWorkbench();
    drawExampleConnections(m_CorrectExample);
    const auto drawNode = [this](const NodeReference& reference) {
        const view::NodeViewState& node = findNodeVisual(reference.example->nodes, reference.id);
        drawNodeCard(*reference.example, node);
        drawNodeText(*reference.example, node);
    };
    for (const NodeReference& reference : m_DrawOrder) {
        if (isDeckMember(reference)) {
            continue;
        }
        if (const std::optional<std::size_t> deckIndex = deckIndexForLead(reference)) {
            const DeckState& deck = m_Decks.at(*deckIndex);
            for (auto member = deck.members.rbegin(); member != deck.members.rend(); ++member) {
                drawNode({.example = deck.lead.example, .id = member->id});
            }
        }
        drawNode(reference);
    }
    drawHeadIndicator(m_CorrectExample);
    drawClamp(CURR_CLAMP_CENTER_X, "curr", m_CurrNode);
    drawClamp(TEMP_CLAMP_CENTER_X, "temp", m_TempNode);
    const bool anyDrawerOpen =
        m_CodeDrawerOpenAmount > 0.001f || m_HintDrawerOpenAmount > 0.001f;
    if (anyDrawerOpen) {
        if (m_CodeDrawerOpenAmount > 0.001f) {
            drawCodeDrawer();
        }
        if (m_HintDrawerOpenAmount > 0.001f) {
            drawHintDrawer();
        }
        if (m_DragState) {
            for (auto downstream = m_DragState->downstreamNodes.rbegin();
                 downstream != m_DragState->downstreamNodes.rend();
                 ++downstream) {
                drawNode({.example = m_DragState->node.example, .id = downstream->id});
            }
            drawNode(m_DragState->node);
            if (const std::optional<model::NodeId> headId = m_CorrectExample.list.head()) {
                const bool headIsDragged =
                    m_DragState->node.id == *headId ||
                    std::any_of(
                        m_DragState->downstreamNodes.begin(),
                        m_DragState->downstreamNodes.end(),
                        [headId](const DraggedNode& candidate) { return candidate.id == *headId; });
                if (headIsDragged) {
                    drawHeadIndicator(m_CorrectExample);
                }
            }
        }
    }
    drawTapePreview();
    drawHeldTool();
}

void Application::updateInteraction() {
    if (m_ScreenController.currentScreen() == AppScreen::Intro) {
        updateIntroInteraction();
    } else {
        updateSandboxInteraction();
    }
}

void Application::updateIntroInteraction() {
    if (!Input::isMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT) || !Input::isMouseInsideCanvas()) {
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    const std::optional<IntroOption> clicked = introOptionAt(mouse.x, mouse.y);
    if (!clicked) {
        return;
    }

    if (m_ScreenController.selectIntroOption(*clicked)) {
        enterSandbox();
    } else {
        m_IntroStatusRemaining = INTRO_STATUS_DURATION;
    }
}

void Application::updateSandboxInteraction() {
    const glm::vec2 mouse = Input::getMousePosition();
    const bool leftJustPressed = Input::isMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT);
    if (leftJustPressed) {
        finishNodeAnimations();
    }

    if (m_CodeDrawerOpenAmount > 0.5f && Input::isMouseInsideCanvas() &&
        isPointInsideRectangle(codeDrawerBoundsRect(), mouse.x, mouse.y)) {
        const float scrollY = Input::getScrollDeltaY();
        if (scrollY > 0.0f) {
            m_CodeLog.scrollBy(-1, CODE_DRAWER_VISIBLE_LINES);
        } else if (scrollY < 0.0f) {
            m_CodeLog.scrollBy(1, CODE_DRAWER_VISIBLE_LINES);
        }
    }
    if (m_HintDrawerOpenAmount > 0.5f && Input::isMouseInsideCanvas() &&
        isPointInsideRectangle(hintDrawerBoundsRect(), mouse.x, mouse.y)) {
        const float scrollY = Input::getScrollDeltaY();
        if (scrollY > 0.0f) {
            m_HintDrawer.previousHint();
        } else if (scrollY < 0.0f) {
            m_HintDrawer.nextHint();
        }
    }

    const bool openDrawerControlsActive = m_CodeDrawerOpen && m_CodeDrawerOpenAmount > 0.85f;
    const bool clickedOpenCodeDrawerFace =
        leftJustPressed && m_CodeDrawerOpenAmount > 0.05f &&
        isPointInsideRectangle(codeDrawerFaceRect(), mouse.x, mouse.y);
    const bool clickedCodeScrollUp =
        leftJustPressed && openDrawerControlsActive &&
        isPointInsideRectangle(CODE_DRAWER_SCROLL_UP_BUTTON, mouse.x, mouse.y);
    const bool clickedCodeScrollDown =
        leftJustPressed && openDrawerControlsActive &&
        isPointInsideRectangle(CODE_DRAWER_SCROLL_DOWN_BUTTON, mouse.x, mouse.y);
    const bool clickedCodeClear =
        leftJustPressed && openDrawerControlsActive &&
        isPointInsideRectangle(CODE_DRAWER_CLEAR_BUTTON, mouse.x, mouse.y);
    const bool openHintDrawerControlsActive =
        m_HintDrawer.open() && m_HintDrawerOpenAmount > 0.85f;
    const bool clickedOpenHintDrawerFace =
        leftJustPressed && m_HintDrawerOpenAmount > 0.05f &&
        isPointInsideRectangle(hintDrawerFaceRect(), mouse.x, mouse.y);
    const bool clickedHintPrev =
        leftJustPressed && openHintDrawerControlsActive &&
        isPointInsideRectangle(HINT_DRAWER_PREV_BUTTON, mouse.x, mouse.y);
    const bool clickedHintNext =
        leftJustPressed && openHintDrawerControlsActive &&
        isPointInsideRectangle(HINT_DRAWER_NEXT_BUTTON, mouse.x, mouse.y);
    const bool blockedByOpenDrawer =
        leftJustPressed && isPointBlockedByOpenDrawer(mouse.x, mouse.y);

    const std::optional<HeldTool> clickedTool =
        leftJustPressed
            ? toolAt(mouse.x, mouse.y)
            : std::nullopt;
    const std::optional<ClampTarget> clickedAdvance =
        leftJustPressed
            ? advanceToolAt(mouse.x, mouse.y)
            : std::nullopt;
    const std::optional<ClampTarget> clickedEmptyClampSlot =
        leftJustPressed &&
                m_HeldTool == HeldTool::None
            ? emptyClampSlotAt(mouse.x, mouse.y)
            : std::nullopt;
    const bool clickedInit =
        leftJustPressed &&
        isInitButtonAt(mouse.x, mouse.y);
    const bool clickedMenu =
        leftJustPressed &&
        isMenuButtonAt(mouse.x, mouse.y);
    const bool clickedClosedCodeDrawerFace =
        leftJustPressed && m_CodeDrawerOpenAmount <= 0.05f &&
        isPointInsideRectangle(codeDrawerFaceRect(), mouse.x, mouse.y);
    const bool clickedClosedHintDrawerFace =
        leftJustPressed && m_HintDrawerOpenAmount <= 0.05f &&
        isPointInsideRectangle(hintDrawerFaceRect(), mouse.x, mouse.y);
    const bool nodeHasInputPriority =
        leftJustPressed &&
        m_HeldTool == HeldTool::None &&
        !isPointBlockedByOpenDrawer(mouse.x, mouse.y) &&
        findTopmostCard(mouse.x, mouse.y).has_value();

    const auto handleHintDrawerFaceClick = [this]() {
        if (m_HeldTool == HeldTool::Key) {
            m_HintDrawer.interactWithKey();
            m_HintLockedFeedbackRemaining = 0.0f;
            m_HeldTool = HeldTool::None;
        } else if (m_HintDrawer.interactWithoutKey() == HintDrawerAction::LockedBlocked) {
            m_HintLockedFeedbackRemaining = ADVANCE_FEEDBACK_DURATION;
        }
        m_DragState.reset();
        m_TapeDrag.reset();
    };

    if (clickedOpenCodeDrawerFace) {
        m_CodeDrawerOpen = !m_CodeDrawerOpen;
        m_DragState.reset();
        m_TapeDrag.reset();
    } else if (clickedCodeScrollUp) {
        m_CodeLog.scrollBy(-1, CODE_DRAWER_VISIBLE_LINES);
    } else if (clickedCodeScrollDown) {
        m_CodeLog.scrollBy(1, CODE_DRAWER_VISIBLE_LINES);
    } else if (clickedCodeClear) {
        m_CodeLog.clear();
    } else if (clickedOpenHintDrawerFace) {
        handleHintDrawerFaceClick();
    } else if (clickedHintPrev) {
        m_HintDrawer.previousHint();
    } else if (clickedHintNext) {
        m_HintDrawer.nextHint();
    } else if (blockedByOpenDrawer) {
        m_TapeDrag.reset();
    } else if (clickedClosedCodeDrawerFace && !nodeHasInputPriority) {
        m_CodeDrawerOpen = true;
        m_DragState.reset();
        m_TapeDrag.reset();
    } else if (clickedClosedHintDrawerFace && !nodeHasInputPriority) {
        handleHintDrawerFaceClick();
    } else if (clickedTool && !nodeHasInputPriority) {
        m_HeldTool = m_HeldTool == *clickedTool ? HeldTool::None : *clickedTool;
        m_DragState.reset();
        m_TapeDrag.reset();
    } else if (clickedAdvance && !nodeHasInputPriority) {
        triggerAdvance(*clickedAdvance);
        m_DragState.reset();
        m_TapeDrag.reset();
    } else if (clickedEmptyClampSlot && !nodeHasInputPriority) {
        spawnNodeAtClamp(*clickedEmptyClampSlot);
        m_SelectedNode.reset();
        m_DragState.reset();
    } else if (clickedInit && !nodeHasInputPriority) {
        resetSandbox();
    } else if (clickedMenu && !nodeHasInputPriority) {
        returnToIntro();
        return;
    } else if (
        leftJustPressed &&
        m_HeldTool == HeldTool::Scissors) {
        if (const std::optional<NodeReference> scissorsTarget =
                findScissorsTarget(mouse.x, mouse.y)) {
            const std::string sourceExpr = pointerExpressionForNode(*scissorsTarget, true, true);
            expandDeckContaining(*scissorsTarget);
            scissorsTarget->example->list.setNext(scissorsTarget->id, std::nullopt);
            recordCode(sourceExpr + "->next = nullptr;");
            saveSandbox();
        }
    } else if (m_HeldTool == HeldTool::Tape) {
        if (leftJustPressed) {
            if (const std::optional<NodeReference> source = findTapeOutput(mouse.x, mouse.y)) {
                m_TapeDrag = {
                    .source = *source,
                    .pressX = mouse.x,
                    .pressY = mouse.y,
                };
            } else if (m_TapeDrag) {
                if (const std::optional<NodeReference> target = findTapeTarget(mouse.x, mouse.y)) {
                    const std::string sourceExpr =
                        pointerExpressionForNode(m_TapeDrag->source, true, true);
                    const std::string targetExpr = pointerExpressionForNode(*target, true, true);
                    expandDeckContaining(m_TapeDrag->source);
                    expandDeckContaining(*target);
                    m_TapeDrag->source.example->list.setNext(m_TapeDrag->source.id, target->id);
                    recordCode(sourceExpr + "->next = " + targetExpr + ";");
                    saveSandbox();
                }
                m_TapeDrag.reset();
            } else {
                m_TapeDrag.reset();
            }
        }
        if (m_TapeDrag && Input::isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT)) {
            const float offsetX = mouse.x - m_TapeDrag->pressX;
            const float offsetY = mouse.y - m_TapeDrag->pressY;
            m_TapeDrag->isDragging = m_TapeDrag->isDragging ||
                                     (offsetX * offsetX + offsetY * offsetY >=
                                      TAPE_DRAG_THRESHOLD * TAPE_DRAG_THRESHOLD);
        }
        if (
            m_TapeDrag && m_TapeDrag->isDragging &&
            Input::isMouseButtonJustReleased(GLFW_MOUSE_BUTTON_LEFT)) {
            if (const std::optional<NodeReference> target = findTapeTarget(mouse.x, mouse.y)) {
                const std::string sourceExpr =
                    pointerExpressionForNode(m_TapeDrag->source, true, true);
                const std::string targetExpr = pointerExpressionForNode(*target, true, true);
                expandDeckContaining(m_TapeDrag->source);
                expandDeckContaining(*target);
                m_TapeDrag->source.example->list.setNext(m_TapeDrag->source.id, target->id);
                recordCode(sourceExpr + "->next = " + targetExpr + ";");
                saveSandbox();
            }
            m_TapeDrag.reset();
        }
    } else if (
        leftJustPressed &&
        m_HeldTool == HeldTool::Paperclip) {
        if (const std::optional<NodeReference> lead = findTopmostCard(mouse.x, mouse.y)) {
            toggleDeck(*lead);
        }
    } else if (
        leftJustPressed &&
        m_HeldTool == HeldTool::None) {
        const std::optional<NodeReference> hitNode = findTopmostCard(mouse.x, mouse.y);
        if (hitNode) {
            const bool startedInCurr =
                m_CurrNode && m_CurrNode->example == hitNode->example &&
                m_CurrNode->id == hitNode->id;
            const bool startedInTemp =
                m_TempNode && m_TempNode->example == hitNode->example &&
                m_TempNode->id == hitNode->id;
            bringToFront(*hitNode);
            m_SelectedNode = *hitNode;
            view::NodeViewState& node = findNodeVisual(hitNode->example->nodes, hitNode->id);
            std::vector<DraggedNode> downstreamNodes;
            for (const model::NodeId downstreamId :
                 hitNode->example->list.downstreamNodeIds(hitNode->id)) {
                if (isNodeClamped({.example = hitNode->example, .id = downstreamId})) {
                    break;
                }
                const view::NodeViewState& downstreamNode = findNodeVisual(
                    hitNode->example->nodes,
                    downstreamId);
                downstreamNodes.push_back(
                    {
                        .id = downstreamId,
                        .initialX = downstreamNode.x,
                        .initialY = downstreamNode.y,
                    });
            }
            m_DragState = {
                .node = *hitNode,
                .offsetX = mouse.x - node.x,
                .offsetY = mouse.y - node.y,
                .initialX = node.x,
                .initialY = node.y,
                .startedInCurr = startedInCurr,
                .startedInTemp = startedInTemp,
                .downstreamNodes = std::move(downstreamNodes),
            };
        } else {
            m_SelectedNode.reset();
            m_DragState.reset();
        }
    }

    if (m_DragState && m_HeldTool == HeldTool::None) {
        const bool mouseReleased = Input::isMouseButtonJustReleased(GLFW_MOUSE_BUTTON_LEFT);
        if (Input::isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT) || mouseReleased) {
            view::NodeViewState& node = findNodeVisual(
                m_DragState->node.example->nodes,
                m_DragState->node.id);
            const render::Rectangle clampedCard = render::clampCardToCanvas(
                mouse.x - m_DragState->offsetX,
                mouse.y - m_DragState->offsetY,
                Window::TARGET_WIDTH,
                Window::TARGET_HEIGHT);
            node.x = clampedCard.x;
            node.y = clampedCard.y;
            const float deltaX = node.x - m_DragState->initialX;
            const float deltaY = node.y - m_DragState->initialY;
            for (const DraggedNode& downstreamNode : m_DragState->downstreamNodes) {
                view::NodeViewState& visual = findNodeVisual(
                    m_DragState->node.example->nodes,
                    downstreamNode.id);
                visual.x = downstreamNode.initialX + deltaX;
                visual.y = downstreamNode.initialY + deltaY;
            }
        }
        if (mouseReleased) {
            view::NodeViewState& node = findNodeVisual(
                m_DragState->node.example->nodes,
                m_DragState->node.id);
            const float centerX = node.x + (render::NODE_CARD_WIDTH / 2.0f);
            const float centerY = node.y + (render::NODE_CARD_HEIGHT / 2.0f);
            if (isRubbishBinDropTarget()) {
                const std::string& nodeVal =
                    m_DragState->node.example->list.node(m_DragState->node.id).value;
                if (m_DragState->startedInCurr) {
                    recordCode("delete curr; curr = nullptr; // \"" + nodeVal + "\"");
                } else if (m_DragState->startedInTemp) {
                    recordCode("delete temp; temp = nullptr; // \"" + nodeVal + "\"");
                } else if (m_DragState->node.example->list.head() == m_DragState->node.id) {
                    recordCode("delete head; head = nullptr; // \"" + nodeVal + "\"");
                } else {
                    recordCode(
                        "delete node_" + std::to_string(m_DragState->node.id.value) +
                        "; // \"" + nodeVal + "\"");
                }
                deleteNode(m_DragState->node);
            } else {
                const bool droppedInCurr = isPointInsideRectangle(CURR_CLAMP_SLOT, centerX, centerY);
                const bool droppedInTemp =
                    !droppedInCurr && isPointInsideRectangle(TEMP_CLAMP_SLOT, centerX, centerY);
                const std::string& nodeVal =
                    m_DragState->node.example->list.node(m_DragState->node.id).value;
                if (droppedInCurr) {
                    if (!m_DragState->startedInCurr) {
                        if (m_DragState->startedInTemp) {
                            recordCode("curr = temp; temp = nullptr;");
                        } else {
                            const std::string expr =
                                pointerExpressionForNode(m_DragState->node, false, true);
                            const std::string suffix =
                                expr.rfind("node_", 0) == 0 ? (" // \"" + nodeVal + "\"") : "";
                            recordCode("curr = " + expr + ";" + suffix);
                        }
                    }
                    attachDraggedNodeToClamp(m_CurrNode, CURR_CLAMP_SLOT);
                } else if (droppedInTemp) {
                    if (!m_DragState->startedInTemp) {
                        if (m_DragState->startedInCurr) {
                            recordCode("temp = curr; curr = nullptr;");
                        } else {
                            const std::string expr =
                                pointerExpressionForNode(m_DragState->node, true, false);
                            const std::string suffix =
                                expr.rfind("node_", 0) == 0 ? (" // \"" + nodeVal + "\"") : "";
                            recordCode("temp = " + expr + ";" + suffix);
                        }
                    }
                    attachDraggedNodeToClamp(m_TempNode, TEMP_CLAMP_SLOT);
                } else {
                    if (m_DragState->startedInCurr) {
                        recordCode("curr = nullptr; // unclamped");
                    }
                    if (m_DragState->startedInTemp) {
                        recordCode("temp = nullptr; // unclamped");
                    }
                }
                updateDeckOriginalPositions(*m_DragState);
            }
            m_DragState.reset();
            saveSandbox();
        }
    }

    updateHoveredScissorsTarget();
    updateHoveredTapeSource();
    updateHoveredTapeTarget();
    updateHoveredNode();
}

void Application::updateHoveredNode() {
    if (!Input::isMouseInsideCanvas()) {
        m_HoveredNode.reset();
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    if (isPointBlockedByOpenDrawer(mouse.x, mouse.y)) {
        m_HoveredNode.reset();
        return;
    }
    m_HoveredNode = findTopmostCard(mouse.x, mouse.y);
}

void Application::updateHoveredScissorsTarget() {
    if (m_HeldTool != HeldTool::Scissors || !Input::isMouseInsideCanvas()) {
        m_HoveredScissorsTarget.reset();
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    if (isPointBlockedByOpenDrawer(mouse.x, mouse.y)) {
        m_HoveredScissorsTarget.reset();
        return;
    }
    m_HoveredScissorsTarget = findScissorsTarget(mouse.x, mouse.y);
}

void Application::updateHoveredTapeTarget() {
    if (!m_TapeDrag || m_HeldTool != HeldTool::Tape || !Input::isMouseInsideCanvas()) {
        m_HoveredTapeTarget.reset();
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    if (isPointBlockedByOpenDrawer(mouse.x, mouse.y)) {
        m_HoveredTapeTarget.reset();
        return;
    }
    m_HoveredTapeTarget = findTapeTarget(mouse.x, mouse.y);
}

void Application::updateHoveredTapeSource() {
    if (m_HeldTool != HeldTool::Tape || !Input::isMouseInsideCanvas()) {
        m_HoveredTapeSource.reset();
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    if (isPointBlockedByOpenDrawer(mouse.x, mouse.y)) {
        m_HoveredTapeSource.reset();
        return;
    }
    m_HoveredTapeSource = findTapeOutput(mouse.x, mouse.y);
}

void Application::createRectangleRenderer() {
    glGenVertexArrays(1, &m_RectangleVertexArray);
    glGenBuffers(1, &m_RectangleVertexBuffer);

    glBindVertexArray(m_RectangleVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_RectangleVertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, 12 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glGenVertexArrays(1, &m_NodeCardVertexArray);
    glGenBuffers(1, &m_NodeCardVertexBuffer);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::drawWorkbench() const {
    constexpr float tableBorderWidth = 14.0f;
    const Theme& theme = *m_Theme;

    drawWoodPanel(
        {WORKBENCH_X, WORKBENCH_Y, WORKBENCH_WIDTH, WORKBENCH_HEIGHT},
        theme.workbench.border,
        0.75f,
        1.0f,
        1.3f,
        6.0f,
        5.0f,
        0.0f,
        1.0f);
    drawWoodPanel(
        {
            WORKBENCH_X + tableBorderWidth,
            WORKBENCH_Y + tableBorderWidth,
            WORKBENCH_WIDTH - (2.0f * tableBorderWidth),
            WORKBENCH_HEIGHT - (2.0f * tableBorderWidth),
        },
        theme.workbench.surface,
        1.0f,
        6.0f,
        2.7f,
        2.0f,
        3.0f,
        1.0f,
        0.0f);

    // Subtle brass corner joinery pegs on the outer wooden frame
    const float pegOffset = tableBorderWidth * 0.5f;
    const std::array<glm::vec2, 4> cornerPegs{
        glm::vec2{WORKBENCH_X + pegOffset, WORKBENCH_Y + pegOffset},
        glm::vec2{WORKBENCH_X + WORKBENCH_WIDTH - pegOffset, WORKBENCH_Y + pegOffset},
        glm::vec2{WORKBENCH_X + pegOffset, WORKBENCH_Y + WORKBENCH_HEIGHT - pegOffset},
        glm::vec2{
            WORKBENCH_X + WORKBENCH_WIDTH - pegOffset,
            WORKBENCH_Y + WORKBENCH_HEIGHT - pegOffset},
    };
    for (const glm::vec2& peg : cornerPegs) {
        drawCircle(peg.x, peg.y, 4.2f, theme.workbench.drawers.frame);
        drawCircle(peg.x - 0.5f, peg.y - 0.5f, 3.0f, theme.workbench.drawers.handle);
    }

    // Subtle engraved wood title highlight + dark lettering
    m_RobotoRegularTextRenderer->draw(
        "Pointer Workbench",
        WORKBENCH_X + 33.5f,
        WORKBENCH_Y + 46.5f,
        0.96f,
        0.86f,
        0.70f,
        0.34f);
    m_RobotoRegularTextRenderer->draw(
        "Pointer Workbench",
        WORKBENCH_X + 32.0f,
        WORKBENCH_Y + 45.0f,
        theme.workbench.title.red,
        theme.workbench.title.green,
        theme.workbench.title.blue,
        theme.workbench.title.alpha);
    if (isInitButtonHovered()) {
        drawRectangle(
            {
                INIT_BUTTON.x - 6.0f,
                INIT_BUTTON.y - 6.0f,
                INIT_BUTTON.width + 12.0f,
                INIT_BUTTON.height + 12.0f,
            },
            theme.workbench.toolbox.selected);
    }
    drawRectangle(
        INIT_BUTTON,
        isInitButtonHovered() ? theme.workbench.toolbox.selected : theme.workbench.toolbox.button);
    m_RobotoMonoPointerTextRenderer->draw(
        "INIT",
        INIT_BUTTON.x + 17.0f,
        INIT_BUTTON.y + 25.0f,
        theme.workbench.toolbox.inactiveLabel.red,
        theme.workbench.toolbox.inactiveLabel.green,
        theme.workbench.toolbox.inactiveLabel.blue,
        theme.workbench.toolbox.inactiveLabel.alpha);
    if (isMenuButtonHovered()) {
        drawRectangle(
            {
                MENU_BUTTON.x - 6.0f,
                MENU_BUTTON.y - 6.0f,
                MENU_BUTTON.width + 12.0f,
                MENU_BUTTON.height + 12.0f,
            },
            theme.workbench.toolbox.selected);
    }
    drawRectangle(
        MENU_BUTTON,
        isMenuButtonHovered() ? theme.workbench.toolbox.selected : theme.workbench.toolbox.button);
    m_RobotoMonoPointerTextRenderer->draw(
        "MENU",
        MENU_BUTTON.x + 19.0f,
        MENU_BUTTON.y + 25.0f,
        theme.workbench.toolbox.inactiveLabel.red,
        theme.workbench.toolbox.inactiveLabel.green,
        theme.workbench.toolbox.inactiveLabel.blue,
        theme.workbench.toolbox.inactiveLabel.alpha);
    drawAdvanceTool(CURR_ADVANCE_TOOL_SLOT, "curr", m_CurrAdvanceFeedback);
    drawAdvanceTool(TEMP_ADVANCE_TOOL_SLOT, "temp", m_TempAdvanceFeedback);
    drawClampSlot(CURR_CLAMP_SLOT, m_CurrNode.has_value());
    drawClampSlot(TEMP_CLAMP_SLOT, m_TempNode.has_value());
    drawTemplateScroll();
    drawToolbox();
    drawRubbishBin();
    if (m_HintDrawerOpenAmount <= 0.001f) {
        drawHintDrawer();
    }
    if (m_CodeDrawerOpenAmount <= 0.001f) {
        drawCodeDrawer();
    }
}

void Application::drawToolbox() const {
    const Theme::Workbench::Toolbox& toolbox = m_Theme->workbench.toolbox;

    drawWoodPanel(
        {TOOLBOX_X, TOOLBOX_Y, TOOLBOX_WIDTH, TOOLBOX_HEIGHT},
        toolbox.border,
        0.70f,
        1.0f,
        4.1f,
        5.0f,
        4.0f,
        0.0f,
        0.85f,
        true);
    drawWoodPanel(
        {
            TOOLBOX_X + 10.0f,
            TOOLBOX_Y + 10.0f,
            TOOLBOX_WIDTH - 20.0f,
            TOOLBOX_HEIGHT - 20.0f,
        },
        toolbox.surface,
        0.85f,
        1.0f,
        5.9f,
        2.0f,
        2.5f,
        0.85f,
        0.0f,
        true);
    m_RobotoMonoPointerTextRenderer->draw(
        "TOOLBOX",
        TOOLBOX_X + 36.0f,
        TOOLBOX_Y + 40.0f,
        toolbox.label.red,
        toolbox.label.green,
        toolbox.label.blue,
        toolbox.label.alpha);

    drawRectangle(TAPE_TOOL_SLOT, toolbox.button);
    drawRectangle(SCISSORS_TOOL_SLOT, toolbox.button);
    drawRectangle(KEY_TOOL_SLOT, toolbox.button);
    drawRectangle(PAPERCLIP_TOOL_SLOT, toolbox.button);
    if (m_HeldTool != HeldTool::Tape) {
        m_TapeInactiveTexture->draw(
            TAPE_TOOL_SLOT.x + 6.0f,
            TAPE_TOOL_SLOT.y + 6.0f,
            TOOL_ICON_SIZE,
            TOOL_ICON_SIZE);
        m_RobotoMonoPointerTextRenderer->draw(
            "ASSIGN",
            TAPE_TOOL_SLOT.x + 74.0f,
            TOOL_BUTTON_Y + 44.0f,
            toolbox.inactiveLabel.red,
            toolbox.inactiveLabel.green,
            toolbox.inactiveLabel.blue,
            toolbox.inactiveLabel.alpha);
    }
    if (m_HeldTool != HeldTool::Key) {
        m_KeyInactiveTexture->draw(
            KEY_TOOL_SLOT.x + 6.0f,
            KEY_TOOL_SLOT.y + 6.0f,
            TOOL_ICON_SIZE,
            TOOL_ICON_SIZE);
        m_RobotoMonoPointerTextRenderer->draw(
            "HINT",
            KEY_TOOL_SLOT.x + 74.0f,
            KEY_TOOL_SLOT.y + 44.0f,
            toolbox.inactiveLabel.red,
            toolbox.inactiveLabel.green,
            toolbox.inactiveLabel.blue,
            toolbox.inactiveLabel.alpha);
    }
    if (m_HeldTool != HeldTool::Scissors) {
        m_ScissorsInactiveTexture->draw(
            SCISSORS_TOOL_SLOT.x + 6.0f,
            SCISSORS_TOOL_SLOT.y + 6.0f,
            TOOL_ICON_SIZE,
            TOOL_ICON_SIZE);
        m_RobotoMonoPointerTextRenderer->draw(
            "TO nullptr",
            SCISSORS_TOOL_SLOT.x + 65.0f,
            TOOL_BUTTON_Y + TOOL_BUTTON_HEIGHT + TOOL_BUTTON_GAP + 44.0f,
            toolbox.inactiveLabel.red,
            toolbox.inactiveLabel.green,
            toolbox.inactiveLabel.blue,
            toolbox.inactiveLabel.alpha);
    }
    if (m_HeldTool != HeldTool::Paperclip) {
        m_PaperclipInactiveTexture->draw(
            PAPERCLIP_TOOL_SLOT.x + 6.0f,
            PAPERCLIP_TOOL_SLOT.y + 6.0f,
            TOOL_ICON_SIZE,
            TOOL_ICON_SIZE);
        m_RobotoMonoPointerTextRenderer->draw(
            "CLIP",
            PAPERCLIP_TOOL_SLOT.x + 74.0f,
            PAPERCLIP_TOOL_SLOT.y + 44.0f,
            toolbox.inactiveLabel.red,
            toolbox.inactiveLabel.green,
            toolbox.inactiveLabel.blue,
            toolbox.inactiveLabel.alpha);
    }
}

void Application::drawAdvanceTool(
    const render::Rectangle& slot,
    const char* clampLabel,
    AdvanceFeedback feedback) const {
    const Theme::Workbench::Toolbox& toolbox = m_Theme->workbench.toolbox;
    if (feedback == AdvanceFeedback::Error) {
        drawRectangle(
            {slot.x - 6.0f, slot.y - 6.0f, slot.width + 12.0f, slot.height + 12.0f},
            toolbox.errorGlow);
    }
    drawRectangle(
        slot,
        feedback == AdvanceFeedback::Error
            ? toolbox.error
            : (feedback == AdvanceFeedback::Activated ? toolbox.selected : toolbox.button));
    const std::string label = std::string("ADVANCE ") + clampLabel;
    m_RobotoMonoPointerTextRenderer->draw(
        label,
        slot.x + 6.0f,
        slot.y + 27.0f,
        toolbox.inactiveLabel.red,
        toolbox.inactiveLabel.green,
        toolbox.inactiveLabel.blue,
        toolbox.inactiveLabel.alpha);
}

void Application::drawClampSlot(const render::Rectangle& slot, bool isOccupied) const {
    if (m_DragState && m_HeldTool == HeldTool::None) {
        const view::NodeViewState& draggedNode = findNodeVisual(
            m_DragState->node.example->nodes,
            m_DragState->node.id);
        const float centerX = draggedNode.x + (render::NODE_CARD_WIDTH / 2.0f);
        const float centerY = draggedNode.y + (render::NODE_CARD_HEIGHT / 2.0f);
        if (isPointInsideRectangle(slot, centerX, centerY)) {
            drawDashedNodeSilhouette(
                render::makeNodeLayout(slot.x, slot.y),
                m_Theme->workbench.clamp.dropPreview);
            return;
        }
    }

    bool isSpawnTarget = false;
    if (!isOccupied && !m_DragState && m_HeldTool == HeldTool::None && Input::isMouseInsideCanvas()) {
        const glm::vec2 mouse = Input::getMousePosition();
        isSpawnTarget = isPointInsideRectangle(slot, mouse.x, mouse.y) &&
                        !findTopmostCard(mouse.x, mouse.y).has_value();
    }

    constexpr float dashLength = 18.0f;
    constexpr float dashGap = 12.0f;
    constexpr float dashWidth = 4.0f;
    const float right = slot.x + slot.width;
    const float bottom = slot.y + slot.height;
    const Color& slotColor = isSpawnTarget
                                 ? m_Theme->workbench.clamp.dropPreview
                                 : m_Theme->workbench.clamp.slotOutline;

    for (float x = slot.x; x < right; x += dashLength + dashGap) {
        const float width = std::min(dashLength, right - x);
        drawRectangle({x, slot.y, width, dashWidth}, slotColor);
        drawRectangle(
            {x, bottom - dashWidth, width, dashWidth},
            slotColor);
    }
    for (float y = slot.y; y < bottom; y += dashLength + dashGap) {
        const float height = std::min(dashLength, bottom - y);
        drawRectangle({slot.x, y, dashWidth, height}, slotColor);
        drawRectangle(
            {right - dashWidth, y, dashWidth, height},
            slotColor);
    }
    if (!isOccupied) {
        constexpr float plusLength = 44.0f;
        constexpr float plusWidth = 6.0f;
        const float centerX = slot.x + (slot.width / 2.0f);
        const float centerY = slot.y + (slot.height / 2.0f);
        drawRectangle(
            {
                centerX - (plusLength / 2.0f),
                centerY - (plusWidth / 2.0f),
                plusLength,
                plusWidth,
            },
            slotColor);
        drawRectangle(
            {
                centerX - (plusWidth / 2.0f),
                centerY - (plusLength / 2.0f),
                plusWidth,
                plusLength,
            },
            slotColor);
        if (isSpawnTarget) {
            constexpr std::string_view label = "new";
            m_RobotoMonoPointerTextRenderer->draw(
                label,
                centerX - (m_RobotoMonoPointerTextRenderer->measureWidth(label) / 2.0f),
                centerY + (plusLength / 2.0f) + 32.0f,
                slotColor.red,
                slotColor.green,
                slotColor.blue,
                slotColor.alpha);
        }
    }
}

void Application::drawDashedNodeSilhouette(
    const render::NodeLayout& layout,
    const Color& color) const {
    constexpr float dashLength = 18.0f;
    constexpr float dashGap = 12.0f;
    constexpr float dashWidth = 4.0f;
    constexpr float dashSpacing = dashLength + dashGap;
    constexpr int circleSegments = 24;

    const auto drawHorizontalDashes = [this, &color, dashLength](float left, float right, float y) {
        for (float x = left; x < right; x += dashSpacing) {
            drawRectangle(
                {x, y - (dashWidth / 2.0f), std::min(dashLength, right - x), dashWidth},
                color);
        }
    };
    const auto drawVerticalDashes = [this, &color, dashLength](float x, float top, float bottom) {
        for (float y = top; y < bottom; y += dashSpacing) {
            drawRectangle(
                {x - (dashWidth / 2.0f), y, dashWidth, std::min(dashLength, bottom - y)},
                color);
        }
    };
    const auto drawDashedCircle = [this, &color](const render::Circle& circle) {
        constexpr int dashCount = 9;
        for (int dash = 0; dash < dashCount; ++dash) {
            const float angle = (2.0f * PI * dash) / dashCount;
            drawCircle(
                circle.centerX + (circle.radius * std::cos(angle)),
                circle.centerY + (circle.radius * std::sin(angle)),
                dashWidth / 2.0f,
                color);
        }
    };

    const float cardLeft = layout.card.x;
    const float cardRight = layout.card.x + layout.card.width;
    const float cardTop = layout.card.y;
    const float cardBottom = layout.card.y + layout.card.height;
    const float dockTopOffset = cardTop - layout.referenceDock.centerY;
    const float dockIntersectionOffset = std::sqrt(
        (layout.referenceDock.radius * layout.referenceDock.radius) -
        (dockTopOffset * dockTopOffset));
    const float dockLeft = layout.referenceDock.centerX - dockIntersectionOffset;
    const float dockRight = layout.referenceDock.centerX + dockIntersectionOffset;

    drawHorizontalDashes(cardLeft, dockLeft, cardTop);
    drawHorizontalDashes(dockRight, cardRight, cardTop);
    drawHorizontalDashes(cardLeft, cardRight, cardBottom);
    drawVerticalDashes(cardLeft, cardTop, cardBottom);
    drawVerticalDashes(cardRight, cardTop, cardBottom);

    const float dockStartAngle = std::atan2(
        cardTop - layout.referenceDock.centerY,
        dockLeft - layout.referenceDock.centerX);
    const float dockEndAngle = std::atan2(
        cardTop - layout.referenceDock.centerY,
        dockRight - layout.referenceDock.centerX) -
                               (2.0f * PI);
    for (int segment = 0; segment <= circleSegments; ++segment) {
        if (segment % 2 != 0) {
            continue;
        }
        const float progress = static_cast<float>(segment) / circleSegments;
        const float angle = dockStartAngle + ((dockEndAngle - dockStartAngle) * progress);
        drawCircle(
            layout.referenceDock.centerX + (layout.referenceDock.radius * std::cos(angle)),
            layout.referenceDock.centerY + (layout.referenceDock.radius * std::sin(angle)),
            dashWidth / 2.0f,
            color);
    }
    drawDashedCircle(layout.outputSocket);
}

void Application::drawTemplateScroll() const {
    constexpr render::Rectangle scroll{
        WORKBENCH_X + 42.0f,
        WORKBENCH_Y + 105.0f,
        350.0f,
        390.0f,
    };
    const Theme::Workbench::TemplateScroll& scrollTheme = m_Theme->workbench.templateScroll;
    const Color& sealColor = m_Theme->workbench.toolbox.error;

    const float left = scroll.x - 32.0f;
    const float top = scroll.y - 24.0f;
    const float right = scroll.x + scroll.width + 46.0f;
    const float bottom = scroll.y + scroll.height + 38.0f;

    const float vertices[] = {
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(top), right, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(bottom), left, bottom,
    };

    m_ScrollShader->use();
    m_ScrollShader->setVec4("u_ScrollRect", scroll.x, scroll.y, scroll.width, scroll.height);
    m_ScrollShader->setVec4(
        "u_PaperColor",
        scrollTheme.paper.red,
        scrollTheme.paper.green,
        scrollTheme.paper.blue,
        scrollTheme.paper.alpha);
    m_ScrollShader->setVec4(
        "u_RollColor",
        scrollTheme.roll.red,
        scrollTheme.roll.green,
        scrollTheme.roll.blue,
        scrollTheme.roll.alpha);
    m_ScrollShader->setVec4(
        "u_ShadowColor",
        scrollTheme.shadow.red,
        scrollTheme.shadow.green,
        scrollTheme.shadow.blue,
        scrollTheme.shadow.alpha);
    m_ScrollShader->setVec4(
        "u_InkColor",
        scrollTheme.text.red,
        scrollTheme.text.green,
        scrollTheme.text.blue,
        scrollTheme.text.alpha);
    m_ScrollShader->setVec4(
        "u_SealColor",
        sealColor.red,
        sealColor.green,
        sealColor.blue,
        sealColor.alpha);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    constexpr std::array<std::string_view, 5> placeholderLines{
        "// placeholder",
        "struct Node_T {",
        "    int val;",
        "    Node_T* next;",
        "};",
    };
    constexpr float textX = scroll.x + 28.0f;
    constexpr float textY = scroll.y + 70.0f;
    constexpr float lineHeight = 42.0f;
    const Color& textColor = scrollTheme.text;
    const Color mutedInk{
        .red = textColor.red + (scrollTheme.roll.red - textColor.red) * 0.42f,
        .green = textColor.green + (scrollTheme.roll.green - textColor.green) * 0.42f,
        .blue = textColor.blue + (scrollTheme.roll.blue - textColor.blue) * 0.42f,
        .alpha = textColor.alpha,
    };
    for (std::size_t line = 0; line < placeholderLines.size(); ++line) {
        const float y = textY + static_cast<float>(line) * lineHeight;
        const Color& ink = line == 0 ? mutedInk : textColor;
        m_RobotoMonoPointerTextRenderer->draw(
            placeholderLines[line],
            textX + 0.8f,
            y + 1.0f,
            1.0f,
            0.98f,
            0.92f,
            0.38f);
        m_RobotoMonoPointerTextRenderer->draw(
            placeholderLines[line],
            textX,
            y,
            ink.red,
            ink.green,
            ink.blue,
            ink.alpha);
    }
}

void Application::drawRubbishBin() const {
    const Theme::Workbench::RubbishBin& bin = m_Theme->workbench.rubbishBin;
    const Theme::Workbench::Toolbox& toolbox = m_Theme->workbench.toolbox;

    const float t = std::clamp(m_RubbishBinOpenAmount, 0.0f, 1.0f);
    const float easedOpen = t * t * (3.0f - 2.0f * t);

    const float left = RUBBISH_BIN_X - 52.0f;
    const float top = RUBBISH_BIN_Y - 62.0f;
    const float right = RUBBISH_BIN_X + RUBBISH_BIN_WIDTH + 56.0f;
    const float bottom = RUBBISH_BIN_Y + RUBBISH_BIN_HEIGHT + 58.0f;

    const float vertices[] = {
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(top), right, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(bottom), left, bottom,
    };

    m_RubbishBinShader->use();
    m_RubbishBinShader->setVec4(
        "u_BinRect",
        RUBBISH_BIN_X,
        RUBBISH_BIN_Y + 18.0f,
        RUBBISH_BIN_WIDTH,
        RUBBISH_BIN_HEIGHT);
    m_RubbishBinShader->setVec4(
        "u_BodyColor",
        bin.body.red,
        bin.body.green,
        bin.body.blue,
        bin.body.alpha);
    m_RubbishBinShader->setVec4(
        "u_LidColor",
        bin.lid.red,
        bin.lid.green,
        bin.lid.blue,
        bin.lid.alpha);
    m_RubbishBinShader->setVec4(
        "u_DetailColor",
        bin.detail.red,
        bin.detail.green,
        bin.detail.blue,
        bin.detail.alpha);
    m_RubbishBinShader->setVec4(
        "u_GlowColor",
        toolbox.errorGlow.red,
        toolbox.errorGlow.green,
        toolbox.errorGlow.blue,
        easedOpen * 0.92f);
    m_RubbishBinShader->setFloat("u_OpenAmount", easedOpen);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    constexpr std::string_view label = "DELETE";
    const float labelX =
        RUBBISH_BIN_X +
        (RUBBISH_BIN_WIDTH - m_RobotoMonoPointerTextRenderer->measureWidth(label)) / 2.0f;
    const float labelY = RUBBISH_BIN_Y + RUBBISH_BIN_HEIGHT + 48.0f;
    const float labelR = bin.label.red + (toolbox.error.red - bin.label.red) * easedOpen;
    const float labelG = bin.label.green + (toolbox.error.green - bin.label.green) * easedOpen;
    const float labelB = bin.label.blue + (toolbox.error.blue - bin.label.blue) * easedOpen;

    m_RobotoMonoPointerTextRenderer->draw(
        label,
        labelX + 1.0f,
        labelY + 1.5f,
        1.0f,
        1.0f,
        1.0f,
        0.38f);
    m_RobotoMonoPointerTextRenderer->draw(
        label,
        labelX,
        labelY,
        labelR,
        labelG,
        labelB,
        bin.label.alpha);
}

void Application::drawHintDrawer() const {
    const Theme::Workbench::Drawers& drawers = m_Theme->workbench.drawers;
    const Theme::Workbench::Toolbox& toolbox = m_Theme->workbench.toolbox;
    const render::Rectangle face = hintDrawerFaceRect();
    const float trayHeight = face.y - DRAWER_Y;

    // Outer wooden drawer frame covering both the pulled-out tray and front face
    drawWoodPanel(
        {
            HINT_DRAWER_X - 6.0f,
            DRAWER_Y - 6.0f,
            HINT_DRAWER_WIDTH + 12.0f,
            trayHeight + DRAWER_HEIGHT + 12.0f,
        },
        drawers.frame,
        0.65f,
        1.0f,
        7.4f,
        4.0f,
        3.0f,
        0.0f,
        0.75f);

    if (trayHeight > 2.0f) {
        // Wooden tray interior behind the hint panel (matching the Code Drawer interior)
        drawWoodPanel(
            {HINT_DRAWER_X, DRAWER_Y, HINT_DRAWER_WIDTH, trayHeight},
            drawers.face,
            0.85f,
            1.0f,
            8.2f,
            0.0f,
            2.0f,
            0.55f,
            0.0f);

        const render::Rectangle panelRect{
            HINT_DRAWER_X + 12.0f,
            DRAWER_Y + 6.0f,
            HINT_DRAWER_WIDTH - 24.0f,
            std::max(0.0f, trayHeight - 12.0f),
        };
        if (panelRect.height > 4.0f) {
            drawRectangle(
                {
                    panelRect.x - 2.0f,
                    panelRect.y - 2.0f,
                    panelRect.width + 4.0f,
                    panelRect.height + 4.0f,
                },
                drawers.codeBorder);
            drawRectangle(panelRect, drawers.codeBackground);

            enableCanvasScissor(panelRect);

            // Header strip with hint page indicator and < / > navigation buttons
            const render::Rectangle headerRect{
                panelRect.x,
                panelRect.y,
                panelRect.width,
                HINT_DRAWER_HEADER_HEIGHT,
            };
            drawRectangle(headerRect, drawers.codeHeader);
            drawRectangle(
                {
                    panelRect.x,
                    panelRect.y + HINT_DRAWER_HEADER_HEIGHT - 2.0f,
                    panelRect.width,
                    2.0f,
                },
                drawers.codeBorder);

            const std::string headerLabel =
                "HINT " + std::to_string(m_HintDrawer.currentIndex() + 1) + " / " +
                std::to_string(m_HintDrawer.hintCount());
            m_RobotoMonoPointerTextRenderer->draw(
                headerLabel,
                panelRect.x + 14.0f,
                panelRect.y + 26.0f,
                drawers.codeText.red,
                drawers.codeText.green,
                drawers.codeText.blue,
                drawers.codeText.alpha);

            const glm::vec2 mouse = Input::getMousePosition();
            const bool canHoverControls =
                m_HintDrawer.open() && m_HintDrawerOpenAmount > 0.85f &&
                Input::isMouseInsideCanvas();
            const auto drawHeaderButton = [this, &drawers, &toolbox, &mouse, canHoverControls](
                                              const render::Rectangle& rect,
                                              std::string_view label,
                                              bool enabled) {
                const bool hovered =
                    enabled && canHoverControls && isPointInsideRectangle(rect, mouse.x, mouse.y);
                drawRectangle(rect, hovered ? toolbox.selected : drawers.codeBorder);
                const Color& labelColor =
                    hovered ? drawers.codeBackground
                            : (enabled ? drawers.codeText : drawers.codeMuted);
                const float textWidth = m_RobotoMonoPointerTextRenderer->measureWidth(label);
                m_RobotoMonoPointerTextRenderer->draw(
                    label,
                    rect.x + (rect.width - textWidth) / 2.0f,
                    rect.y + 20.0f,
                    labelColor.red,
                    labelColor.green,
                    labelColor.blue,
                    labelColor.alpha);
            };
            drawHeaderButton(HINT_DRAWER_PREV_BUTTON, "<", m_HintDrawer.hasPrevious());
            drawHeaderButton(HINT_DRAWER_NEXT_BUTTON, ">", m_HintDrawer.hasNext());

            // Highlighted hint title banner and placeholder hint body lines
            const HintEntry& hint = m_HintDrawer.currentHint();
            const float contentTopY = panelRect.y + HINT_DRAWER_HEADER_HEIGHT + 8.0f;
            drawRectangle(
                {
                    panelRect.x + 6.0f,
                    contentTopY,
                    panelRect.width - 12.0f,
                    HINT_DRAWER_LINE_HEIGHT - 2.0f,
                },
                drawers.codeActiveLine);
            m_RobotoMonoPointerTextRenderer->draw(
                hint.title,
                panelRect.x + 16.0f,
                contentTopY + 21.0f,
                drawers.codeText.red,
                drawers.codeText.green,
                drawers.codeText.blue,
                drawers.codeText.alpha);

            const float bodyTopY = contentTopY + HINT_DRAWER_LINE_HEIGHT + 6.0f;
            for (std::size_t lineIndex = 0; lineIndex < hint.lines.size(); ++lineIndex) {
                const float baselineY =
                    bodyTopY + static_cast<float>(lineIndex) * HINT_DRAWER_LINE_HEIGHT + 21.0f;
                const Color& lineColor = lineIndex == 0 ? drawers.codeMuted : drawers.codeText;
                m_RobotoMonoPointerTextRenderer->draw(
                    hint.lines.at(lineIndex),
                    panelRect.x + 16.0f,
                    baselineY,
                    lineColor.red,
                    lineColor.green,
                    lineColor.blue,
                    lineColor.alpha);
            }

            drawRectangle(
                {
                    panelRect.x + 14.0f,
                    panelRect.y + panelRect.height - 34.0f,
                    panelRect.width - 28.0f,
                    1.0f,
                },
                drawers.codeBorder);
            m_RobotoMonoPointerTextRenderer->draw(
                "// placeholder hint",
                panelRect.x + 16.0f,
                panelRect.y + panelRect.height - 11.0f,
                drawers.codeMuted.red,
                drawers.codeMuted.green,
                drawers.codeMuted.blue,
                drawers.codeMuted.alpha);

            glDisable(GL_SCISSOR_TEST);
        }
    }

    // Drawer front face, handle & permanent keyhole (slides downward as the drawer opens)
    const bool keyHovered = isKeyTargetHovered();
    const bool faceHovered = isHintDrawerFaceHovered();
    const bool lockedFeedbackActive = m_HintLockedFeedbackRemaining > 0.0f;
    const bool highlightHandle = keyHovered || (m_HintDrawer.open() && faceHovered);

    drawWoodPanel(face, drawers.face, 0.90f, 1.0f, 9.1f, 2.0f, 4.0f, 0.0f, 0.0f);
    const float centerX = face.x + (face.width / 2.0f);
    const render::Rectangle handle{
        centerX - 45.0f,
        face.y + 20.0f,
        90.0f,
        10.0f,
    };
    const render::Rectangle lockPlate{
        centerX - 13.0f,
        face.y + 10.0f,
        26.0f,
        30.0f,
    };
    if (lockedFeedbackActive) {
        drawRectangle(
            {handle.x - 6.0f, handle.y - 6.0f, handle.width + 12.0f, handle.height + 12.0f},
            toolbox.errorGlow);
        drawRectangle(
            {lockPlate.x - 5.0f, lockPlate.y - 5.0f, lockPlate.width + 10.0f, lockPlate.height + 10.0f},
            toolbox.errorGlow);
    } else if (highlightHandle) {
        drawRectangle(
            {handle.x - 6.0f, handle.y - 6.0f, handle.width + 12.0f, handle.height + 12.0f},
            toolbox.selected);
        drawRectangle(
            {lockPlate.x - 5.0f, lockPlate.y - 5.0f, lockPlate.width + 10.0f, lockPlate.height + 10.0f},
            toolbox.selected);
    }
    const Color& hardwareColor =
        lockedFeedbackActive
            ? toolbox.error
            : (highlightHandle ? toolbox.selected : drawers.handle);
    drawRectangle(handle, hardwareColor);
    drawRectangle(
        {lockPlate.x - 2.0f, lockPlate.y - 2.0f, lockPlate.width + 4.0f, lockPlate.height + 4.0f},
        drawers.frame);
    drawRectangle(lockPlate, hardwareColor);
    drawCircle(centerX, face.y + 20.5f, 5.0f, drawers.frame);
    drawRectangle(
        {centerX - 2.5f, face.y + 22.0f, 5.0f, 11.5f},
        drawers.frame);

    m_RobotoMonoPointerTextRenderer->draw(
        "HINTS",
        face.x + 22.0f,
        face.y + 34.0f,
        drawers.label.red,
        drawers.label.green,
        drawers.label.blue,
        drawers.label.alpha);

    const std::string_view statusLabel =
        m_HintDrawer.open()
            ? "[CLOSE]"
            : (keyHovered ? "[UNLOCK]" : "[LOCKED]");
    const Color& statusColor = lockedFeedbackActive ? toolbox.error : drawers.label;
    const float statusWidth = m_RobotoMonoPointerTextRenderer->measureWidth(statusLabel);
    m_RobotoMonoPointerTextRenderer->draw(
        statusLabel,
        face.x + face.width - statusWidth - 20.0f,
        face.y + 34.0f,
        statusColor.red,
        statusColor.green,
        statusColor.blue,
        statusColor.alpha);
}

void Application::drawCodeDrawer() const {
    const Theme::Workbench::Drawers& drawers = m_Theme->workbench.drawers;
    const render::Rectangle face = codeDrawerFaceRect();
    const float trayHeight = face.y - DRAWER_Y;

    // Outer wooden drawer frame covering both the pulled-out tray and front face
    drawWoodPanel(
        {
            CODE_DRAWER_X - 6.0f,
            DRAWER_Y - 6.0f,
            CODE_DRAWER_WIDTH + 12.0f,
            trayHeight + DRAWER_HEIGHT + 12.0f,
        },
        drawers.frame,
        0.65f,
        1.0f,
        11.2f,
        4.0f,
        3.0f,
        0.0f,
        0.75f);

    if (trayHeight > 2.0f) {
        // Wooden tray interior behind the code panel
        drawWoodPanel(
            {CODE_DRAWER_X, DRAWER_Y, CODE_DRAWER_WIDTH, trayHeight},
            drawers.face,
            0.85f,
            1.0f,
            12.5f,
            0.0f,
            2.0f,
            0.55f,
            0.0f);

        const render::Rectangle panelRect{
            CODE_DRAWER_X + 12.0f,
            DRAWER_Y + 6.0f,
            CODE_DRAWER_WIDTH - 24.0f,
            std::max(0.0f, trayHeight - 12.0f),
        };
        if (panelRect.height > 4.0f) {
            drawRectangle(
                {
                    panelRect.x - 2.0f,
                    panelRect.y - 2.0f,
                    panelRect.width + 4.0f,
                    panelRect.height + 4.0f,
                },
                drawers.codeBorder);
            drawRectangle(panelRect, drawers.codeBackground);

            enableCanvasScissor(panelRect);

            // Header strip with live pointer watch and UP / DN / CLEAR controls
            const render::Rectangle headerRect{
                panelRect.x,
                panelRect.y,
                panelRect.width,
                CODE_DRAWER_HEADER_HEIGHT,
            };
            drawRectangle(headerRect, drawers.codeHeader);
            drawRectangle(
                {panelRect.x, panelRect.y + CODE_DRAWER_HEADER_HEIGHT - 2.0f, panelRect.width, 2.0f},
                drawers.codeBorder);

            const std::string watch = formatPointerWatch();
            m_RobotoMonoPointerTextRenderer->draw(
                watch,
                panelRect.x + 18.0f,
                panelRect.y + 26.0f,
                drawers.codeText.red,
                drawers.codeText.green,
                drawers.codeText.blue,
                drawers.codeText.alpha);

            const glm::vec2 mouse = Input::getMousePosition();
            const bool canHoverControls =
                m_CodeDrawerOpen && m_CodeDrawerOpenAmount > 0.85f && Input::isMouseInsideCanvas();
            const auto drawHeaderButton = [this, &drawers, &mouse, canHoverControls](
                                              const render::Rectangle& rect,
                                              std::string_view label,
                                              bool enabled) {
                const bool hovered =
                    enabled && canHoverControls && isPointInsideRectangle(rect, mouse.x, mouse.y);
                drawRectangle(
                    rect,
                    hovered ? m_Theme->workbench.toolbox.selected : drawers.codeBorder);
                const Color& labelColor =
                    hovered ? drawers.codeBackground
                            : (enabled ? drawers.codeText : drawers.codeMuted);
                const float textWidth = m_RobotoMonoPointerTextRenderer->measureWidth(label);
                m_RobotoMonoPointerTextRenderer->draw(
                    label,
                    rect.x + (rect.width - textWidth) / 2.0f,
                    rect.y + 20.0f,
                    labelColor.red,
                    labelColor.green,
                    labelColor.blue,
                    labelColor.alpha);
            };
            const std::size_t maxScroll = m_CodeLog.maxScrollOffset(CODE_DRAWER_VISIBLE_LINES);
            drawHeaderButton(CODE_DRAWER_SCROLL_UP_BUTTON, "UP", m_CodeLog.scrollOffset() > 0);
            drawHeaderButton(
                CODE_DRAWER_SCROLL_DOWN_BUTTON,
                "DN",
                m_CodeLog.scrollOffset() < maxScroll);
            drawHeaderButton(CODE_DRAWER_CLEAR_BUTTON, "CLEAR", !m_CodeLog.empty());

            // Code lines viewport
            const float codeTopY = panelRect.y + CODE_DRAWER_HEADER_HEIGHT + 8.0f;
            if (m_CodeLog.empty()) {
                m_RobotoMonoPointerTextRenderer->draw(
                    "// Perform workbench actions (clamp, ADVANCE, Tape, Scissors, Delete) to record live C++",
                    panelRect.x + 20.0f,
                    codeTopY + 22.0f,
                    drawers.codeMuted.red,
                    drawers.codeMuted.green,
                    drawers.codeMuted.blue,
                    drawers.codeMuted.alpha);
            } else {
                const auto& entries = m_CodeLog.entries();
                const std::size_t startIndex = m_CodeLog.scrollOffset();
                const std::size_t endIndex =
                    std::min(entries.size(), startIndex + CODE_DRAWER_VISIBLE_LINES);

                for (std::size_t index = startIndex; index < endIndex; ++index) {
                    const std::size_t row = index - startIndex;
                    const float rowTop = codeTopY + static_cast<float>(row) * CODE_DRAWER_LINE_HEIGHT;
                    const CodeEntry& entry = entries.at(index);
                    const bool isLatest = (index + 1 == entries.size());

                    if (isLatest) {
                        const Color& highlightColor =
                            entry.kind == CodeEntryKind::Error
                                ? drawers.codeErrorLine
                                : drawers.codeActiveLine;
                        drawRectangle(
                            {panelRect.x + 6.0f, rowTop, panelRect.width - 12.0f, CODE_DRAWER_LINE_HEIGHT - 2.0f},
                            highlightColor);
                    }

                    std::ostringstream lineNumberStream;
                    if (index + 1 < 10) {
                        lineNumberStream << '0';
                    }
                    lineNumberStream << (index + 1);
                    const std::string lineNumber = lineNumberStream.str();
                    const float baselineY = rowTop + 21.0f;

                    m_RobotoMonoPointerTextRenderer->draw(
                        lineNumber,
                        panelRect.x + 18.0f,
                        baselineY,
                        drawers.codeMuted.red,
                        drawers.codeMuted.green,
                        drawers.codeMuted.blue,
                        drawers.codeMuted.alpha);

                    const Color& lineColor =
                        entry.kind == CodeEntryKind::Error
                            ? drawers.codeErrorText
                            : (entry.kind == CodeEntryKind::Comment ? drawers.codeMuted
                                                                    : drawers.codeText);
                    m_RobotoMonoPointerTextRenderer->draw(
                        entry.text,
                        panelRect.x + 66.0f,
                        baselineY,
                        lineColor.red,
                        lineColor.green,
                        lineColor.blue,
                        lineColor.alpha);
                }
            }

            glDisable(GL_SCISSOR_TEST);
        }
    }

    // Drawer front face & handle (slides downward as the drawer opens)
    const bool faceHovered = isCodeDrawerFaceHovered();
    drawWoodPanel(face, drawers.face, 0.90f, 1.0f, 13.8f, 2.0f, 4.0f, 0.0f, 0.0f);
    const render::Rectangle handle{
        face.x + (face.width / 2.0f) - 70.0f,
        face.y + 20.0f,
        140.0f,
        10.0f,
    };
    if (faceHovered) {
        drawRectangle(
            {handle.x - 5.0f, handle.y - 5.0f, handle.width + 10.0f, handle.height + 10.0f},
            m_Theme->workbench.toolbox.selected);
    }
    drawRectangle(
        handle,
        faceHovered ? m_Theme->workbench.toolbox.selected : drawers.handle);

    const std::string drawerLabel =
        m_CodeDrawerOpen ? "CODE DRAWER  [CLICK TO CLOSE]" : "CODE DRAWER  [CLICK TO OPEN]";
    m_RobotoMonoPointerTextRenderer->draw(
        drawerLabel,
        face.x + 36.0f,
        face.y + 34.0f,
        drawers.label.red,
        drawers.label.green,
        drawers.label.blue,
        drawers.label.alpha);

    if (!m_CodeLog.empty()) {
        const std::string countLabel =
            std::to_string(m_CodeLog.size()) + (m_CodeLog.size() == 1 ? " line" : " lines");
        const float countWidth = m_RobotoMonoPointerTextRenderer->measureWidth(countLabel);
        m_RobotoMonoPointerTextRenderer->draw(
            countLabel,
            face.x + face.width - countWidth - 36.0f,
            face.y + 34.0f,
            drawers.label.red,
            drawers.label.green,
            drawers.label.blue,
            drawers.label.alpha);
    }
}

void Application::drawHeldTool() const {
    if (m_HeldTool == HeldTool::None || !Input::isMouseInsideCanvas()) {
        return;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    const TextureRenderer& activeTexture =
        m_HeldTool == HeldTool::Tape
            ? *m_TapeActiveTexture
            : (m_HeldTool == HeldTool::Scissors
                   ? *m_ScissorsActiveTexture
                   : (m_HeldTool == HeldTool::Key ? *m_KeyActiveTexture
                                                  : *m_PaperclipActiveTexture));
    activeTexture.draw(
        mouse.x - (HELD_TOOL_ICON_SIZE / 2.0f),
        mouse.y - (HELD_TOOL_ICON_SIZE / 2.0f),
        HELD_TOOL_ICON_SIZE,
        HELD_TOOL_ICON_SIZE);
}

void Application::drawTapePreview() const {
    if (!m_TapeDrag || !Input::isMouseInsideCanvas()) {
        return;
    }

    const view::NodeViewState& source = findNodeVisual(
        m_TapeDrag->source.example->nodes,
        m_TapeDrag->source.id);
    const render::NodeLayout layout = layoutFor(source);
    const glm::vec2 mouse = Input::getMousePosition();
    Color previewGlow = m_Theme->workbench.toolbox.selected;
    previewGlow.alpha = 0.55f;
    drawDirectionalPointer(
        layout.outputSocket.centerX,
        layout.outputSocket.centerY,
        mouse.x,
        mouse.y,
        m_Theme->workbench.toolbox.selected,
        previewGlow,
        false);
}

void Application::triggerAdvance(ClampTarget target) {
    finishNodeAnimations();

    const char* clampName = target == ClampTarget::Curr ? "curr" : "temp";
    const render::Rectangle& slot =
        target == ClampTarget::Curr ? CURR_CLAMP_SLOT : TEMP_CLAMP_SLOT;
    std::optional<NodeReference>& attachedNode =
        target == ClampTarget::Curr ? m_CurrNode : m_TempNode;
    const std::optional<NodeReference>& otherAttachedNode =
        target == ClampTarget::Curr ? m_TempNode : m_CurrNode;
    AdvanceFeedback& feedback =
        target == ClampTarget::Curr ? m_CurrAdvanceFeedback : m_TempAdvanceFeedback;
    float& feedbackRemaining = target == ClampTarget::Curr ? m_CurrAdvanceFeedbackRemaining
                                                           : m_TempAdvanceFeedbackRemaining;

    feedback = AdvanceFeedback::Error;
    feedbackRemaining = ADVANCE_FEEDBACK_DURATION;

    if (!attachedNode) {
        recordCode(
            std::string("// [ERROR] ") + clampName + " is nullptr; cannot read " + clampName +
                "->next",
            CodeEntryKind::Error);
        return;
    }

    const NodeReference previousNode = *attachedNode;
    const std::optional<model::NodeId> nextNodeId =
        previousNode.example->list.node(previousNode.id).next;
    if (!nextNodeId) {
        recordCode(
            std::string("// [STOP] ") + clampName + "->next is nullptr",
            CodeEntryKind::Error);
        return;
    }

    const NodeReference nextNode{.example = previousNode.example, .id = *nextNodeId};
    const std::string& nextValue = nextNode.example->list.node(nextNode.id).value;

    // Self-loop: keep the node clamped in place without folding or moving it.
    if (nextNode.id == previousNode.id) {
        feedback = AdvanceFeedback::Activated;
        recordCode(
            std::string(clampName) + " = " + clampName + "->next; // -> \"" + nextValue +
            "\" (self)");
        saveSandbox();
        return;
    }

    // Ensure neither the outgoing nor incoming node is currently folded inside a deck.
    expandDeckContaining(nextNode);
    expandDeckContaining(previousNode);

    const view::NodeViewState& prevVisualBefore =
        findNodeVisual(previousNode.example->nodes, previousNode.id);
    const view::NodeViewState& nextVisualBefore =
        findNodeVisual(nextNode.example->nodes, nextNode.id);
    const float prevStartX = prevVisualBefore.x;
    const float prevStartY = prevVisualBefore.y;
    const float nextStartX = nextVisualBefore.x;
    const float nextStartY = nextVisualBefore.y;

    const bool prevHeldByOtherClamp =
        otherAttachedNode && otherAttachedNode->example == previousNode.example &&
        otherAttachedNode->id == previousNode.id;
    const bool nextHeldByOtherClamp =
        otherAttachedNode && otherAttachedNode->example == nextNode.example &&
        otherAttachedNode->id == nextNode.id;

    if (!nextHeldByOtherClamp) {
        m_PreClampPositions[nextNode.id] = {nextStartX, nextStartY};
    }

    attachedNode = nextNode;

    if (!prevHeldByOtherClamp) {
        pushNodeUpstreamFromClamp(previousNode, nextNode, target);
    }

    if (!nextHeldByOtherClamp) {
        view::NodeViewState& nextVisual = findNodeVisual(nextNode.example->nodes, nextNode.id);
        nextVisual.x = slot.x;
        nextVisual.y = slot.y;
        raiseInDrawOrder(nextNode);
    }

    view::NodeViewState& prevVisual = findNodeVisual(previousNode.example->nodes, previousNode.id);
    view::NodeViewState& nextVisual = findNodeVisual(nextNode.example->nodes, nextNode.id);
    const float prevTargetX = prevVisual.x;
    const float prevTargetY = prevVisual.y;
    const float nextTargetX = nextVisual.x;
    const float nextTargetY = nextVisual.y;

    feedback = AdvanceFeedback::Activated;
    recordCode(
        std::string(clampName) + " = " + clampName + "->next; // -> \"" + nextValue + "\"");
    saveSandbox();

    enqueueNodeAnimation(previousNode, prevStartX, prevStartY, prevTargetX, prevTargetY);
    enqueueNodeAnimation(nextNode, nextStartX, nextStartY, nextTargetX, nextTargetY);
}

void Application::pushNodeUpstreamFromClamp(
    const NodeReference& previousNode,
    const NodeReference& nextNode,
    ClampTarget target) {
    view::NodeViewState& prevVisual = findNodeVisual(previousNode.example->nodes, previousNode.id);

    if (const std::optional<NodeReference> upstream =
            findUpstreamPredecessor(previousNode, nextNode.id)) {
        std::size_t targetDeckIndex = 0;
        if (const std::optional<std::size_t> existingDeck = deckIndexContaining(*upstream)) {
            targetDeckIndex = *existingDeck;
        } else {
            m_Decks.push_back(DeckState{.lead = *upstream});
            targetDeckIndex = m_Decks.size() - 1;
        }

        DeckState& deck = m_Decks.at(targetDeckIndex);
        const view::NodeViewState& leadVisual =
            findNodeVisual(deck.lead.example->nodes, deck.lead.id);

        glm::vec2 unfoldPosition{};
        if (const auto stored = m_PreClampPositions.find(previousNode.id);
            stored != m_PreClampPositions.end()) {
            unfoldPosition = stored->second;
        } else {
            const float memberOffset = static_cast<float>(deck.members.size() + 1) * 260.0f;
            const render::Rectangle fallback = render::clampCardToCanvas(
                leadVisual.x + memberOffset,
                DRAWER_Y + DRAWER_HEIGHT + 40.0f,
                Window::TARGET_WIDTH,
                Window::TARGET_HEIGHT);
            unfoldPosition = {fallback.x, fallback.y};
        }

        deck.members.push_back(
            {
                .id = previousNode.id,
                .originalX = unfoldPosition.x,
                .originalY = unfoldPosition.y,
            });
        applyDeckLayout(deck);
        return;
    }

    // No un-clamped upstream card yet: push out to the left staging position so subsequent
    // advances can tuck under this card as an upstream deck.
    prevVisual.x =
        target == ClampTarget::Curr ? CURR_ADVANCE_STAGING_X : TEMP_ADVANCE_STAGING_X;
    prevVisual.y =
        target == ClampTarget::Curr ? CURR_ADVANCE_STAGING_Y : TEMP_ADVANCE_STAGING_Y;
}

std::optional<Application::NodeReference> Application::findUpstreamPredecessor(
    const NodeReference& node,
    model::NodeId excludedId) const {
    std::optional<NodeReference> fallback;
    for (auto iterator = m_DrawOrder.rbegin(); iterator != m_DrawOrder.rend(); ++iterator) {
        if (iterator->example != node.example || iterator->id == node.id ||
            iterator->id == excludedId) {
            continue;
        }
        if (isNodeClamped(*iterator)) {
            continue;
        }
        if (iterator->example->list.node(iterator->id).next != node.id) {
            continue;
        }
        // Prefer an upstream node that is already part of a deck so we keep extending it.
        if (deckIndexContaining(*iterator).has_value()) {
            return *iterator;
        }
        if (!fallback) {
            fallback = *iterator;
        }
    }
    return fallback;
}

void Application::finishNodeAnimations() {
    for (const NodeMoveAnimation& animation : m_NodeAnimations) {
        if (!animation.node.example->list.contains(animation.node.id)) {
            continue;
        }
        view::NodeViewState& visual =
            findNodeVisual(animation.node.example->nodes, animation.node.id);
        visual.x = animation.targetX;
        visual.y = animation.targetY;
    }
    m_NodeAnimations.clear();
}

void Application::enqueueNodeAnimation(
    const NodeReference& node,
    float startX,
    float startY,
    float targetX,
    float targetY) {
    if (std::abs(targetX - startX) < 0.5f && std::abs(targetY - startY) < 0.5f) {
        return;
    }
    view::NodeViewState& visual = findNodeVisual(node.example->nodes, node.id);
    visual.x = startX;
    visual.y = startY;
    m_NodeAnimations.push_back(
        {
            .node = node,
            .startX = startX,
            .startY = startY,
            .targetX = targetX,
            .targetY = targetY,
            .progress = 0.0f,
        });
}

void Application::raiseInDrawOrder(const NodeReference& node) {
    const auto iterator = std::find_if(
        m_DrawOrder.begin(),
        m_DrawOrder.end(),
        [&node](const NodeReference& candidate) {
            return candidate.example == node.example && candidate.id == node.id;
        });
    if (iterator == m_DrawOrder.end()) {
        throw std::logic_error("Missing node from draw order");
    }
    const NodeReference selected = *iterator;
    m_DrawOrder.erase(iterator);
    m_DrawOrder.push_back(selected);
}

void Application::drawClamp(
    float centerX,
    const char* label,
    const std::optional<NodeReference>& attachedNode) const {
    std::optional<render::NodeLayout> attachedLayout;

    if (attachedNode) {
        const view::NodeViewState& node = findNodeVisual(
            attachedNode->example->nodes,
            attachedNode->id);
        attachedLayout = layoutFor(node);
    }

    const float clampX = centerX - 78.0f;
    constexpr float clampWidth = 156.0f;
    constexpr float clampHeight = 56.0f;

    drawRectangle({clampX, CLAMP_Y, clampWidth, clampHeight}, m_Theme->workbench.clamp.body);
    drawRectangle(
        {clampX + 10.0f, CLAMP_Y + 10.0f, clampWidth - 20.0f, clampHeight - 20.0f},
        m_Theme->workbench.clamp.inset);
    drawRectangle(
        {centerX - 9.0f, CLAMP_Y + clampHeight, 18.0f, 34.0f},
        m_Theme->workbench.clamp.body);
    m_RobotoMonoPointerTextRenderer->draw(
        label,
        centerX - m_RobotoMonoPointerTextRenderer->measureWidth(label) / 2.0f,
        CLAMP_Y + 36.0f,
        m_Theme->workbench.clamp.label.red,
        m_Theme->workbench.clamp.label.green,
        m_Theme->workbench.clamp.label.blue,
        m_Theme->workbench.clamp.label.alpha);
    if (attachedLayout) {
        drawDirectionalPointer(
            centerX,
            CLAMP_Y + clampHeight + 34.0f,
            attachedLayout->referenceDock.centerX,
            attachedLayout->referenceDock.centerY + attachedLayout->referenceDock.radius,
            m_Theme->pointer.normal);
    }
}

void Application::drawNodeCard(
    const ListExample& example,
    const view::NodeViewState& node) const {
    constexpr float hoverGlowRadius = 24.0f;
    constexpr float selectedGlowRadius = 28.0f;
    constexpr float tapeTargetGlowRadius = 32.0f;
    constexpr float tapeSourceGlowRadius = 28.0f;
    constexpr float quadPadLeft = 42.0f;
    constexpr float quadPadTop = 42.0f;
    constexpr float quadPadRight = 58.0f;
    constexpr float quadPadBottom = 64.0f;

    const render::NodeLayout layout = layoutFor(node);
    const bool selected = isNodeSelected(example, node.id);
    const bool tapeSource = isTapeSource(example, node.id);
    const bool hovered = isNodeHovered(example, node.id) && !tapeSource;
    const bool tapeTarget = isTapeTarget(example, node.id);
    const bool dragged = isNodeDragged(example, node.id);

    const std::vector<Color>& palette = m_Theme->nodeCard.palette;
    const Color& cardColor = palette.empty()
                                 ? m_Theme->nodeCard.defaultFill
                                 : palette[node.paletteIndex % palette.size()];

    Color glowColor{0.0f, 0.0f, 0.0f, 0.0f};
    float glowRadius = 0.0f;
    if (tapeTarget) {
        glowColor = m_Theme->nodeCard.tapeTargetGlow;
        glowColor.alpha = 0.95f;
        glowRadius = tapeTargetGlowRadius;
    } else if (selected) {
        glowColor = m_Theme->nodeCard.selectedGlow;
        glowColor.alpha = 0.90f;
        glowRadius = selectedGlowRadius;
    } else if (hovered) {
        glowColor = m_Theme->nodeCard.hoverGlow;
        glowColor.alpha = 0.80f;
        glowRadius = hoverGlowRadius;
    }

    Color socketGlowColor{0.0f, 0.0f, 0.0f, 0.0f};
    float socketGlowRadius = 0.0f;
    if (tapeSource) {
        socketGlowColor = m_Theme->nodeCard.tapeSourceGlow;
        socketGlowColor.alpha = 0.92f;
        socketGlowRadius = tapeSourceGlowRadius;
    }

    const float elevation =
        dragged ? 1.0f : ((hovered || selected || tapeTarget) ? 0.28f : 0.0f);

    const float left = layout.card.x - quadPadLeft;
    const float top = layout.card.y - quadPadTop;
    const float right = layout.outputSocket.centerX + layout.outputSocket.radius + quadPadRight;
    const float bottom = layout.card.y + layout.card.height + quadPadBottom;

    const float vertices[] = {
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(top), right, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(bottom), left, bottom,
    };

    m_NodeCardShader->use();
    m_NodeCardShader->setVec4(
        "u_CardRect",
        layout.card.x,
        layout.card.y,
        layout.card.width,
        layout.card.height);
    m_NodeCardShader->setVec3(
        "u_DockCircle",
        layout.referenceDock.centerX,
        layout.referenceDock.centerY,
        layout.referenceDock.radius);
    m_NodeCardShader->setVec3(
        "u_SocketCircle",
        layout.outputSocket.centerX,
        layout.outputSocket.centerY,
        layout.outputSocket.radius);
    m_NodeCardShader->setVec4(
        "u_CardColor",
        cardColor.red,
        cardColor.green,
        cardColor.blue,
        cardColor.alpha);
    m_NodeCardShader->setVec4(
        "u_GlowColor",
        glowColor.red,
        glowColor.green,
        glowColor.blue,
        glowColor.alpha);
    m_NodeCardShader->setFloat("u_GlowRadius", glowRadius);
    m_NodeCardShader->setVec4(
        "u_SocketGlowColor",
        socketGlowColor.red,
        socketGlowColor.green,
        socketGlowColor.blue,
        socketGlowColor.alpha);
    m_NodeCardShader->setFloat("u_SocketGlowRadius", socketGlowRadius);
    m_NodeCardShader->setFloat("u_Elevation", elevation);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::drawNodeText(
    const ListExample& example,
    const view::NodeViewState& node) const {
    constexpr std::string_view nextLabel = "next";
    const render::NodeLayout layout = layoutFor(node);
    const std::string& value = example.list.node(node.id).value;
    const float valueX = layout.card.x +
                         (layout.card.width -
                          m_RobotoMonoValueTextRenderer->measureWidth(value)) /
                             2.0f;
    const float valueY = layout.card.y + (layout.card.height + 32.0f) / 2.0f;
    const float pointerLabelX = layout.outputSocket.centerX -
                                m_RobotoMonoPointerTextRenderer->measureWidth(nextLabel) / 2.0f;
    const float pointerLabelY = layout.outputSocket.centerY + 7.0f;

    // Subtle embossed drop shadows lift typography off the 3D card surface
    m_RobotoMonoValueTextRenderer->draw(
        value,
        valueX + 2.0f,
        valueY + 3.0f,
        0.02f,
        0.04f,
        0.08f,
        0.42f);
    m_RobotoMonoValueTextRenderer->draw(
        value,
        valueX,
        valueY,
        m_Theme->nodeCard.text.red,
        m_Theme->nodeCard.text.green,
        m_Theme->nodeCard.text.blue,
        m_Theme->nodeCard.text.alpha);
    m_RobotoMonoPointerTextRenderer->draw(
        nextLabel,
        pointerLabelX + 1.5f,
        pointerLabelY + 2.0f,
        0.02f,
        0.04f,
        0.08f,
        0.36f);
    m_RobotoMonoPointerTextRenderer->draw(
        nextLabel,
        pointerLabelX,
        pointerLabelY,
        m_Theme->nodeCard.text.red,
        m_Theme->nodeCard.text.green,
        m_Theme->nodeCard.text.blue,
        m_Theme->nodeCard.text.alpha);
}

void Application::drawExampleConnections(const ListExample& example) const {
    drawListPointers(example);
    drawNullEndpoints(example);
}

void Application::drawListPointers(const ListExample& example) const {
    for (const view::NodeViewState& source : example.nodes) {
        const std::optional<model::NodeId> destinationId = example.list.node(source.id).next;
        if (!destinationId) {
            continue;
        }

        const render::NodeLayout sourceLayout = layoutFor(source);
        const view::NodeViewState& destination = findNodeVisual(example.nodes, *destinationId);
        const render::NodeLayout destinationLayout = layoutFor(destination);
        const bool cutTargeted = isScissorsTarget(example, source.id);
        Color glowColor{0.0f, 0.0f, 0.0f, 0.0f};
        if (cutTargeted) {
            glowColor = m_Theme->pointer.scissorsGlow;
            glowColor.alpha = 0.92f;
        }
        drawDirectionalPointer(
            sourceLayout.outputSocket.centerX,
            sourceLayout.outputSocket.centerY,
            destinationLayout.card.x,
            destinationLayout.card.y + destinationLayout.card.height / 2.0f,
            cutTargeted ? m_Theme->pointer.scissorsHighlight : m_Theme->pointer.normal,
            glowColor,
            cutTargeted);
    }
}

void Application::drawHeadIndicator(const ListExample& example) const {
    constexpr std::string_view headLabel = "head";

    const std::optional<model::NodeId> headId = example.list.head();
    if (!headId) {
        return;
    }

    const view::NodeViewState& head = findNodeVisual(example.nodes, *headId);
    const render::NodeLayout layout = layoutFor(head);
    const float centerX = layout.referenceDock.centerX;
    drawDirectionalPointer(
        centerX,
        layout.card.y - 80.0f,
        centerX,
        layout.referenceDock.centerY + layout.referenceDock.radius,
        m_Theme->pointer.normal);
    m_RobotoRegularTextRenderer->draw(
        headLabel,
        centerX - m_RobotoRegularTextRenderer->measureWidth(headLabel) / 2.0f,
        layout.card.y - 100.0f,
        m_Theme->pointer.label.red,
        m_Theme->pointer.label.green,
        m_Theme->pointer.label.blue,
        m_Theme->pointer.label.alpha);
}

void Application::drawNullEndpoints(const ListExample& example) const {
    for (const view::NodeViewState& node : example.nodes) {
        if (!example.list.node(node.id).next) {
            drawNullEndpoint(node);
        }
    }
}

void Application::drawDirectionalPointer(
    float sourceX,
    float sourceY,
    float destinationX,
    float destinationY,
    const Color& accentColor,
    const Color& glowColor,
    bool showCutGuide) const {
    const float deltaX = destinationX - sourceX;
    const float deltaY = destinationY - sourceY;
    const float length = std::sqrt(deltaX * deltaX + deltaY * deltaY);
    if (length < 8.0f) {
        return;
    }

    const float directionX = deltaX / length;
    const float directionY = deltaY / length;
    const float perpendicularX = -directionY;
    const float perpendicularY = directionX;

    constexpr float padBack = 32.0f;
    constexpr float padFront = 36.0f;
    constexpr float padSide = 54.0f;

    const float tailX = sourceX - directionX * padBack;
    const float tailY = sourceY - directionY * padBack;
    const float tipX = destinationX + directionX * padFront;
    const float tipY = destinationY + directionY * padFront;

    const float p0x = tailX + perpendicularX * padSide;
    const float p0y = tailY + perpendicularY * padSide;
    const float p1x = tipX + perpendicularX * padSide;
    const float p1y = tipY + perpendicularY * padSide;
    const float p2x = tipX - perpendicularX * padSide;
    const float p2y = tipY - perpendicularY * padSide;
    const float p3x = tailX - perpendicularX * padSide;
    const float p3y = tailY - perpendicularY * padSide;

    const float vertices[] = {
        toNormalizedDeviceX(p0x), toNormalizedDeviceY(p0y), p0x, p0y,
        toNormalizedDeviceX(p1x), toNormalizedDeviceY(p1y), p1x, p1y,
        toNormalizedDeviceX(p2x), toNormalizedDeviceY(p2y), p2x, p2y,
        toNormalizedDeviceX(p0x), toNormalizedDeviceY(p0y), p0x, p0y,
        toNormalizedDeviceX(p2x), toNormalizedDeviceY(p2y), p2x, p2y,
        toNormalizedDeviceX(p3x), toNormalizedDeviceY(p3y), p3x, p3y,
    };

    m_TapePointerShader->use();
    m_TapePointerShader->setVec4("u_Endpoints", sourceX, sourceY, destinationX, destinationY);
    m_TapePointerShader->setVec4(
        "u_AccentColor",
        accentColor.red,
        accentColor.green,
        accentColor.blue,
        accentColor.alpha);
    m_TapePointerShader->setVec4(
        "u_GlowColor",
        glowColor.red,
        glowColor.green,
        glowColor.blue,
        glowColor.alpha);
    m_TapePointerShader->setFloat("u_CutGuide", showCutGuide ? 1.0f : 0.0f);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::drawNullEndpoint(const view::NodeViewState& node) const {
    constexpr float lineLength = 100.0f;
    constexpr float lineHeight = 8.0f;
    constexpr float dashLength = 16.0f;
    constexpr float dashGap = 10.0f;
    constexpr float labelGap = 20.0f;

    const render::NodeLayout layout = layoutFor(node);
    const float lineX = layout.outputSocket.centerX + layout.outputSocket.radius;
    const float lineY = layout.outputSocket.centerY - lineHeight / 2.0f;
    for (float offset = 0.0f; offset < lineLength; offset += dashLength + dashGap) {
        drawRectangle(
            {
                lineX + offset,
                lineY,
                std::min(dashLength, lineLength - offset),
                lineHeight,
            },
            m_Theme->pointer.normal);
    }
    m_RobotoMonoPointerTextRenderer->draw(
        "nullptr",
        lineX + lineLength + labelGap,
        layout.outputSocket.centerY + 7.0f,
        m_Theme->pointer.label.red,
        m_Theme->pointer.label.green,
        m_Theme->pointer.label.blue,
        m_Theme->pointer.label.alpha);
}

void Application::drawCircle(float centerX, float centerY, float radius, const Color& color) const {
    std::vector<float> vertices;
    vertices.reserve((CIRCLE_SEGMENTS + 2) * 2);
    vertices.push_back(toNormalizedDeviceX(centerX));
    vertices.push_back(toNormalizedDeviceY(centerY));

    for (int segment = 0; segment <= CIRCLE_SEGMENTS; ++segment) {
        const float angle = (static_cast<float>(segment) / CIRCLE_SEGMENTS) * 2.0f * PI;
        const float x = centerX + std::cos(angle) * radius;
        const float y = centerY + std::sin(angle) * radius;
        vertices.push_back(toNormalizedDeviceX(x));
        vertices.push_back(toNormalizedDeviceY(y));
    }

    m_ColorShader->use();
    m_ColorShader->setColor(color.red, color.green, color.blue, color.alpha);
    glBindVertexArray(m_RectangleVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_RectangleVertexBuffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
        vertices.data(),
        GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLE_FAN, 0, static_cast<GLsizei>(vertices.size() / 2));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::drawWoodPanel(
    const render::Rectangle& rectangle,
    const Color& baseColor,
    float grainStrength,
    float plankCount,
    float seed,
    float cornerRadius,
    float bevelWidth,
    float innerShadow,
    float dropShadow,
    bool verticalGrain) const {
    const float padLeft = dropShadow > 0.001f ? 14.0f : 2.0f;
    const float padTop = dropShadow > 0.001f ? 10.0f : 2.0f;
    const float padRight = dropShadow > 0.001f ? 28.0f : 2.0f;
    const float padBottom = dropShadow > 0.001f ? 32.0f : 2.0f;

    const float left = rectangle.x - padLeft;
    const float top = rectangle.y - padTop;
    const float right = rectangle.x + rectangle.width + padRight;
    const float bottom = rectangle.y + rectangle.height + padBottom;

    const float vertices[] = {
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(top), right, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(top), left, top,
        toNormalizedDeviceX(right), toNormalizedDeviceY(bottom), right, bottom,
        toNormalizedDeviceX(left), toNormalizedDeviceY(bottom), left, bottom,
    };

    m_WoodShader->use();
    m_WoodShader->setVec4("u_Rect", rectangle.x, rectangle.y, rectangle.width, rectangle.height);
    m_WoodShader->setVec4(
        "u_BaseColor",
        baseColor.red,
        baseColor.green,
        baseColor.blue,
        baseColor.alpha);
    m_WoodShader->setVec4("u_WoodParams", grainStrength, plankCount, seed, cornerRadius);
    m_WoodShader->setVec4(
        "u_LightingParams",
        bevelWidth,
        innerShadow,
        dropShadow,
        verticalGrain ? 1.0f : 0.0f);

    glBindVertexArray(m_NodeCardVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_NodeCardVertexBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::drawRectangle(const render::Rectangle& rectangle, const Color& color) const {
    const float left = toNormalizedDeviceX(rectangle.x);
    const float right = toNormalizedDeviceX(rectangle.x + rectangle.width);
    const float top = toNormalizedDeviceY(rectangle.y);
    const float bottom = toNormalizedDeviceY(rectangle.y + rectangle.height);

    const float vertices[] = {
        left, top,
        right, top,
        right, bottom,
        left, top,
        right, bottom,
        left, bottom,
    };

    m_ColorShader->use();
    m_ColorShader->setColor(color.red, color.green, color.blue, color.alpha);
    glBindVertexArray(m_RectangleVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_RectangleVertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Application::enableCanvasScissor(const render::Rectangle& rectangle) const {
    const ViewportRect& viewport = m_Window->getViewport();
    const float scaleX = static_cast<float>(viewport.width) / Window::TARGET_WIDTH;
    const float scaleY = static_cast<float>(viewport.height) / Window::TARGET_HEIGHT;
    const int scissorX = viewport.x + static_cast<int>(std::floor(rectangle.x * scaleX));
    const int scissorY = viewport.y + static_cast<int>(std::floor(
                                          (Window::TARGET_HEIGHT - (rectangle.y + rectangle.height)) *
                                          scaleY));
    const int scissorWidth = std::max(0, static_cast<int>(std::ceil(rectangle.width * scaleX)));
    const int scissorHeight = std::max(0, static_cast<int>(std::ceil(rectangle.height * scaleY)));
    glEnable(GL_SCISSOR_TEST);
    glScissor(scissorX, scissorY, scissorWidth, scissorHeight);
}

void Application::recordCode(std::string line, CodeEntryKind kind) {
    m_CodeLog.push(std::move(line), kind, CODE_DRAWER_VISIBLE_LINES);
}

std::string Application::pointerExpressionForNode(
    const NodeReference& node,
    bool allowCurr,
    bool allowTemp) const {
    if (allowCurr && m_CurrNode && m_CurrNode->example == node.example &&
        m_CurrNode->id == node.id) {
        return "curr";
    }
    if (allowTemp && m_TempNode && m_TempNode->example == node.example &&
        m_TempNode->id == node.id) {
        return "temp";
    }
    if (node.example->list.head() == node.id) {
        return "head";
    }
    if (allowCurr && m_CurrNode && m_CurrNode->example == node.example &&
        m_CurrNode->example->list.node(m_CurrNode->id).next == node.id) {
        return "curr->next";
    }
    if (allowTemp && m_TempNode && m_TempNode->example == node.example &&
        m_TempNode->example->list.node(m_TempNode->id).next == node.id) {
        return "temp->next";
    }
    if (const std::optional<model::NodeId> headId = node.example->list.head();
        headId && node.example->list.node(*headId).next == node.id) {
        return "head->next";
    }
    return "node_" + std::to_string(node.id.value);
}

std::string Application::formatPointerWatch() const {
    const auto describeOptId = [this](std::optional<model::NodeId> id) -> std::string {
        if (!id || !m_CorrectExample.list.contains(*id)) {
            return "nullptr";
        }
        return "\"" + m_CorrectExample.list.node(*id).value + "\"";
    };
    const auto describeRef = [&describeOptId](const std::optional<NodeReference>& ref) {
        return describeOptId(ref ? std::optional<model::NodeId>{ref->id} : std::nullopt);
    };

    return "head -> " + describeOptId(m_CorrectExample.list.head()) +
           "   |   curr -> " + describeRef(m_CurrNode) +
           "   |   temp -> " + describeRef(m_TempNode);
}

render::Rectangle Application::codeDrawerFaceRect() const {
    const float t = std::clamp(m_CodeDrawerOpenAmount, 0.0f, 1.0f);
    const float eased = t * t * (3.0f - 2.0f * t);
    return {
        CODE_DRAWER_X,
        DRAWER_Y + (CODE_DRAWER_TRAY_HEIGHT * eased),
        CODE_DRAWER_WIDTH,
        DRAWER_HEIGHT,
    };
}

render::Rectangle Application::codeDrawerBoundsRect() const {
    const render::Rectangle face = codeDrawerFaceRect();
    return {
        CODE_DRAWER_X - 6.0f,
        DRAWER_Y - 6.0f,
        CODE_DRAWER_WIDTH + 12.0f,
        (face.y - DRAWER_Y) + DRAWER_HEIGHT + 12.0f,
    };
}

bool Application::isPointBlockedByOpenCodeDrawer(float x, float y) const {
    return m_CodeDrawerOpenAmount > 0.05f &&
           isPointInsideRectangle(codeDrawerBoundsRect(), x, y);
}

bool Application::isCodeDrawerFaceHovered() const {
    if (!Input::isMouseInsideCanvas() || m_DragState) {
        return false;
    }
    const glm::vec2 mouse = Input::getMousePosition();
    if (!isPointInsideRectangle(codeDrawerFaceRect(), mouse.x, mouse.y)) {
        return false;
    }
    if (m_CodeDrawerOpenAmount <= 0.05f && findTopmostCard(mouse.x, mouse.y).has_value()) {
        return false;
    }
    return true;
}

render::Rectangle Application::hintDrawerFaceRect() const {
    const float t = std::clamp(m_HintDrawerOpenAmount, 0.0f, 1.0f);
    const float eased = t * t * (3.0f - 2.0f * t);
    return {
        HINT_DRAWER_X,
        DRAWER_Y + (HINT_DRAWER_TRAY_HEIGHT * eased),
        HINT_DRAWER_WIDTH,
        DRAWER_HEIGHT,
    };
}

render::Rectangle Application::hintDrawerBoundsRect() const {
    const render::Rectangle face = hintDrawerFaceRect();
    return {
        HINT_DRAWER_X - 6.0f,
        DRAWER_Y - 6.0f,
        HINT_DRAWER_WIDTH + 12.0f,
        (face.y - DRAWER_Y) + DRAWER_HEIGHT + 12.0f,
    };
}

bool Application::isPointBlockedByOpenHintDrawer(float x, float y) const {
    return m_HintDrawerOpenAmount > 0.05f &&
           isPointInsideRectangle(hintDrawerBoundsRect(), x, y);
}

bool Application::isPointBlockedByOpenDrawer(float x, float y) const {
    return isPointBlockedByOpenCodeDrawer(x, y) || isPointBlockedByOpenHintDrawer(x, y);
}

bool Application::isHintDrawerFaceHovered() const {
    if (!Input::isMouseInsideCanvas() || m_DragState) {
        return false;
    }
    const glm::vec2 mouse = Input::getMousePosition();
    if (!isPointInsideRectangle(hintDrawerFaceRect(), mouse.x, mouse.y)) {
        return false;
    }
    if (m_HintDrawerOpenAmount <= 0.05f && m_HeldTool == HeldTool::None &&
        findTopmostCard(mouse.x, mouse.y).has_value()) {
        return false;
    }
    return true;
}

std::optional<Application::HeldTool> Application::toolAt(float x, float y) const {
    if (isPointInsideRectangle(TAPE_TOOL_SLOT, x, y)) {
        return HeldTool::Tape;
    }
    if (isPointInsideRectangle(SCISSORS_TOOL_SLOT, x, y)) {
        return HeldTool::Scissors;
    }
    if (isPointInsideRectangle(KEY_TOOL_SLOT, x, y)) {
        return HeldTool::Key;
    }
    if (isPointInsideRectangle(PAPERCLIP_TOOL_SLOT, x, y)) {
        return HeldTool::Paperclip;
    }
    return std::nullopt;
}

std::optional<Application::ClampTarget> Application::advanceToolAt(float x, float y) const {
    if (isPointInsideRectangle(CURR_ADVANCE_TOOL_SLOT, x, y)) {
        return ClampTarget::Curr;
    }
    if (isPointInsideRectangle(TEMP_ADVANCE_TOOL_SLOT, x, y)) {
        return ClampTarget::Temp;
    }
    return std::nullopt;
}

std::optional<Application::ClampTarget> Application::emptyClampSlotAt(float x, float y) const {
    if (!m_CurrNode && isPointInsideRectangle(CURR_CLAMP_SLOT, x, y)) {
        return ClampTarget::Curr;
    }
    if (!m_TempNode && isPointInsideRectangle(TEMP_CLAMP_SLOT, x, y)) {
        return ClampTarget::Temp;
    }
    return std::nullopt;
}

render::Rectangle Application::introCardRect(std::size_t index) {
    return {
        INTRO_CARDS_START_X + static_cast<float>(index) * (INTRO_CARD_WIDTH + INTRO_CARD_GAP),
        INTRO_CARDS_Y,
        INTRO_CARD_WIDTH,
        INTRO_CARD_HEIGHT,
    };
}

std::optional<IntroOption> Application::introOptionAt(float x, float y) const {
    const auto isInsideTabLocal = [](float axisOut, float perp) {
        const float knobDx = axisOut - 32.0f;
        const bool inKnob = (knobDx * knobDx + perp * perp) <= (27.0f * 27.0f);
        const bool inNeck =
            axisOut >= 0.0f && axisOut <= 24.0f && std::abs(perp) <= 14.0f;
        return inKnob || inNeck;
    };

    const auto isInsidePiece = [&isInsideTabLocal](std::size_t index, float px, float py) {
        const render::Rectangle rect = introCardRect(index);
        const glm::vec4 sides = introPuzzleSides(static_cast<int>(index), 0);
        const float cx = rect.x + (rect.width * 0.5f);
        const float cy = rect.y + (rect.height * 0.5f);
        const float halfW = rect.width * 0.5f;
        const float halfH = rect.height * 0.5f;
        const float rx = px - cx;
        const float ry = py - cy;

        // Protruding tabs belong to this piece even outside its base rectangle
        if (sides.x > 0.5f && isInsideTabLocal(-(rx + halfW), ry)) {
            return true;
        }
        if (sides.y > 0.5f && isInsideTabLocal(rx - halfW, ry)) {
            return true;
        }
        if (sides.z > 0.5f && isInsideTabLocal(-(ry + halfH), rx)) {
            return true;
        }
        if (sides.w > 0.5f && isInsideTabLocal(ry - halfH, rx)) {
            return true;
        }

        if (!isPointInsideRectangle(rect, px, py)) {
            return false;
        }

        // Concave cutouts belong to the neighboring piece, not this piece
        if (sides.x < -0.5f && isInsideTabLocal(rx + halfW, ry)) {
            return false;
        }
        if (sides.y < -0.5f && isInsideTabLocal(-(rx - halfW), ry)) {
            return false;
        }
        if (sides.z < -0.5f && isInsideTabLocal(ry + halfH, rx)) {
            return false;
        }
        if (sides.w < -0.5f && isInsideTabLocal(-(ry - halfH), rx)) {
            return false;
        }

        return true;
    };

    for (std::size_t index = 0; index < INTRO_OPTIONS.size(); ++index) {
        if (isInsidePiece(index, x, y)) {
            return INTRO_OPTIONS[index].id;
        }
    }
    return std::nullopt;
}

void Application::enterSandbox() {
    m_IntroCardHoverAmounts.fill(0.0f);
    m_IntroStatusRemaining = 0.0f;
    m_HeldTool = HeldTool::None;
    m_DragState.reset();
    m_TapeDrag.reset();
    m_HoveredNode.reset();
    m_SelectedNode.reset();
}

void Application::returnToIntro() {
    finishNodeAnimations();
    saveSandbox();
    m_HeldTool = HeldTool::None;
    m_DragState.reset();
    m_TapeDrag.reset();
    m_HoveredNode.reset();
    m_HoveredScissorsTarget.reset();
    m_HoveredTapeSource.reset();
    m_HoveredTapeTarget.reset();
    m_IntroCardHoverAmounts.fill(0.0f);
    m_IntroStatusRemaining = 0.0f;
    m_ScreenController.returnToIntro();
}

bool Application::isInitButtonAt(float x, float y) const {
    return isPointInsideRectangle(INIT_BUTTON, x, y);
}

bool Application::isInitButtonHovered() const {
    if (!Input::isMouseInsideCanvas()) {
        return false;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    return isInitButtonAt(mouse.x, mouse.y);
}

bool Application::isMenuButtonAt(float x, float y) const {
    return isPointInsideRectangle(MENU_BUTTON, x, y);
}

bool Application::isMenuButtonHovered() const {
    if (!Input::isMouseInsideCanvas()) {
        return false;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    return isMenuButtonAt(mouse.x, mouse.y);
}

bool Application::isRubbishBinDropTarget() const {
    if (!m_DragState || m_HeldTool != HeldTool::None || m_HintDrawerOpenAmount > 0.05f) {
        return false;
    }

    const view::NodeViewState& draggedNode = findNodeVisual(
        m_DragState->node.example->nodes,
        m_DragState->node.id);
    const float centerX = draggedNode.x + (render::NODE_CARD_WIDTH / 2.0f);
    const float centerY = draggedNode.y + (render::NODE_CARD_HEIGHT / 2.0f);
    return isPointInsideRectangle(RUBBISH_BIN_DROP_AREA, centerX, centerY);
}

bool Application::isKeyTargetHovered() const {
    if (m_HeldTool != HeldTool::Key || !Input::isMouseInsideCanvas()) {
        return false;
    }

    const glm::vec2 mouse = Input::getMousePosition();
    return isPointInsideRectangle(hintDrawerFaceRect(), mouse.x, mouse.y);
}

std::optional<Application::NodeReference> Application::findScissorsTarget(float x, float y) const {
    for (auto iterator = m_DrawOrder.rbegin(); iterator != m_DrawOrder.rend(); ++iterator) {
        if (!isExternallyReferenced(*iterator)) {
            continue;
        }
        const view::NodeViewState& source = findNodeVisual(iterator->example->nodes, iterator->id);
        const std::optional<model::NodeId> destinationId =
            iterator->example->list.node(iterator->id).next;
        if (!destinationId) {
            continue;
        }

        const view::NodeViewState& destination = findNodeVisual(
            iterator->example->nodes,
            *destinationId);
        const render::NodeLayout sourceLayout = layoutFor(source);
        const render::NodeLayout destinationLayout = layoutFor(destination);
        if (render::isPointInsidePointerHitArea(
                sourceLayout.outputSocket.centerX,
                sourceLayout.outputSocket.centerY,
                destinationLayout.card.x,
                destinationLayout.card.y + destinationLayout.card.height / 2.0f,
                x,
                y,
                SCISSORS_POINTER_HIT_RADIUS)) {
            return *iterator;
        }
    }
    return std::nullopt;
}

std::optional<Application::NodeReference> Application::findTapeOutput(float x, float y) const {
    for (auto iterator = m_DrawOrder.rbegin(); iterator != m_DrawOrder.rend(); ++iterator) {
        if (!isExternallyReferenced(*iterator)) {
            continue;
        }
        const view::NodeViewState& node = findNodeVisual(iterator->example->nodes, iterator->id);
        if (render::isPointInsideNextOutput(node, x, y)) {
            return *iterator;
        }
    }
    return std::nullopt;
}

std::optional<Application::NodeReference> Application::findTapeTarget(float x, float y) const {
    for (auto iterator = m_DrawOrder.rbegin(); iterator != m_DrawOrder.rend(); ++iterator) {
        if (!isExternallyReferenced(*iterator)) {
            continue;
        }
        const view::NodeViewState& node = findNodeVisual(iterator->example->nodes, iterator->id);
        if (render::isPointInsideNextInput(node, x, y)) {
            return *iterator;
        }
    }
    return std::nullopt;
}

bool Application::isExternallyReferenced(const NodeReference& node) const {
    return node.example->list.head() == node.id ||
           (m_CurrNode && m_CurrNode->example == node.example && m_CurrNode->id == node.id) ||
           (m_TempNode && m_TempNode->example == node.example && m_TempNode->id == node.id);
}

bool Application::isNodeClamped(const NodeReference& node) const {
    return (m_CurrNode && m_CurrNode->example == node.example && m_CurrNode->id == node.id) ||
           (m_TempNode && m_TempNode->example == node.example && m_TempNode->id == node.id);
}

std::optional<std::size_t> Application::deckIndexForLead(const NodeReference& node) const {
    for (std::size_t index = 0; index < m_Decks.size(); ++index) {
        const DeckState& deck = m_Decks.at(index);
        if (deck.lead.example == node.example && deck.lead.id == node.id) {
            return index;
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> Application::deckIndexContaining(const NodeReference& node) const {
    if (const std::optional<std::size_t> leadIndex = deckIndexForLead(node)) {
        return leadIndex;
    }
    for (std::size_t index = 0; index < m_Decks.size(); ++index) {
        const DeckState& deck = m_Decks.at(index);
        for (const DeckMember& member : deck.members) {
            if (deck.lead.example == node.example && member.id == node.id) {
                return index;
            }
        }
    }
    return std::nullopt;
}

bool Application::isDeckMember(const NodeReference& node) const {
    const std::optional<std::size_t> deckIndex = deckIndexContaining(node);
    return deckIndex && m_Decks.at(*deckIndex).lead.id != node.id;
}

bool Application::isScissorsTarget(const ListExample& example, model::NodeId id) const {
    return m_HoveredScissorsTarget && m_HoveredScissorsTarget->example == &example &&
           m_HoveredScissorsTarget->id == id;
}

bool Application::isTapeSource(const ListExample& example, model::NodeId id) const {
    const auto matches = [&example, id](const std::optional<NodeReference>& reference) {
        return reference && reference->example == &example && reference->id == id;
    };
    return matches(m_HoveredTapeSource) ||
           (m_TapeDrag && m_TapeDrag->source.example == &example &&
            m_TapeDrag->source.id == id);
}

bool Application::isTapeTarget(const ListExample& example, model::NodeId id) const {
    return m_HoveredTapeTarget && m_HoveredTapeTarget->example == &example &&
           m_HoveredTapeTarget->id == id;
}

void Application::attachDraggedNodeToClamp(
    std::optional<NodeReference>& attachedNode,
    const render::Rectangle& slot) {
    if (!m_DragState) {
        throw std::logic_error("Cannot attach a node without an active drag");
    }

    view::NodeViewState& node = findNodeVisual(
        m_DragState->node.example->nodes,
        m_DragState->node.id);
    if (
        attachedNode &&
        (attachedNode->example != m_DragState->node.example ||
         attachedNode->id != m_DragState->node.id)) {
        view::NodeViewState& ejectedNode = findNodeVisual(
            attachedNode->example->nodes,
            attachedNode->id);
        const render::Rectangle ejectionPosition = randomClampEjectionPosition(slot);
        ejectedNode.x = ejectionPosition.x;
        ejectedNode.y = ejectionPosition.y;
    }

    if (!m_DragState->startedInCurr && !m_DragState->startedInTemp) {
        m_PreClampPositions[m_DragState->node.id] = {m_DragState->initialX, m_DragState->initialY};
    }

    const float snapDeltaX = slot.x - node.x;
    const float snapDeltaY = slot.y - node.y;
    node.x = slot.x;
    node.y = slot.y;
    for (const DraggedNode& downstreamNode : m_DragState->downstreamNodes) {
        view::NodeViewState& visual = findNodeVisual(
            m_DragState->node.example->nodes,
            downstreamNode.id);
        visual.x += snapDeltaX;
        visual.y += snapDeltaY;
    }
    attachedNode = m_DragState->node;
}

void Application::deleteNode(const NodeReference& node) {
    const auto matches = [&node](const NodeReference& candidate) {
        return candidate.example == node.example && candidate.id == node.id;
    };
    const auto clearIfMatches = [&matches](std::optional<NodeReference>& candidate) {
        if (candidate && matches(*candidate)) {
            candidate.reset();
        }
    };

    expandDeckContaining(node);
    clearIfMatches(m_CurrNode);
    clearIfMatches(m_TempNode);
    clearIfMatches(m_HoveredNode);
    clearIfMatches(m_SelectedNode);
    clearIfMatches(m_HoveredScissorsTarget);
    clearIfMatches(m_HoveredTapeSource);
    clearIfMatches(m_HoveredTapeTarget);
    if (m_TapeDrag && matches(m_TapeDrag->source)) {
        m_TapeDrag.reset();
    }

    std::erase_if(
        m_NodeAnimations,
        [&matches](const NodeMoveAnimation& animation) { return matches(animation.node); });
    m_PreClampPositions.erase(node.id);
    std::erase_if(m_DrawOrder, matches);
    std::erase_if(
        node.example->nodes,
        [&node](const view::NodeViewState& visual) {
            return visual.id == node.id;
        });
    node.example->list.eraseNode(node.id);
}

void Application::spawnNodeAtClamp(ClampTarget target) {
    const render::Rectangle& slot =
        target == ClampTarget::Curr ? CURR_CLAMP_SLOT : TEMP_CLAMP_SLOT;
    std::optional<NodeReference>& attachedNode =
        target == ClampTarget::Curr ? m_CurrNode : m_TempNode;
    if (attachedNode) {
        throw std::logic_error("Cannot spawn a node into an occupied clamp");
    }

    std::uniform_int_distribution<int> letterDistribution('A', 'Z');
    std::size_t paletteIndex = 0;
    if (!m_Theme->nodeCard.palette.empty()) {
        std::uniform_int_distribution<std::size_t> paletteDistribution(
            0,
            m_Theme->nodeCard.palette.size() - 1);
        paletteIndex = paletteDistribution(m_RandomEngine);
    }

    const std::string spawnedValue(1, static_cast<char>(letterDistribution(m_RandomEngine)));
    const model::NodeId id = m_CorrectExample.list.emplaceNode(spawnedValue);
    m_CorrectExample.nodes.push_back(
        {
            .id = id,
            .x = slot.x,
            .y = slot.y,
            .paletteIndex = paletteIndex,
        });
    const NodeReference node{.example = &m_CorrectExample, .id = id};
    m_DrawOrder.push_back(node);
    attachedNode = node;
    const char* clampName = target == ClampTarget::Curr ? "curr" : "temp";
    recordCode(std::string(clampName) + " = new Node_T{\"" + spawnedValue + "\"};");
    saveSandbox();
}

void Application::toggleDeck(const NodeReference& lead) {
    if (const std::optional<std::size_t> index = deckIndexForLead(lead)) {
        struct UnfoldStep {
            NodeReference node;
            float startX;
            float startY;
            float targetX;
            float targetY;
        };
        std::vector<UnfoldStep> steps;
        {
            const DeckState& deck = m_Decks.at(*index);
            steps.reserve(deck.members.size());
            for (const DeckMember& member : deck.members) {
                const view::NodeViewState& visual =
                    findNodeVisual(deck.lead.example->nodes, member.id);
                steps.push_back(
                    {
                        .node = {.example = deck.lead.example, .id = member.id},
                        .startX = visual.x,
                        .startY = visual.y,
                        .targetX = member.originalX,
                        .targetY = member.originalY,
                    });
            }
        }
        const std::string leadExpr = pointerExpressionForNode(lead, true, true);
        expandDeck(*index);
        recordCode("// [UNCLIP] unfolded deck after " + leadExpr, CodeEntryKind::Comment);
        saveSandbox();
        for (const UnfoldStep& step : steps) {
            enqueueNodeAnimation(
                step.node,
                step.startX,
                step.startY,
                step.targetX,
                step.targetY);
        }
        return;
    }
    if (isDeckMember(lead)) {
        return;
    }

    DeckState deck{
        .lead = lead,
    };
    for (const model::NodeId downstreamId : lead.example->list.downstreamNodeIds(lead.id)) {
        const NodeReference candidate{.example = lead.example, .id = downstreamId};
        if (isExternallyReferenced(candidate)) {
            break;
        }
        if (deckIndexForLead(candidate) || isDeckMember(candidate)) {
            return;
        }
        const view::NodeViewState& visual = findNodeVisual(lead.example->nodes, downstreamId);
        deck.members.push_back(
            {
                .id = downstreamId,
                .originalX = visual.x,
                .originalY = visual.y,
            });
    }
    if (deck.members.empty()) {
        return;
    }

    const std::size_t foldedCount = deck.members.size();
    const std::string leadExpr = pointerExpressionForNode(lead, true, true);
    m_Decks.push_back(std::move(deck));
    const DeckState& createdDeck = m_Decks.back();
    applyDeckLayout(createdDeck);
    recordCode(
        "// [CLIP] folded " + std::to_string(foldedCount) +
            (foldedCount == 1 ? " node after " : " nodes after ") + leadExpr,
        CodeEntryKind::Comment);
    saveSandbox();

    for (const DeckMember& member : createdDeck.members) {
        const view::NodeViewState& visual =
            findNodeVisual(createdDeck.lead.example->nodes, member.id);
        enqueueNodeAnimation(
            {.example = createdDeck.lead.example, .id = member.id},
            member.originalX,
            member.originalY,
            visual.x,
            visual.y);
    }
}

void Application::expandDeck(std::size_t index) {
    if (index >= m_Decks.size()) {
        throw std::out_of_range("Unknown deck");
    }

    const DeckState& deck = m_Decks.at(index);
    for (const DeckMember& member : deck.members) {
        view::NodeViewState& visual = findNodeVisual(deck.lead.example->nodes, member.id);
        visual.x = member.originalX;
        visual.y = member.originalY;
    }
    m_Decks.erase(m_Decks.begin() + static_cast<std::ptrdiff_t>(index));
}

void Application::expandDeckContaining(const NodeReference& node) {
    if (const std::optional<std::size_t> index = deckIndexContaining(node)) {
        expandDeck(*index);
    }
}

void Application::applyDeckLayout(const DeckState& deck) {
    const view::NodeViewState& leadVisual = findNodeVisual(deck.lead.example->nodes, deck.lead.id);
    for (std::size_t index = 0; index < deck.members.size(); ++index) {
        view::NodeViewState& visual =
            findNodeVisual(deck.lead.example->nodes, deck.members.at(index).id);
        const float offset =
            DECK_OFFSET_STEP * static_cast<float>(std::min(index + 1, MAX_VISIBLE_DECK_LAYERS));
        visual.x = leadVisual.x + offset;
        visual.y = leadVisual.y - offset;
    }
}

void Application::updateDeckOriginalPositions(const DragState& dragState) {
    const auto initialPositionFor = [&dragState](model::NodeId id)
        -> std::optional<glm::vec2> {
        if (dragState.node.id == id) {
            return glm::vec2{dragState.initialX, dragState.initialY};
        }
        for (const DraggedNode& downstreamNode : dragState.downstreamNodes) {
            if (downstreamNode.id == id) {
                return glm::vec2{downstreamNode.initialX, downstreamNode.initialY};
            }
        }
        return std::nullopt;
    };

    for (DeckState& deck : m_Decks) {
        for (DeckMember& member : deck.members) {
            const std::optional<glm::vec2> initialPosition = initialPositionFor(member.id);
            if (!initialPosition) {
                continue;
            }
            const view::NodeViewState& visual =
                findNodeVisual(deck.lead.example->nodes, member.id);
            member.originalX += visual.x - initialPosition->x;
            member.originalY += visual.y - initialPosition->y;
        }
    }
}

render::Rectangle Application::randomClampEjectionPosition(const render::Rectangle& slot) {
    constexpr float minimumHorizontalOffset = 50.0f;
    constexpr float maximumHorizontalOffset = 400.0f;
    constexpr float minimumVerticalOffset = 50.0f;
    constexpr float maximumVerticalOffset = 200.0f;
    std::uniform_real_distribution<float> horizontalOffsetDistribution(
        minimumHorizontalOffset,
        maximumHorizontalOffset);
    std::uniform_real_distribution<float> verticalOffsetDistribution(
        minimumVerticalOffset,
        maximumVerticalOffset);
    std::bernoulli_distribution directionDistribution;
    const float horizontalOffset = horizontalOffsetDistribution(m_RandomEngine);

    return {
        .x = slot.x + (directionDistribution(m_RandomEngine) ? horizontalOffset : -horizontalOffset),
        .y = slot.y + slot.height + verticalOffsetDistribution(m_RandomEngine),
        .width = render::NODE_CARD_WIDTH,
        .height = render::NODE_CARD_HEIGHT,
    };
}

void Application::bringToFront(const NodeReference& node) {
    const auto iterator = std::find_if(
        m_DrawOrder.begin(),
        m_DrawOrder.end(),
        [&node](const NodeReference& candidate) {
            return candidate.example == node.example && candidate.id == node.id;
        });
    if (iterator == m_DrawOrder.end()) {
        throw std::logic_error("Missing node from draw order");
    }

    const NodeReference selected = *iterator;
    m_DrawOrder.erase(iterator);
    m_DrawOrder.push_back(selected);

    if (m_CurrNode && m_CurrNode->example == node.example && m_CurrNode->id == node.id) {
        m_CurrNode.reset();
    }
    if (m_TempNode && m_TempNode->example == node.example && m_TempNode->id == node.id) {
        m_TempNode.reset();
    }
}

std::optional<Application::NodeReference> Application::findTopmostCard(float x, float y) const {
    for (auto iterator = m_DrawOrder.rbegin(); iterator != m_DrawOrder.rend(); ++iterator) {
        if (isDeckMember(*iterator)) {
            continue;
        }
        const view::NodeViewState& node = findNodeVisual(iterator->example->nodes, iterator->id);
        if (render::isPointInsideCard(node, x, y)) {
            return *iterator;
        }
    }
    return std::nullopt;
}

bool Application::isNodeHovered(const ListExample& example, model::NodeId id) const {
    return m_HoveredNode && m_HoveredNode->example == &example && m_HoveredNode->id == id;
}

bool Application::isNodeSelected(const ListExample& example, model::NodeId id) const {
    return m_SelectedNode && m_SelectedNode->example == &example && m_SelectedNode->id == id;
}

bool Application::isNodeDragged(const ListExample& example, model::NodeId id) const {
    if (!m_DragState || m_DragState->node.example != &example) {
        return false;
    }
    if (m_DragState->node.id == id) {
        return true;
    }
    return std::any_of(
        m_DragState->downstreamNodes.begin(),
        m_DragState->downstreamNodes.end(),
        [id](const DraggedNode& candidate) { return candidate.id == id; });
}

render::NodeLayout Application::layoutFor(const view::NodeViewState& node) {
    return render::makeNodeLayout(node.x, node.y);
}

view::NodeViewState& Application::findNodeVisual(
    std::vector<view::NodeViewState>& nodes,
    model::NodeId id) {
    for (view::NodeViewState& node : nodes) {
        if (node.id == id) {
            return node;
        }
    }
    throw std::logic_error("Missing layout for linked-list node");
}

const view::NodeViewState& Application::findNodeVisual(
    const std::vector<view::NodeViewState>& nodes,
    model::NodeId id) const {
    for (const view::NodeViewState& node : nodes) {
        if (node.id == id) {
            return node;
        }
    }
    throw std::logic_error("Missing layout for linked-list node");
}

void Application::loadSandbox(const std::filesystem::path& path) {
    applySandboxState(SandboxStateStore::load(path));
}

void Application::resetSandbox() {
    loadSandbox(INITIAL_SANDBOX_PATH);
    m_CodeLog.clear();
    m_HintDrawer.reset();
    m_HintLockedFeedbackRemaining = 0.0f;
    recordCode("// Sandbox reset to initial list", CodeEntryKind::Comment);
    saveSandbox();
}

void Application::saveSandbox() const {
    SandboxStateStore::save(SANDBOX_SAVE_PATH, sandboxState());
}

void Application::applySandboxState(const SandboxState& state) {
    m_CorrectExample = {};
    m_DrawOrder.clear();
    m_HoveredNode.reset();
    m_SelectedNode.reset();
    m_CurrNode.reset();
    m_TempNode.reset();
    m_DragState.reset();
    m_HoveredScissorsTarget.reset();
    m_TapeDrag.reset();
    m_HoveredTapeSource.reset();
    m_HoveredTapeTarget.reset();
    m_Decks.clear();
    m_NodeAnimations.clear();
    m_PreClampPositions.clear();
    m_HeldTool = HeldTool::None;
    m_CurrAdvanceFeedback = AdvanceFeedback::None;
    m_TempAdvanceFeedback = AdvanceFeedback::None;
    m_CurrAdvanceFeedbackRemaining = 0.0f;
    m_TempAdvanceFeedbackRemaining = 0.0f;
    m_RubbishBinOpenAmount = 0.0f;

    std::unordered_map<std::uint32_t, model::NodeId> nodeIds;
    nodeIds.reserve(state.nodes.size());
    for (const SandboxNodeState& nodeState : state.nodes) {
        const model::NodeId id = m_CorrectExample.list.emplaceNode(nodeState.value);
        nodeIds.emplace(nodeState.id, id);
        m_CorrectExample.nodes.push_back(
            {
                .id = id,
                .x = nodeState.x,
                .y = nodeState.y,
                .paletteIndex = nodeState.paletteIndex,
            });
        m_DrawOrder.push_back({.example = &m_CorrectExample, .id = id});
    }

    const auto resolveId = [&nodeIds](std::uint32_t persistedId) {
        const auto iterator = nodeIds.find(persistedId);
        if (iterator == nodeIds.end()) {
            throw std::logic_error("Sandbox state references a missing node");
        }
        return iterator->second;
    };
    for (const SandboxNodeState& nodeState : state.nodes) {
        if (nodeState.nextId) {
            m_CorrectExample.list.setNext(resolveId(nodeState.id), resolveId(*nodeState.nextId));
        }
    }
    if (state.headId) {
        m_CorrectExample.list.setHead(resolveId(*state.headId));
    }
    const auto makeReference = [this, &resolveId](std::optional<std::uint32_t> persistedId)
        -> std::optional<NodeReference> {
        if (!persistedId) {
            return std::nullopt;
        }
        return NodeReference{.example = &m_CorrectExample, .id = resolveId(*persistedId)};
    };
    m_CurrNode = makeReference(state.currId);
    m_TempNode = makeReference(state.tempId);
    for (const SandboxDeckState& deckState : state.decks) {
        DeckState deck{
            .lead = {
                .example = &m_CorrectExample,
                .id = resolveId(deckState.leadId),
            },
        };
        for (const SandboxDeckMemberState& memberState : deckState.members) {
            deck.members.push_back(
                {
                    .id = resolveId(memberState.id),
                    .originalX = memberState.originalX,
                    .originalY = memberState.originalY,
                });
        }
        m_Decks.push_back(std::move(deck));
        applyDeckLayout(m_Decks.back());
    }

    if (!m_CorrectExample.list.isConsistent()) {
        throw std::logic_error("Loaded sandbox state is inconsistent");
    }
}

SandboxState Application::sandboxState() const {
    SandboxState state{
        .headId = m_CorrectExample.list.head()
                      ? std::optional<std::uint32_t>{m_CorrectExample.list.head()->value}
                      : std::nullopt,
    };
    state.nodes.reserve(m_CorrectExample.nodes.size());
    for (const view::NodeViewState& visual : m_CorrectExample.nodes) {
        const model::SinglyLinkedList<std::string>::Node& node =
            m_CorrectExample.list.node(visual.id);
        state.nodes.push_back(
            {
                .id = node.id.value,
                .value = node.value,
                .nextId = node.next ? std::optional<std::uint32_t>{node.next->value} : std::nullopt,
                .x = visual.x,
                .y = visual.y,
                .paletteIndex = visual.paletteIndex,
            });
    }
    const auto persistedReferenceId = [this](const std::optional<NodeReference>& reference)
        -> std::optional<std::uint32_t> {
        if (!reference) {
            return std::nullopt;
        }
        if (reference->example != &m_CorrectExample) {
            throw std::logic_error("Cannot save a reference from an unknown sandbox");
        }
        return reference->id.value;
    };
    state.currId = persistedReferenceId(m_CurrNode);
    state.tempId = persistedReferenceId(m_TempNode);
    state.decks.reserve(m_Decks.size());
    for (const DeckState& deck : m_Decks) {
        if (deck.lead.example != &m_CorrectExample) {
            throw std::logic_error("Cannot save a deck from an unknown sandbox");
        }
        SandboxDeckState persistedDeck{
            .leadId = deck.lead.id.value,
        };
        for (const DeckMember& member : deck.members) {
            persistedDeck.members.push_back(
                {
                    .id = member.id.value,
                    .originalX = member.originalX,
                    .originalY = member.originalY,
                });
        }
        state.decks.push_back(std::move(persistedDeck));
    }
    return state;
}

int Application::run() {
    float lastTime = static_cast<float>(glfwGetTime());

    while (!m_Window->shouldClose()) {
        float currentTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        m_Window->pollEvents();
        processInput();
        update(deltaTime);
        render();
    }

    return 0;
}

} // namespace game::core
