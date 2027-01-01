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

#include "core/CodeLog.hpp"
#include "core/HintDrawerState.hpp"
#include "core/ScreenState.hpp"
#include "core/ShaderProgram.hpp"
#include "core/SandboxState.hpp"
#include "core/TextRenderer.hpp"
#include "core/Theme.hpp"
#include "core/TextureRenderer.hpp"
#include "core/Window.hpp"
#include "model/SinglyLinkedList.hpp"
#include "render/CardHitTest.hpp"
#include "render/NodeLayout.hpp"
#include "view/NodeViewState.hpp"
#include <glm/vec2.hpp>
#include <memory>
#include <array>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace game::core {

class SplashScreen;

class Application {
public:
    explicit Application(SplashScreen* splash = nullptr);
    ~Application();

    int run();

private:
    using Color = render::Color;

    enum class HeldTool {
        None,
        Tape,
        Scissors,
        Key,
        Paperclip,
    };

    enum class AdvanceFeedback {
        None,
        Activated,
        Error,
    };

    enum class ClampTarget {
        Curr,
        Temp,
    };

    struct ListExample {
        model::SinglyLinkedList<std::string> list;
        std::vector<view::NodeViewState> nodes;
    };

    struct NodeReference {
        ListExample* example;
        model::NodeId id;
    };

    struct DraggedNode {
        model::NodeId id;
        float initialX;
        float initialY;
    };

    struct DragState {
        NodeReference node;
        float offsetX;
        float offsetY;
        float initialX;
        float initialY;
        bool startedInCurr = false;
        bool startedInTemp = false;
        std::vector<DraggedNode> downstreamNodes;
    };

    struct TapeDragState {
        NodeReference source;
        float pressX;
        float pressY;
        bool isDragging = false;
    };

    struct DeckMember {
        model::NodeId id;
        float originalX;
        float originalY;
    };

    struct DeckState {
        NodeReference lead;
        std::vector<DeckMember> members;
    };

    struct NodeMoveAnimation {
        NodeReference node;
        float startX = 0.0f;
        float startY = 0.0f;
        float targetX = 0.0f;
        float targetY = 0.0f;
        float progress = 0.0f;
    };

    void processInput();
    void update(float deltaTime);
    void render();
    void renderIntroScreen() const;
    void renderSandboxScreen() const;
    void updateInteraction();
    void updateIntroInteraction();
    void updateSandboxInteraction();
    void updateHoveredNode();
    void createRectangleRenderer();
    [[nodiscard]] static render::Rectangle introCardRect(std::size_t index);
    [[nodiscard]] std::optional<IntroOption> introOptionAt(float x, float y) const;
    void enterSandbox();
    void returnToIntro();
    void drawWorkbench() const;
    void drawToolbox() const;
    void drawAdvanceTool(
        const render::Rectangle& slot,
        const char* clampLabel,
        AdvanceFeedback feedback) const;
    void drawClampSlot(const render::Rectangle& slot, bool isOccupied) const;
    void drawDashedNodeSilhouette(
        const render::NodeLayout& layout,
        const Color& color) const;
    void drawTemplateScroll() const;
    void drawRubbishBin() const;
    void drawHintDrawer() const;
    void drawCodeDrawer() const;
    void drawClamp(
        float centerX,
        const char* label,
        const std::optional<NodeReference>& attachedNode) const;
    void drawHeldTool() const;
    void drawTapePreview() const;
    void triggerAdvance(ClampTarget target);
    void pushNodeUpstreamFromClamp(
        const NodeReference& previousNode,
        const NodeReference& nextNode,
        ClampTarget target);
    [[nodiscard]] std::optional<NodeReference> findUpstreamPredecessor(
        const NodeReference& node,
        model::NodeId excludedId) const;
    void finishNodeAnimations();
    void enqueueNodeAnimation(
        const NodeReference& node,
        float startX,
        float startY,
        float targetX,
        float targetY);
    void raiseInDrawOrder(const NodeReference& node);
    void drawNodeCard(const ListExample& example, const view::NodeViewState& node) const;
    void drawNodeText(const ListExample& example, const view::NodeViewState& node) const;
    void drawExampleConnections(const ListExample& example) const;
    void drawListPointers(const ListExample& example) const;
    void drawHeadIndicator(const ListExample& example) const;
    void drawNullEndpoints(const ListExample& example) const;
    void drawDirectionalPointer(
        float sourceX,
        float sourceY,
        float destinationX,
        float destinationY,
        const Color& accentColor,
        const Color& glowColor = {0.0f, 0.0f, 0.0f, 0.0f},
        bool showCutGuide = false) const;
    void drawNullEndpoint(const view::NodeViewState& node) const;
    void drawCircle(float centerX, float centerY, float radius, const Color& color) const;
    void drawWoodPanel(
        const render::Rectangle& rectangle,
        const Color& baseColor,
        float grainStrength,
        float plankCount,
        float seed,
        float cornerRadius,
        float bevelWidth,
        float innerShadow,
        float dropShadow,
        bool verticalGrain = false) const;
    void drawRectangle(const render::Rectangle& rectangle, const Color& color) const;
    void enableCanvasScissor(const render::Rectangle& rectangle) const;
    void recordCode(std::string line, CodeEntryKind kind = CodeEntryKind::Statement);
    [[nodiscard]] std::string pointerExpressionForNode(
        const NodeReference& node,
        bool allowCurr,
        bool allowTemp) const;
    [[nodiscard]] std::string formatPointerWatch() const;
    [[nodiscard]] render::Rectangle codeDrawerFaceRect() const;
    [[nodiscard]] render::Rectangle codeDrawerBoundsRect() const;
    [[nodiscard]] bool isPointBlockedByOpenCodeDrawer(float x, float y) const;
    [[nodiscard]] bool isCodeDrawerFaceHovered() const;
    [[nodiscard]] render::Rectangle hintDrawerFaceRect() const;
    [[nodiscard]] render::Rectangle hintDrawerBoundsRect() const;
    [[nodiscard]] bool isPointBlockedByOpenHintDrawer(float x, float y) const;
    [[nodiscard]] bool isPointBlockedByOpenDrawer(float x, float y) const;
    [[nodiscard]] bool isHintDrawerFaceHovered() const;
    void bringToFront(const NodeReference& node);
    void attachDraggedNodeToClamp(
        std::optional<NodeReference>& attachedNode,
        const render::Rectangle& slot);
    void deleteNode(const NodeReference& node);
    void spawnNodeAtClamp(ClampTarget target);
    void toggleDeck(const NodeReference& lead);
    void expandDeck(std::size_t index);
    void expandDeckContaining(const NodeReference& node);
    void applyDeckLayout(const DeckState& deck);
    void updateDeckOriginalPositions(const DragState& dragState);
    [[nodiscard]] render::Rectangle randomClampEjectionPosition(
        const render::Rectangle& slot);
    [[nodiscard]] std::optional<HeldTool> toolAt(float x, float y) const;
    [[nodiscard]] std::optional<ClampTarget> advanceToolAt(float x, float y) const;
    [[nodiscard]] std::optional<ClampTarget> emptyClampSlotAt(float x, float y) const;
    [[nodiscard]] bool isInitButtonAt(float x, float y) const;
    [[nodiscard]] bool isInitButtonHovered() const;
    [[nodiscard]] bool isMenuButtonAt(float x, float y) const;
    [[nodiscard]] bool isMenuButtonHovered() const;
    [[nodiscard]] bool isRubbishBinDropTarget() const;
    [[nodiscard]] bool isKeyTargetHovered() const;
    [[nodiscard]] std::optional<NodeReference> findScissorsTarget(float x, float y) const;
    [[nodiscard]] std::optional<NodeReference> findTapeOutput(float x, float y) const;
    [[nodiscard]] std::optional<NodeReference> findTapeTarget(float x, float y) const;
    [[nodiscard]] bool isExternallyReferenced(const NodeReference& node) const;
    [[nodiscard]] bool isNodeClamped(const NodeReference& node) const;
    [[nodiscard]] std::optional<std::size_t> deckIndexForLead(const NodeReference& node) const;
    [[nodiscard]] std::optional<std::size_t> deckIndexContaining(const NodeReference& node) const;
    [[nodiscard]] bool isDeckMember(const NodeReference& node) const;
    [[nodiscard]] bool isScissorsTarget(const ListExample& example, model::NodeId id) const;
    [[nodiscard]] bool isTapeSource(const ListExample& example, model::NodeId id) const;
    [[nodiscard]] bool isTapeTarget(const ListExample& example, model::NodeId id) const;
    void updateHoveredScissorsTarget();
    void updateHoveredTapeSource();
    void updateHoveredTapeTarget();
    void loadSandbox(const std::filesystem::path& path);
    void resetSandbox();
    void saveSandbox() const;
    void applySandboxState(const SandboxState& state);
    [[nodiscard]] SandboxState sandboxState() const;
    [[nodiscard]] std::optional<NodeReference> findTopmostCard(float x, float y) const;
    [[nodiscard]] bool isNodeHovered(const ListExample& example, model::NodeId id) const;
    [[nodiscard]] bool isNodeSelected(const ListExample& example, model::NodeId id) const;
    [[nodiscard]] bool isNodeDragged(const ListExample& example, model::NodeId id) const;
    [[nodiscard]] static render::NodeLayout layoutFor(const view::NodeViewState& node);
    [[nodiscard]] view::NodeViewState& findNodeVisual(
        std::vector<view::NodeViewState>& nodes,
        model::NodeId id);
    [[nodiscard]] const view::NodeViewState& findNodeVisual(
        const std::vector<view::NodeViewState>& nodes,
        model::NodeId id) const;

    std::unique_ptr<Theme> m_Theme;
    std::unique_ptr<Window> m_Window;
    std::unique_ptr<ShaderProgram> m_ColorShader;
    std::unique_ptr<ShaderProgram> m_NodeCardShader;
    std::unique_ptr<ShaderProgram> m_WoodShader;
    std::unique_ptr<ShaderProgram> m_RubbishBinShader;
    std::unique_ptr<ShaderProgram> m_ScrollShader;
    std::unique_ptr<ShaderProgram> m_TapePointerShader;
    std::unique_ptr<ShaderProgram> m_JigsawPieceShader;
    std::unique_ptr<TextRenderer> m_RobotoMonoValueTextRenderer;
    std::unique_ptr<TextRenderer> m_RobotoMonoPointerTextRenderer;
    std::unique_ptr<TextRenderer> m_RobotoRegularTextRenderer;
    std::unique_ptr<TextRenderer> m_TitleTextRenderer;
    std::unique_ptr<TextureRenderer> m_TapeInactiveTexture;
    std::unique_ptr<TextureRenderer> m_TapeActiveTexture;
    std::unique_ptr<TextureRenderer> m_ScissorsInactiveTexture;
    std::unique_ptr<TextureRenderer> m_ScissorsActiveTexture;
    std::unique_ptr<TextureRenderer> m_KeyInactiveTexture;
    std::unique_ptr<TextureRenderer> m_KeyActiveTexture;
    std::unique_ptr<TextureRenderer> m_PaperclipInactiveTexture;
    std::unique_ptr<TextureRenderer> m_PaperclipActiveTexture;
    ListExample m_CorrectExample;
    std::vector<NodeReference> m_DrawOrder;
    std::optional<NodeReference> m_HoveredNode;
    std::optional<NodeReference> m_SelectedNode;
    std::optional<NodeReference> m_CurrNode;
    std::optional<NodeReference> m_TempNode;
    std::optional<DragState> m_DragState;
    std::optional<NodeReference> m_HoveredScissorsTarget;
    std::optional<TapeDragState> m_TapeDrag;
    std::optional<NodeReference> m_HoveredTapeSource;
    std::optional<NodeReference> m_HoveredTapeTarget;
    std::vector<DeckState> m_Decks;
    std::vector<NodeMoveAnimation> m_NodeAnimations;
    std::unordered_map<model::NodeId, glm::vec2, model::NodeIdHash> m_PreClampPositions;
    HeldTool m_HeldTool = HeldTool::None;
    AdvanceFeedback m_CurrAdvanceFeedback = AdvanceFeedback::None;
    AdvanceFeedback m_TempAdvanceFeedback = AdvanceFeedback::None;
    float m_CurrAdvanceFeedbackRemaining = 0.0f;
    float m_TempAdvanceFeedbackRemaining = 0.0f;
    bool m_CodeDrawerOpen = false;
    float m_CodeDrawerOpenAmount = 0.0f;
    CodeLog m_CodeLog;
    HintDrawerState m_HintDrawer;
    float m_HintDrawerOpenAmount = 0.0f;
    float m_HintLockedFeedbackRemaining = 0.0f;
    float m_RubbishBinOpenAmount = 0.0f;
    ScreenController m_ScreenController;
    std::array<float, 3> m_IntroCardHoverAmounts{0.0f, 0.0f, 0.0f};
    float m_IntroStatusRemaining = 0.0f;
    unsigned int m_IntroPuzzleSeed = 0u;
    std::mt19937 m_RandomEngine{std::random_device{}()};
    unsigned int m_RectangleVertexArray = 0;
    unsigned int m_RectangleVertexBuffer = 0;
    unsigned int m_NodeCardVertexArray = 0;
    unsigned int m_NodeCardVertexBuffer = 0;
};

} // namespace game::core
