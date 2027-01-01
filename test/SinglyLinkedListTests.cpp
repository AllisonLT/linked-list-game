#include "core/CodeLog.hpp"
#include "core/HintDrawerState.hpp"
#include "core/SandboxState.hpp"
#include "core/ScreenState.hpp"
#include "core/Theme.hpp"
#include "render/CardHitTest.hpp"
#include "render/PointerHitTest.hpp"
#include "model/SinglyLinkedList.hpp"
#include "render/NodeLayout.hpp"
#include "view/NodeViewState.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Test failed: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testCreateAndConnectNodes() {
    game::model::SinglyLinkedList<int> list;
    const auto first = list.emplaceNode(10);
    const auto second = list.emplaceNode(20);

    list.setHead(first);
    list.setNext(first, second);

    require(list.size() == 2, "two nodes are stored");
    require(list.head() == first, "head points to the first node");
    require(list.node(first).value == 10, "first node preserves its value");
    require(list.node(first).next == second, "first node points to second node");
    require(list.isConsistent(), "connected list is consistent");
}

void testNullLinksAndDeletion() {
    game::model::SinglyLinkedList<int> list;
    const auto first = list.emplaceNode(10);
    const auto second = list.emplaceNode(20);

    list.setHead(first);
    list.setNext(first, second);
    list.setNext(first, std::nullopt);

    require(!list.node(first).next, "links can be cleared explicitly");

    list.setNext(first, second);
    list.eraseNode(second);

    require(!list.node(first).next, "incoming links are cleared when a node is deleted");
    require(list.head() == first, "unrelated head is retained");
    require(list.isConsistent(), "deletion cannot leave dangling IDs");

    list.eraseNode(first);
    require(!list.head(), "deleting the head clears the head");
    require(list.empty(), "all nodes are deleted");
}

void testRejectsUnknownNodes() {
    game::model::SinglyLinkedList<int> list;
    const auto first = list.emplaceNode(10);

    bool rejectedDestination = false;
    try {
        list.setNext(first, game::model::NodeId{999});
    } catch (const std::out_of_range&) {
        rejectedDestination = true;
    }

    bool rejectedSource = false;
    try {
        list.setNext(game::model::NodeId{999}, first);
    } catch (const std::out_of_range&) {
        rejectedSource = true;
    }

    require(rejectedDestination, "links to unknown destination nodes are rejected");
    require(rejectedSource, "links from unknown source nodes are rejected");
    require(list.isConsistent(), "failed edits leave the list consistent");
}

void testSupportsUnicodePayloads() {
    game::model::SinglyLinkedList<std::u32string> list;
    const auto node = list.emplaceNode(U"\U0001F680");

    require(list.node(node).value == U"\U0001F680", "generic node values preserve Unicode data");
}

void testThreeNodeExample() {
    game::model::SinglyLinkedList<std::string> list;
    const auto nodeA = list.emplaceNode("A");
    const auto nodeB = list.emplaceNode("B");
    const auto nodeC = list.emplaceNode("C");

    list.setHead(nodeA);
    list.setNext(nodeA, nodeB);
    list.setNext(nodeB, nodeC);

    require(list.head() == nodeA, "head points to node A");
    require(list.node(nodeA).next == nodeB, "node A points to node B");
    require(list.node(nodeB).next == nodeC, "node B points to node C");
    require(!list.node(nodeC).next, "node C has a null endpoint");
    require(list.isConsistent(), "three-node example is consistent");
}

void testRewireExistingLink() {
    game::model::SinglyLinkedList<int> list;
    const auto nodeA = list.emplaceNode(1);
    const auto nodeB = list.emplaceNode(2);
    const auto nodeC = list.emplaceNode(3);

    list.setNext(nodeA, nodeB);
    list.setNext(nodeB, nodeC);
    list.setNext(nodeA, nodeC);

    require(list.node(nodeA).next == nodeC, "a tape action can replace an existing next link");
    require(list.node(nodeB).next == nodeC, "rewiring a source preserves unrelated next links");
    require(list.isConsistent(), "rewiring retains a structurally consistent list");
}

void testDisconnectedThreeNodeExample() {
    game::model::SinglyLinkedList<std::string> list;
    const auto nodeA = list.emplaceNode("A");
    const auto nodeB = list.emplaceNode("B");
    const auto nodeC = list.emplaceNode("C");

    list.setHead(nodeA);
    list.setNext(nodeA, nodeB);

    require(list.head() == nodeA, "head points to node A in the incorrect example");
    require(!list.node(nodeB).next, "node B incorrectly has a null endpoint");
    require(!list.node(nodeC).next, "disconnected node C has a null endpoint");
    require(list.isConsistent(), "disconnected nodes are structurally consistent");
}

void testEnumeratesDownstreamNodes() {
    game::model::SinglyLinkedList<int> list;
    const auto nodeA = list.emplaceNode(1);
    const auto nodeB = list.emplaceNode(2);
    const auto nodeC = list.emplaceNode(3);

    list.setNext(nodeA, nodeB);
    list.setNext(nodeB, nodeC);

    require(
        list.downstreamNodeIds(nodeA) == std::vector{nodeB, nodeC},
        "an upstream node enumerates all downstream nodes in order");
    require(
        list.downstreamNodeIds(nodeB) == std::vector{nodeC},
        "dragging a middle node leaves upstream nodes unaffected");

    list.setNext(nodeC, nodeA);
    require(
        list.downstreamNodeIds(nodeA) == std::vector{nodeB, nodeC},
        "downstream traversal stops before repeating a cyclic source node");
}

void testNodeViewStateIsSeparateFromListData() {
    game::model::SinglyLinkedList<int> list;
    const auto node = list.emplaceNode(42);
    game::view::NodeViewState viewState{
        .id = node,
        .x = 100.0f,
        .y = 200.0f,
        .paletteIndex = 3,
    };

    viewState.x = 350.0f;
    viewState.y = 475.0f;

    require(list.node(viewState.id).value == 42, "moving a card does not change its node value");
    require(list.node(viewState.id).id == node, "view state retains the node identity");
    require(viewState.x == 350.0f && viewState.y == 475.0f, "view state stores card position");
    require(viewState.paletteIndex == 3, "view state retains a fixed palette assignment");
}

void testCardHitTesting() {
    const game::view::NodeViewState node{
        .id = game::model::NodeId{1},
        .x = 100.0f,
        .y = 200.0f,
    };

    require(game::render::isPointInsideCard(node, 100.0f, 200.0f), "card includes its top-left edge");
    require(
        game::render::isPointInsideCard(
            node,
            100.0f + game::render::NODE_CARD_WIDTH,
            200.0f + game::render::NODE_CARD_HEIGHT),
        "card includes its bottom-right edge");
    require(game::render::isPointInsideCard(node, 200.0f, 300.0f), "card includes interior points");
    require(!game::render::isPointInsideCard(node, 99.0f, 200.0f), "card excludes points left of its body");
    require(!game::render::isPointInsideCard(node, 100.0f, 401.0f), "card excludes points below its body");
    require(
        !game::render::isPointInsideCard(
            node,
            100.0f + game::render::NODE_CARD_WIDTH + 10.0f,
            300.0f),
        "card excludes the next pointer");
    require(
        !game::render::isPointInsideCard(node, 200.0f, 200.0f),
        "card excludes the external-reference dock");
    require(
        game::render::isPointInsideNextOutput(
            node,
            100.0f + game::render::NODE_CARD_WIDTH + 10.0f,
            300.0f),
        "next output includes the center of its full circular tab");
    require(
        game::render::isPointInsideNextOutput(
            node,
            100.0f + game::render::NODE_CARD_WIDTH + 50.0f,
            300.0f),
        "next output includes the boundary of its full circular tab");
    require(
        !game::render::isPointInsideNextOutput(
            node,
            100.0f + game::render::NODE_CARD_WIDTH + 51.0f,
            300.0f),
        "next output excludes points beyond its circular tab");
    require(
        game::render::isPointInsideNextInput(node, 200.0f, 300.0f),
        "next input includes the selectable card body");
    require(
        !game::render::isPointInsideNextInput(node, 200.0f, 200.0f),
        "next input excludes the external-reference dock");
}

void testPointerHitTesting() {
    require(
        game::render::isPointInsidePointerHitArea(
            100.0f,
            200.0f,
            300.0f,
            200.0f,
            200.0f,
            215.0f,
            20.0f),
        "pointer hit area includes points near its shaft");
    require(
        !game::render::isPointInsidePointerHitArea(
            100.0f,
            200.0f,
            300.0f,
            200.0f,
            200.0f,
            221.0f,
            20.0f),
        "pointer hit area excludes points beyond its radius");
    require(
        game::render::isPointInsidePointerHitArea(
            100.0f,
            200.0f,
            100.0f,
            200.0f,
            112.0f,
            205.0f,
            20.0f),
        "zero-length pointers use a circular hit area");
}

void testDefinesNodeLayout() {
    const auto layout = game::render::makeNodeLayout(100.0f, 200.0f);

    require(layout.card.width == layout.card.height, "node body is square");
    require(
        layout.value.x > layout.card.x && layout.value.y > layout.card.y &&
            layout.value.x + layout.value.width < layout.card.x + layout.card.width &&
            layout.value.y + layout.value.height < layout.card.y + layout.card.height,
        "value region is contained within the card");
    require(
        layout.nextLabel.x > layout.card.x && layout.nextLabel.y > layout.card.y &&
            layout.nextLabel.y + layout.nextLabel.height < layout.card.y + layout.card.height,
        "next label region is contained within the card");
    require(
        layout.referenceDock.centerX == layout.card.x + layout.card.width / 2.0f &&
            layout.referenceDock.centerY > layout.card.y &&
            layout.referenceDock.centerY - layout.referenceDock.radius < layout.card.y &&
            layout.referenceDock.radius > 0.0f,
        "reference dock is a more-than-semicircular top concavity");
    require(
        layout.outputSocket.centerX > layout.card.x + layout.card.width &&
            layout.outputSocket.centerX - layout.outputSocket.radius < layout.card.x + layout.card.width &&
            layout.outputSocket.centerY > layout.card.y &&
            layout.outputSocket.centerY < layout.card.y + layout.card.height,
        "output socket protrudes from the card edge");
}

void testClampsCardCenterToCanvas() {
    const auto clamped = game::render::clampCardToCanvas(
        -500.0f,
        2000.0f,
        1920.0f,
        1080.0f);

    require(
        clamped.x == -game::render::NODE_CARD_WIDTH / 2.0f &&
            clamped.y == 1080.0f - (game::render::NODE_CARD_HEIGHT / 2.0f),
        "card center remains within canvas when dragged beyond an edge");
    require(
        clamped.x + (clamped.width / 2.0f) == 0.0f &&
            clamped.y + (clamped.height / 2.0f) == 1080.0f,
        "clamped card center lies on the canvas boundary");
}

void testLoadsThemeFromJson() {
    const game::core::Theme theme =
        game::core::Theme::loadFromFile("assets/themes/test/colors.json");

    require(
        theme.canvas.background.red == 0.68f &&
            theme.canvas.background.green == 0.85f &&
            theme.canvas.background.blue == 0.95f,
        "theme loads canvas background color");
    require(
        theme.nodeCard.defaultFill.red == 0.07f &&
            theme.nodeCard.defaultFill.green == 0.10f &&
            theme.nodeCard.defaultFill.blue == 0.15f,
        "theme loads node card color");
    require(theme.nodeCard.palette.size() == 4, "theme loads all four node palette colors");
    require(
        theme.nodeCard.palette.at(2).red == 0.75f &&
            theme.nodeCard.palette.at(2).green == 0.52f &&
            theme.nodeCard.palette.at(2).blue == 0.99f,
        "theme preserves palette color order");
    require(
        theme.workbench.clamp.dropPreview.blue == 0.95f,
        "theme loads the clamp drop preview color");
    require(
        theme.workbench.drawers.codeActiveLine.blue == 0.47f,
        "theme loads code drawer panel colors");
}

void testCodeLogAutoScrollsAndClears() {
    game::core::CodeLog log;
    require(log.empty() && log.scrollOffset() == 0, "code log starts empty at top");

    for (int index = 1; index <= 9; ++index) {
        log.push("curr = curr->next; // step " + std::to_string(index), game::core::CodeEntryKind::Statement, 6);
    }
    require(log.size() == 9, "code log retains pushed statements");
    require(log.scrollOffset() == 3, "code log auto-scrolls to keep newest line visible");

    log.scrollBy(-2, 6);
    require(log.scrollOffset() == 1, "code log scrolls upward within bounds");
    log.scrollBy(-10, 6);
    require(log.scrollOffset() == 0, "code log clamps scroll offset at top");
    log.scrollBy(20, 6);
    require(log.scrollOffset() == 3, "code log clamps scroll offset at bottom");

    log.push("// [STOP] curr->next is nullptr", game::core::CodeEntryKind::Error, 6);
    require(
        log.entries().back().kind == game::core::CodeEntryKind::Error &&
            log.scrollOffset() == 4,
        "code log preserves entry kind and scrolls to latest entry");

    log.clear();
    require(log.empty() && log.scrollOffset() == 0, "clearing code log resets entries and scroll");
}

void testPersistsSandboxState() {
    const game::core::SandboxState initializer =
        game::core::SandboxStateStore::load("assets/sandbox/initial.json");
    require(initializer.nodes.size() == 3, "initializer contains three sample nodes");
    require(initializer.decks.empty(), "initializer starts with no collapsed decks");
    require(
        initializer.headId == 1 &&
            initializer.nodes.at(0).value == "A" &&
            initializer.nodes.at(0).nextId == 2 &&
            initializer.nodes.at(1).value == "B" &&
            initializer.nodes.at(1).nextId == 3 &&
            initializer.nodes.at(2).value == "C" &&
            !initializer.nodes.at(2).nextId,
        "initializer defines the A to B to C sample");

    const std::filesystem::path savePath =
        std::filesystem::temp_directory_path() /
        ("linked-list-game-sandbox-" +
         std::to_string(
             std::chrono::steady_clock::now().time_since_epoch().count()) +
         ".json");
    const game::core::SandboxState expected{
        .nodes = {
            {
                .id = 4,
                .value = "X",
                .nextId = 9,
                .x = 120.0f,
                .y = 340.0f,
                .paletteIndex = 2,
            },
            {
                .id = 9,
                .value = "Y",
                .nextId = std::nullopt,
                .x = 560.0f,
                .y = 780.0f,
                .paletteIndex = 1,
            },
        },
        .decks = {
            {
                .leadId = 4,
                .members = {
                    {
                        .id = 9,
                        .originalX = 560.0f,
                        .originalY = 780.0f,
                    },
                },
            },
        },
        .headId = 4,
        .currId = 9,
        .tempId = 4,
    };
    game::core::SandboxStateStore::save(savePath, expected);
    const game::core::SandboxState loaded = game::core::SandboxStateStore::load(savePath);
    std::filesystem::remove(savePath);

    require(
        loaded.headId == expected.headId &&
            loaded.currId == expected.currId &&
            loaded.tempId == expected.tempId,
        "sandbox persistence retains head and clamp references");
    require(
        loaded.nodes.size() == expected.nodes.size() &&
            loaded.nodes.at(0).id == expected.nodes.at(0).id &&
            loaded.nodes.at(0).nextId == expected.nodes.at(0).nextId &&
            loaded.nodes.at(0).x == expected.nodes.at(0).x &&
            loaded.nodes.at(0).y == expected.nodes.at(0).y &&
            loaded.nodes.at(0).paletteIndex == expected.nodes.at(0).paletteIndex &&
            loaded.nodes.at(1).id == expected.nodes.at(1).id &&
            loaded.nodes.at(1).value == expected.nodes.at(1).value &&
            !loaded.nodes.at(1).nextId,
        "sandbox persistence retains node model and view state");
    require(
        loaded.decks.size() == 1 &&
            loaded.decks.at(0).leadId == 4 &&
            loaded.decks.at(0).members.size() == 1 &&
            loaded.decks.at(0).members.at(0).id == 9 &&
            loaded.decks.at(0).members.at(0).originalX == 560.0f &&
            loaded.decks.at(0).members.at(0).originalY == 780.0f,
        "sandbox persistence retains deck state");
}

void testHintDrawerKeyInteractionAndPagination() {
    game::core::HintDrawerState drawer;
    require(drawer.locked() && !drawer.open(), "hint drawer starts locked and closed");
    require(drawer.hintCount() >= 3, "hint drawer provides placeholder hints");
    require(drawer.currentIndex() == 0 && !drawer.hasPrevious() && drawer.hasNext(),
        "hint drawer starts on the first placeholder hint");

    require(
        drawer.interactWithoutKey() == game::core::HintDrawerAction::LockedBlocked,
        "clicking a closed hint drawer without the key is blocked");
    require(drawer.locked() && !drawer.open(), "blocked click leaves hint drawer closed and locked");

    require(
        drawer.interactWithKey() == game::core::HintDrawerAction::Opened,
        "using the key on a closed hint drawer opens it");
    require(!drawer.locked() && drawer.open(), "hint drawer is open after key use");

    require(drawer.nextHint() && drawer.currentIndex() == 1, "nextHint advances to second hint");
    require(drawer.hasPrevious(), "second hint allows navigating backward");
    require(drawer.nextHint() && drawer.currentIndex() == 2, "nextHint advances to third hint");
    require(!drawer.nextHint() && drawer.currentIndex() == 2, "nextHint clamps at last hint");
    require(drawer.previousHint() && drawer.currentIndex() == 1, "previousHint steps backward");

    require(
        drawer.interactWithoutKey() == game::core::HintDrawerAction::Closed,
        "clicking an open hint drawer without the key closes it");
    require(drawer.locked() && !drawer.open(), "closing re-locks the hint drawer");
    require(
        drawer.interactWithoutKey() == game::core::HintDrawerAction::LockedBlocked,
        "re-opening the hint drawer without the key is blocked again");
    require(drawer.locked() && !drawer.open(), "hint drawer stays closed without a key");

    require(
        drawer.interactWithKey() == game::core::HintDrawerAction::Opened,
        "using the key opens the hint drawer again");
    require(
        drawer.interactWithKey() == game::core::HintDrawerAction::Closed,
        "using the key on an open hint drawer closes it");
    require(drawer.locked() && !drawer.open(), "hint drawer is closed and locked again");

    drawer.interactWithKey();
    drawer.nextHint();
    drawer.reset();
    require(
        drawer.locked() && !drawer.open() && drawer.currentIndex() == 0,
        "reset closes the hint drawer and returns to the first hint");
}

void testIntroScreenStateAndNavigation() {
    require(game::core::INTRO_OPTIONS.size() == 3, "intro screen lists three options");
    require(
        game::core::INTRO_OPTIONS[0].id == game::core::IntroOption::Tutorial &&
            game::core::INTRO_OPTIONS[0].title == "Tutorial" &&
            game::core::INTRO_OPTIONS[1].id == game::core::IntroOption::Levels &&
            game::core::INTRO_OPTIONS[1].title == "Levels" &&
            game::core::INTRO_OPTIONS[2].id == game::core::IntroOption::Sandbox &&
            game::core::INTRO_OPTIONS[2].title == "Sandbox",
        "intro options appear from left to right as Tutorial, Levels, Sandbox");

    game::core::ScreenController controller;
    require(
        controller.currentScreen() == game::core::AppScreen::Intro,
        "application starts on the intro screen");
    require(controller.statusMessage().empty(), "intro screen starts without a status message");

    require(
        !controller.selectIntroOption(game::core::IntroOption::Tutorial),
        "selecting Tutorial stays on intro screen until implemented");
    require(
        controller.currentScreen() == game::core::AppScreen::Intro &&
            controller.statusMessage() == "Coming so0O0on... Try the sandbox!",
        "selecting Tutorial sets the coming-soon notification");

    require(
        !controller.selectIntroOption(game::core::IntroOption::Levels),
        "selecting Levels stays on intro screen until implemented");
    require(
        controller.currentScreen() == game::core::AppScreen::Intro &&
            controller.statusMessage() == "Coming so0O0on... Try the sandbox!",
        "selecting Levels sets the coming-soon notification");

    require(
        controller.selectIntroOption(game::core::IntroOption::Sandbox),
        "selecting Sandbox transitions to the sandbox game");
    require(
        controller.currentScreen() == game::core::AppScreen::Sandbox &&
            controller.statusMessage().empty(),
        "entering Sandbox clears any intro status message");

    controller.returnToIntro();
    require(
        controller.currentScreen() == game::core::AppScreen::Intro,
        "returning to menu restores the intro screen");
}

} // namespace

int main() {
    testCreateAndConnectNodes();
    testNullLinksAndDeletion();
    testRejectsUnknownNodes();
    testSupportsUnicodePayloads();
    testThreeNodeExample();
    testRewireExistingLink();
    testDisconnectedThreeNodeExample();
    testEnumeratesDownstreamNodes();
    testNodeViewStateIsSeparateFromListData();
    testCardHitTesting();
    testPointerHitTesting();
    testDefinesNodeLayout();
    testClampsCardCenterToCanvas();
    testLoadsThemeFromJson();
    testCodeLogAutoScrollsAndClears();
    testPersistsSandboxState();
    testHintDrawerKeyInteractionAndPagination();
    testIntroScreenStateAndNavigation();
}
