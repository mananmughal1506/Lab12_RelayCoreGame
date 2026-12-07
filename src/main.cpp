#include <cmath>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "generator.hpp"
#include "raylib.h"
#include "simulation.hpp"

using namespace relay;

namespace {

// ---------------------------------------------------------------- layout and theme

constexpr int screenWidth = 1280;
constexpr int screenHeight = 760;

const Rectangle boardCard{24, 80, 640, 656};
constexpr float boardLeft = 76.0f;
constexpr float boardTop = 140.0f;
constexpr float boardArea = 556.0f;
constexpr float tileGap = 4.0f;

const Rectangle missionCard{688, 80, 568, 150};
const Rectangle ordersCard{688, 242, 568, 220};
const Rectangle playbackCard{688, 474, 568, 86};
const Rectangle eventsCard{688, 572, 568, 164};
const Rectangle runButton{708, 512, 96, 34};
const Rectangle pauseButton{812, 512, 96, 34};
const Rectangle stepButton{916, 512, 96, 34};
const Rectangle resetButton{1020, 512, 96, 34};
const Rectangle demoButton{1124, 512, 112, 34};

constexpr float secondsPerTick = 0.5f;
const Rectangle waitButton{708, 412, 110, 36};
const Rectangle clearButton{828, 412, 130, 36};

const Rectangle fixedButton{760, 21, 120, 38};
const Rectangle seedField{892, 21, 150, 38};
const Rectangle generateButton{1054, 21, 202, 38};

const Color bgColor{15, 17, 23, 255};
const Color cardColor{26, 29, 38, 255};
const Color cardBorder{44, 48, 61, 255};
const Color textColor{231, 234, 240, 255};
const Color mutedColor{139, 147, 167, 255};
const Color accentColor{94, 129, 244, 255};
const Color floorColor{50, 55, 70, 255};
const Color wallColor{21, 23, 30, 255};
const Color plateColor{242, 193, 78, 255};
const Color switchColor{167, 123, 240, 255};
const Color gateClosedColor{232, 86, 86, 255};
const Color gateOpenColor{88, 204, 130, 255};
const Color coreColor{255, 153, 51, 255};
const Color exitColor{72, 187, 120, 255};
const Color parkingColor{86, 156, 230, 255};
const Color robotColors[3] = {{79, 140, 255, 255}, {178, 120, 255, 255}, {255, 107, 87, 255}};
const Color cartColor{196, 140, 90, 255};

// ---------------------------------------------------------------- text

Font regularFont;
Font boldFont;

// Segoe UI ships with Windows; fall back to raylib's built-in font elsewhere.
Font loadFontOr(const char* path, int size) {
    if (FileExists(path)) {
        Font font = LoadFontEx(path, size, nullptr, 0);
        if (font.texture.id != 0) {
            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
            return font;
        }
    }
    return GetFontDefault();
}

void loadFonts() {
    regularFont = loadFontOr("C:/Windows/Fonts/segoeui.ttf", 64);
    boldFont = loadFontOr("C:/Windows/Fonts/seguisb.ttf", 64);
}

void unloadFonts() {
    if (regularFont.texture.id != GetFontDefault().texture.id) UnloadFont(regularFont);
    if (boldFont.texture.id != GetFontDefault().texture.id) UnloadFont(boldFont);
}

float textWidth(const std::string& text, float size, bool bold = false) {
    return MeasureTextEx(bold ? boldFont : regularFont, text.c_str(), size, 0).x;
}

void drawText(const std::string& text, float x, float y, float size, Color color, bool bold = false) {
    DrawTextEx(bold ? boldFont : regularFont, text.c_str(), {x, y}, size, 0, color);
}

void drawTextCentered(const std::string& text, Vector2 center, float size, Color color, bool bold = false) {
    drawText(text, center.x - textWidth(text, size, bold) / 2, center.y - size / 2, size, color, bold);
}

// ---------------------------------------------------------------- widgets

Color withAlpha(Color color, float alpha) {
    color.a = static_cast<unsigned char>(alpha * 255);
    return color;
}

void roundedRect(Rectangle r, float radius, Color color) {
    const float shorter = r.width < r.height ? r.width : r.height;
    DrawRectangleRounded(r, shorter > 0 ? 2 * radius / shorter : 0, 8, color);
}

void roundedOutline(Rectangle r, float radius, float thickness, Color color) {
    const float shorter = r.width < r.height ? r.width : r.height;
    DrawRectangleRoundedLinesEx(r, shorter > 0 ? 2 * radius / shorter : 0, 8, thickness, color);
}

void drawCard(Rectangle r, const std::string& title) {
    roundedRect(r, 14, cardColor);
    roundedOutline(r, 14, 1, cardBorder);
    drawText(title, r.x + 20, r.y + 14, 14, mutedColor, true);
}

bool hovered(Rectangle r) {
    return CheckCollisionPointRec(GetMousePosition(), r);
}

bool clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered(r);
}

void drawButton(Rectangle r, const std::string& label, bool primary = false, bool enabled = true) {
    Color fill = primary ? accentColor : Color{40, 44, 57, 255};
    if (!enabled) fill = Color{33, 36, 46, 255};
    else if (hovered(r)) fill = primary ? Color{118, 148, 250, 255} : Color{52, 57, 73, 255};
    roundedRect(r, 9, fill);
    if (!primary) roundedOutline(r, 9, 1, enabled ? Color{62, 67, 84, 255} : cardBorder);
    drawTextCentered(label, {r.x + r.width / 2, r.y + r.height / 2}, 17, enabled ? textColor : Color{90, 96, 112, 255},
                     true);
}

// A small pill with a coloured dot; returns its width so pills can be laid out in a row.
float drawChip(float x, float y, const std::string& label, Color dot) {
    const float width = textWidth(label, 14, true) + 34;
    roundedRect({x, y, width, 26}, 13, Color{36, 40, 52, 255});
    DrawCircleV({x + 14, y + 13}, 5, dot);
    drawText(label, x + 25, y + 5, 14, textColor, true);
    return width;
}

// ---------------------------------------------------------------- app state

// One loaded map: its fixed board, the player's editable plans, and the shared
// simulation that holds the moving state. The planner keeps a pointer to the
// board, so a Mission is never copied or moved (it lives behind a unique_ptr).
struct Mission {
    explicit Mission(const Level& level) : board(level), planner(board), sim(level) {}
    Board board;
    Planner planner;
    Simulation sim;
};

enum class Mode { Planning, Running, Paused, Finished };

struct App {
    std::unique_ptr<Mission> mission;
    std::optional<RobotId> selected;
    Mode mode = Mode::Planning;
    float tickTimer = 0;         // running seconds not yet turned into a tick
    std::optional<Plans> replay; // winning replay of a generated map, for the demo button
    std::string mapLabel;
    std::string seedText = "2026";
    bool seedFocused = false;
    std::string message;
    bool messageIsError = false;
};

float tileSize(const Board& board) {
    const float byCols = boardArea / static_cast<float>(board.cols());
    const float byRows = boardArea / static_cast<float>(board.rows());
    return byCols < byRows ? byCols : byRows;
}

Rectangle tileRect(const Board& board, Cell cell) {
    const float size = tileSize(board);
    return {boardLeft + cell.col * size + tileGap / 2, boardTop + cell.row * size + tileGap / 2, size - tileGap,
            size - tileGap};
}

Vector2 tileCenter(const Board& board, Cell cell) {
    const Rectangle r = tileRect(board, cell);
    return {r.x + r.width / 2, r.y + r.height / 2};
}

void setMessage(App& app, const std::string& message, bool error = false) {
    app.message = message;
    app.messageIsError = error;
}

// Switching levels starts from a fresh Mission, which clears the old plans.
void loadLevel(App& app, const Level& level, const std::string& label) {
    app.mission = std::make_unique<Mission>(level);
    app.mapLabel = label;
    app.selected.reset();
    app.mode = Mode::Planning;
    app.tickTimer = 0;
    app.replay.reset();
}

void loadFixed(App& app) {
    loadLevel(app, trainingLevel(), "FIXED TRAINING MAP   5 x 5");
    setMessage(app, "Loaded the fixed training map.");
}

void generateFromSeed(App& app) {
    if (app.seedText.empty()) {
        setMessage(app, "Type a seed first.", true);
        return;
    }
    const unsigned seed = static_cast<unsigned>(std::stoul(app.seedText));
    const GenerationResult result = generateLevel(seed);
    if (result.success) {
        loadLevel(app, result.level, "GENERATED MAP   SEED " + std::to_string(seed) + "   7 x 7");
        app.replay = result.plans;
    } else {
        loadLevel(app, result.level, "FIXED TRAINING MAP   5 x 5");
    }
    setMessage(app, result.message, !result.success);
}

// ---------------------------------------------------------------- input

void handleMapControls(App& app) {
    if (clicked(fixedButton)) loadFixed(app);
    if (clicked(generateButton)) generateFromSeed(app);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) app.seedFocused = hovered(seedField);
    if (!app.seedFocused) return;
    for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
        if (key >= '0' && key <= '9' && app.seedText.size() < 9) app.seedText += static_cast<char>(key);
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !app.seedText.empty()) app.seedText.pop_back();
    if (IsKeyPressed(KEY_ENTER)) generateFromSeed(app);
}

// The tile under a point, or nothing when the point is outside the board.
std::optional<Cell> cellAt(const Board& board, Vector2 point) {
    const float size = tileSize(board);
    const Rectangle bounds{boardLeft, boardTop, size * board.cols(), size * board.rows()};
    if (!CheckCollisionPointRec(point, bounds)) return std::nullopt;
    // Subtract the board origin, divide by the tile size, round down.
    const int col = static_cast<int>(std::floor((point.x - boardLeft) / size));
    const int row = static_cast<int>(std::floor((point.y - boardTop) / size));
    const Cell cell{row, col};
    if (!board.inBounds(cell)) return std::nullopt; // guards the far edge after rounding
    return cell;
}

std::optional<RobotId> robotAt(const Simulation& sim, Cell cell) {
    for (RobotId robot : allRobots) {
        if (sim.robot(robot) == cell) return robot;
    }
    return std::nullopt;
}

Rectangle orderRow(int index) {
    return {ordersCard.x + 12, ordersCard.y + 44 + index * 40.0f, ordersCard.width - 24, 36};
}

void selectRobot(App& app, RobotId robot) {
    app.selected = robot;
    setMessage(app, robotName(robot) + " selected. Click a destination to add its route.");
}

void appendRouteTo(App& app, Cell destination) {
    Mission& mission = *app.mission;
    const RobotId robot = *app.selected;
    if (mission.planner.appendRoute(robot, destination)) {
        setMessage(app, robotName(robot) + " route extended to " + cellName(destination) + ".");
        return;
    }
    const char* why = mission.board.isWall(destination) ? " is a wall" : " cannot be reached";
    setMessage(app, cellName(destination) + why + ". Plan unchanged.", true);
}

void handlePlanning(App& app) {
    Mission& mission = *app.mission;
    if (app.mode != Mode::Planning) {
        // Plans are editable before a run and after Reset, never mid-run.
        const bool boardClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && cellAt(mission.board, GetMousePosition());
        if (boardClick || clicked(waitButton) || clicked(clearButton)) {
            setMessage(app, "Press Reset to edit the plan.", true);
        }
        return;
    }
    for (RobotId robot : allRobots) {
        if (clicked(orderRow(static_cast<int>(robot)))) selectRobot(app, robot);
    }
    if (app.selected && (clicked(waitButton) || IsKeyPressed(KEY_W))) {
        mission.planner.appendWait(*app.selected);
        setMessage(app, robotName(*app.selected) + " will wait one tick.");
    }
    if (app.selected && clicked(clearButton)) {
        mission.planner.clear(*app.selected);
        setMessage(app, robotName(*app.selected) + " plan cleared.");
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    const std::optional<Cell> cell = cellAt(mission.board, GetMousePosition());
    if (!cell) return; // clicks outside the board never pick a destination
    const std::optional<RobotId> robot = robotAt(mission.sim, *cell);
    if (robot && robot != app.selected) {
        selectRobot(app, *robot);
    } else if (app.selected) {
        // Includes the selected robot's own tile, so the Engineer can plan a return to A2.
        appendRouteTo(app, *cell);
    } else {
        setMessage(app, "Select a robot first: click E, S or R.", true);
    }
}

// ---------------------------------------------------------------- playback

// Report lines worth showing: moves, waits, blocks and the final result.
std::vector<std::string> eventLines(const TickReport& report) {
    std::vector<std::string> lines;
    std::istringstream text(formatReport(report));
    for (std::string line; std::getline(text, line);) {
        const bool idle = line.find("queue empty") != std::string::npos || line.find("frozen, stays") != std::string::npos;
        const bool summary = line.find("| Gate ") != std::string::npos;
        if (idle) continue;
        if (summary && report.outcome == Outcome::Running) continue;
        lines.push_back(line);
    }
    return lines;
}

void afterTick(App& app, const TickReport& report) {
    const Simulation& sim = app.mission->sim;
    for (const std::string& line : eventLines(report)) {
        if (line.find("blocked by") != std::string::npos) setMessage(app, line, true);
    }
    if (!sim.finished()) return;
    app.mode = Mode::Finished;
    app.tickTimer = 0;
    if (sim.outcome() == Outcome::Won) {
        setMessage(app, "Mission complete: core delivered on tick " + std::to_string(sim.tick()) + ".");
    } else {
        setMessage(app, "Mission failed: tick 12 ended without a delivery. Press Reset and edit the plan.", true);
    }
}

void beginRun(App& app) {
    app.mission->sim.start(app.mission->planner.plans()); // fresh queues from the current plans
    app.tickTimer = 0;
}

void stepOnce(App& app) {
    afterTick(app, app.mission->sim.stepTick());
}

void runPressed(App& app) {
    if (app.mode == Mode::Planning) beginRun(app);
    if (app.mode == Mode::Planning || app.mode == Mode::Paused) {
        app.mode = Mode::Running; // resuming keeps the current queues
        setMessage(app, "Running: one tick every 0.5 s.");
    }
}

void pausePressed(App& app) {
    if (app.mode != Mode::Running) return;
    app.mode = Mode::Paused;
    setMessage(app, "Paused at tick " + std::to_string(app.mission->sim.tick()) + ".");
}

void stepPressed(App& app) {
    if (app.mode != Mode::Planning && app.mode != Mode::Paused) return;
    if (app.mode == Mode::Planning) beginRun(app);
    app.mode = Mode::Paused;
    stepOnce(app);
    if (app.mode == Mode::Paused && !app.messageIsError) {
        setMessage(app, "Stepped to tick " + std::to_string(app.mission->sim.tick()) + ".");
    }
}

void resetPressed(App& app) {
    app.mission->sim.reset(); // the editable plans live in the planner and are kept
    app.mode = Mode::Planning;
    app.tickTimer = 0;
    setMessage(app, "Reset to tick 0. The plans are kept: edit them or press Run.");
}

// Fixed map: the broken plan from Task 4 (no Engineer waits). Generated map: its winning replay.
void demoPressed(App& app) {
    resetPressed(app);
    Plans plans;
    if (app.replay) {
        plans = *app.replay;
        setMessage(app, "Loaded the generated map's winning replay. Press Run.");
    } else {
        plans = trainingPlan();
        plans.engineer = {Cell{1, 1}, Cell{1, 0}};
        setMessage(app, "Loaded the broken plan: the Engineer leaves the plate too early. Press Run.");
    }
    app.mission->planner.setPlans(plans);
}

void handlePlayback(App& app) {
    if (clicked(runButton) || (IsKeyPressed(KEY_SPACE) && app.mode != Mode::Running)) {
        runPressed(app);
    } else if (clicked(pauseButton) || (IsKeyPressed(KEY_SPACE) && app.mode == Mode::Running)) {
        pausePressed(app);
    }
    if (clicked(stepButton) || IsKeyPressed(KEY_N)) stepPressed(app);
    if (clicked(resetButton) || IsKeyPressed(KEY_R)) resetPressed(app);
    if (clicked(demoButton)) demoPressed(app);

    if (app.mode != Mode::Running) return;
    // Frames and ticks are separate: accumulate frame time, advance one tick per 0.5 s.
    app.tickTimer += GetFrameTime();
    while (app.mode == Mode::Running && app.tickTimer >= secondsPerTick) {
        app.tickTimer -= secondsPerTick;
        stepOnce(app);
    }
}

// ---------------------------------------------------------------- drawing

void drawHeader(const App& app) {
    drawText("CORE RELAY", 28, 16, 30, textColor, true);
    drawText("Deliver the power core to the exit by tick 12", 30, 50, 15, mutedColor);

    drawButton(fixedButton, "Fixed map");
    roundedRect(seedField, 9, Color{20, 22, 29, 255});
    roundedOutline(seedField, 9, app.seedFocused ? 2.0f : 1.0f, app.seedFocused ? accentColor : Color{62, 67, 84, 255});
    drawText("SEED", seedField.x + 12, seedField.y + 12, 12, mutedColor, true);
    const bool caret = app.seedFocused && static_cast<int>(GetTime() * 2) % 2 == 0;
    drawText(app.seedText + (caret ? "|" : ""), seedField.x + 52, seedField.y + 8, 19, textColor);
    drawButton(generateButton, "Generate 7 x 7 map", true);
}

void drawTile(const Simulation& sim, const Board& board, Cell cell) {
    const Rectangle r = tileRect(board, cell);
    const Vector2 c = tileCenter(board, cell);
    const float s = r.width;
    const float label = s > 90 ? 13.0f : 11.0f;
    const float radius = 8;

    const Terrain terrain = board.terrainAt(cell);
    if (terrain == Terrain::Wall) {
        roundedRect(r, radius, wallColor);
        // Faint diagonal hatching keeps walls distinct from the card behind them.
        BeginScissorMode(static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.width), static_cast<int>(r.height));
        for (float d = -s; d < s; d += s / 5) {
            DrawLineEx({r.x + d, r.y + s}, {r.x + d + s, r.y}, 1.5f, Color{33, 36, 46, 255});
        }
        EndScissorMode();
        roundedOutline(r, radius, 1, Color{33, 36, 46, 255});
        return;
    }
    const Vector2 icon{c.x, c.y - s * 0.07f}; // icons sit a little high to leave room for the label
    roundedRect(r, radius, floorColor);

    switch (terrain) {
    case Terrain::Plate: {
        const Rectangle pad{icon.x - s * 0.26f, icon.y - s * 0.26f, s * 0.52f, s * 0.52f};
        roundedRect(pad, 8, withAlpha(plateColor, 0.25f));
        roundedOutline(pad, 8, 2, plateColor);
        DrawCircleV(icon, s * 0.09f, plateColor);
        drawText("PLATE", r.x + 7, r.y + s - label - 6, label, plateColor, true);
        break;
    }
    case Terrain::Switch: {
        DrawCircleV({icon.x, icon.y + s * 0.1f}, s * 0.18f, withAlpha(switchColor, 0.3f));
        DrawLineEx({icon.x, icon.y + s * 0.1f}, {icon.x + s * 0.13f, icon.y - s * 0.18f}, s * 0.06f, switchColor);
        DrawCircleV({icon.x + s * 0.13f, icon.y - s * 0.18f}, s * 0.07f, switchColor);
        drawText("SWITCH", r.x + 7, r.y + s - label - 6, label, switchColor, true);
        break;
    }
    case Terrain::Gate:
        if (sim.gateOpen()) {
            roundedRect(r, radius, withAlpha(gateOpenColor, 0.16f));
            roundedOutline({r.x + 3, r.y + 3, s - 6, s - 6}, radius, 2, gateOpenColor);
            drawText("GATE OPEN", r.x + 8, r.y + 6, label, gateOpenColor, true);
        } else {
            roundedRect(r, radius, withAlpha(gateClosedColor, 0.16f));
            for (int bar = 1; bar <= 3; ++bar) {
                const float x = r.x + s * bar / 4.0f;
                roundedRect({x - s * 0.035f, r.y + s * 0.24f, s * 0.07f, s * 0.6f}, 3, gateClosedColor);
            }
            drawText("GATE SHUT", r.x + 8, r.y + 6, label, gateClosedColor, true);
        }
        break;
    case Terrain::Core:
        if (!sim.coreCollected()) {
            const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 3);
            DrawCircleV(icon, s * (0.24f + 0.04f * pulse), withAlpha(coreColor, 0.18f));
            DrawPoly(icon, 4, s * 0.16f, 0, coreColor);
            DrawPolyLinesEx(icon, 4, s * 0.16f, 0, 2, Color{255, 214, 160, 255});
            drawText("CORE", r.x + 7, r.y + s - label - 6, label, coreColor, true);
        }
        break;
    case Terrain::Exit:
        roundedRect(r, radius, withAlpha(exitColor, 0.28f));
        roundedOutline(r, radius, 2, exitColor);
        DrawTriangle({c.x + s * 0.2f, c.y}, {c.x - s * 0.06f, c.y - s * 0.16f}, {c.x - s * 0.06f, c.y + s * 0.16f},
                     withAlpha(exitColor, 0.55f));
        drawText("EXIT", r.x + 8, r.y + 6, label, exitColor, true);
        break;
    case Terrain::Parking:
        roundedRect(r, radius, withAlpha(parkingColor, 0.22f));
        drawTextCentered("P", c, s * 0.5f, withAlpha(parkingColor, 0.35f), true);
        drawText("PARKING", r.x + 8, r.y + 6, label, parkingColor, true);
        break;
    default:
        break;
    }
}

void drawBoard(const App& app) {
    const Board& board = app.mission->board;
    const Simulation& sim = app.mission->sim;
    drawCard(boardCard, app.mapLabel);

    const float size = tileSize(board);
    // Column letters across the top, row numbers down the side (A3 = column A, row 3).
    for (int col = 0; col < board.cols(); ++col) {
        drawTextCentered(std::string(1, static_cast<char>('A' + col)), {boardLeft + (col + 0.5f) * size, boardTop - 16},
                         16, mutedColor, true);
    }
    for (int row = 0; row < board.rows(); ++row) {
        drawTextCentered(std::to_string(row + 1), {boardLeft - 20, boardTop + (row + 0.5f) * size}, 16, mutedColor, true);
    }
    for (int row = 0; row < board.rows(); ++row) {
        for (int col = 0; col < board.cols(); ++col) drawTile(sim, board, Cell{row, col});
    }

    // Legend under the board.
    float x = boardLeft;
    const float y = boardTop + boardArea + 14;
    const char* names[3] = {"Engineer", "Scout", "Runner"};
    for (int i = 0; i < 3; ++i) x += drawChip(x, y, names[i], robotColors[i]) + 8;
    x += drawChip(x, y, "Cart", cartColor) + 8;
    drawChip(x, y, "Core", coreColor);
}

void drawCart(const Mission& mission) {
    const Board& board = mission.board;
    const Simulation& sim = mission.sim;
    const Rectangle r = tileRect(board, sim.cart());
    const float s = r.width;
    const Rectangle body{r.x + s * 0.2f, r.y + s * 0.36f, s * 0.6f, s * 0.3f};
    roundedRect({body.x + 3, body.y + 4, body.width, body.height}, 6, Color{0, 0, 0, 90});
    roundedRect(body, 6, cartColor);
    roundedOutline(body, 6, 2, Color{236, 196, 150, 255});
    DrawCircleV({body.x + body.width * 0.22f, body.y + body.height}, s * 0.065f, Color{30, 30, 34, 255});
    DrawCircleV({body.x + body.width * 0.78f, body.y + body.height}, s * 0.065f, Color{30, 30, 34, 255});
    drawTextCentered("CART", {body.x + body.width / 2, body.y + body.height / 2}, s > 90 ? 15.0f : 12.0f,
                     Color{40, 26, 14, 255}, true);

    const std::string tag = sim.cartFrozen() ? "FROZEN" : "MOVING";
    const Color tagColor = sim.cartFrozen() ? Color{120, 200, 255, 255} : Color{255, 196, 87, 255};
    const float tagSize = s > 90 ? 12.0f : 10.0f;
    const float w = textWidth(tag, tagSize, true) + 14;
    roundedRect({r.x + (s - w) / 2, r.y + s - tagSize - 14, w, tagSize + 8}, 6, withAlpha(tagColor, 0.2f));
    drawTextCentered(tag, {r.x + s / 2, r.y + s - tagSize / 2 - 10}, tagSize, tagColor, true);
}

void drawRobot(const Board& board, Cell cell, int index, bool carryingCore) {
    const Vector2 c = tileCenter(board, cell);
    const float s = tileRect(board, cell).width;
    const char* letters[3] = {"E", "S", "R"};
    DrawCircleV({c.x + 2, c.y + 4}, s * 0.3f, Color{0, 0, 0, 100});
    DrawCircleV(c, s * 0.3f, robotColors[index]);
    DrawRing(c, s * 0.3f - 2.5f, s * 0.3f, 0, 360, 48, withAlpha(WHITE, 0.85f));
    drawTextCentered(letters[index], c, s * 0.3f, WHITE, true);
    if (carryingCore) {
        const Vector2 badge{c.x + s * 0.24f, c.y - s * 0.24f};
        DrawCircleV(badge, s * 0.13f, Color{20, 22, 29, 255});
        DrawPoly(badge, 4, s * 0.1f, 0, coreColor);
    }
}

void drawRobots(const Mission& mission) {
    const Simulation& sim = mission.sim;
    for (RobotId robot : allRobots) {
        drawRobot(mission.board, sim.robot(robot), static_cast<int>(robot),
                  robot == RobotId::Runner && sim.coreCollected());
    }
}

std::string statusBadge(const App& app) {
    const Simulation& sim = app.mission->sim;
    if (sim.outcome() == Outcome::Won) return "WON";
    if (sim.outcome() == Outcome::Failed) return "FAILED";
    switch (app.mode) {
    case Mode::Running: return "RUNNING";
    case Mode::Paused: return "PAUSED";
    default: return "PLANNING";
    }
}

void drawMission(const App& app) {
    const Simulation& sim = app.mission->sim;
    const Board& board = app.mission->board;
    const Rectangle r = missionCard;
    drawCard(r, "MISSION");

    const std::string tick = std::to_string(sim.tick());
    drawText("Tick", r.x + 20, r.y + 44, 18, mutedColor, true);
    drawText(tick, r.x + 62, r.y + 34, 34, textColor, true);
    drawText("/ " + std::to_string(tickLimit), r.x + 66 + textWidth(tick, 34, true), r.y + 46, 18, mutedColor, true);

    const std::string badge = statusBadge(app);
    const Color badgeColor = badge == "WON"      ? exitColor
                             : badge == "FAILED" ? gateClosedColor
                             : badge == "PLANNING" ? mutedColor
                             : badge == "PAUSED"   ? Color{255, 196, 87, 255}
                                                 : accentColor;
    const float bw = textWidth(badge, 14, true) + 26;
    roundedRect({r.x + r.width - bw - 20, r.y + 14, bw, 26}, 13, withAlpha(badgeColor, 0.2f));
    drawTextCentered(badge, {r.x + r.width - bw / 2 - 20, r.y + 27}, 14, badgeColor, true);

    // One segment per tick of the 12-tick deadline.
    const float segment = (r.width - 40 - 11 * 4) / tickLimit;
    for (int i = 0; i < tickLimit; ++i) {
        const Color fill = i < sim.tick() ? (sim.outcome() == Outcome::Failed ? gateClosedColor : accentColor)
                                          : Color{40, 44, 57, 255};
        roundedRect({r.x + 20 + i * (segment + 4), r.y + 82, segment, 8}, 4, fill);
    }

    float x = r.x + 20;
    const float y = r.y + 104;
    x += drawChip(x, y, sim.gateOpen() ? "Gate open" : "Gate closed",
                  sim.gateOpen() ? gateOpenColor : gateClosedColor) + 8;
    x += drawChip(x, y, sim.coreCollected() ? "Core carried" : "Core at " + cellName(board.level().core), coreColor) + 8;
    drawChip(x, y, sim.cartFrozen() ? "Cart frozen" : "Cart moving", cartColor);
}

void drawPlayback(const App& app) {
    drawCard(playbackCard, "PLAYBACK");
    drawText("Space run/pause   N step   R reset", playbackCard.x + 120, playbackCard.y + 15, 13, mutedColor);
    const bool canRun = app.mode == Mode::Planning || app.mode == Mode::Paused;
    drawButton(runButton, app.mode == Mode::Paused ? "Resume" : "Run", true, canRun);
    drawButton(pauseButton, "Pause", false, app.mode == Mode::Running);
    drawButton(stepButton, "Step", false, canRun);
    drawButton(resetButton, "Reset", false, app.mode != Mode::Planning);
    drawButton(demoButton, app.replay ? "Replay plan" : "Broken plan");
}

// Recent events, newest first; blocked moves in red.
void drawEvents(const App& app) {
    drawCard(eventsCard, "RECENT EVENTS");
    const std::vector<TickReport>& history = app.mission->sim.history();
    if (history.empty()) {
        drawText("Events appear here once the mission runs.", eventsCard.x + 20, eventsCard.y + 46, 14, mutedColor);
        return;
    }
    std::vector<std::string> lines;
    for (auto report = history.rbegin(); report != history.rend() && lines.size() < 6; ++report) {
        const std::vector<std::string> tick = eventLines(*report);
        for (auto line = tick.rbegin(); line != tick.rend() && lines.size() < 6; ++line) lines.push_back(*line);
    }
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string& line = lines[i];
        Color color = i == 0 ? textColor : mutedColor;
        if (line.find("blocked by") != std::string::npos) color = gateClosedColor;
        else if (line.find("Result Won") != std::string::npos || line.find("delivers") != std::string::npos) color = exitColor;
        else if (line.find("Result Failed") != std::string::npos) color = gateClosedColor;
        drawText(line, eventsCard.x + 20, eventsCard.y + 42 + i * 19.0f, 13, color, i == 0);
    }
}

// A banner in the board card's title row once the mission is won or lost.
void drawOutcomeBanner(const App& app) {
    const Simulation& sim = app.mission->sim;
    if (!sim.finished()) return;
    const bool won = sim.outcome() == Outcome::Won;
    const std::string text = won ? "MISSION COMPLETE   TICK " + std::to_string(sim.tick()) : "MISSION FAILED   OUT OF TIME";
    const Color color = won ? exitColor : gateClosedColor;
    const float w = textWidth(text, 13, true) + 28;
    const Rectangle pill{boardCard.x + boardCard.width - w - 18, boardCard.y + 10, w, 26};
    roundedRect(pill, 13, withAlpha(color, 0.22f));
    roundedOutline(pill, 13, 1, color);
    drawTextCentered(text, {pill.x + w / 2, pill.y + 13}, 13, color, true);
}

// Marks every move blocked on the latest tick: a red frame on the destination and its cause.
void drawBlocked(const App& app) {
    const Mission& mission = *app.mission;
    const std::vector<TickReport>& history = mission.sim.history();
    if (history.empty()) return;
    const Board& board = mission.board;
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 6);
    for (const ActorEvent& event : history.back().events) {
        if (event.action != Action::Blocked || event.actor == Actor::Cart) continue;
        const Rectangle r = tileRect(board, *event.target);
        DrawLineEx(tileCenter(board, event.from), tileCenter(board, *event.target), 3, withAlpha(gateClosedColor, 0.7f));
        roundedOutline({r.x - 2, r.y - 2, r.width + 4, r.height + 4}, 10, 4, withAlpha(gateClosedColor, 0.55f + 0.45f * pulse));
        const std::string tag = "BLOCKED: " + event.reason;
        const float w = textWidth(tag, 12, true) + 14;
        const Rectangle box{r.x + (r.width - w) / 2, r.y + r.height - 26, w, 20};
        roundedRect(box, 6, Color{60, 20, 24, 235});
        drawTextCentered(tag, {box.x + box.width / 2, box.y + 10}, 12, Color{255, 170, 170, 255}, true);
    }
}

// Each robot's planned route as a line through its Move targets, offset a little
// per robot so overlapping routes stay readable.
void drawRoutes(const App& app) {
    const Mission& mission = *app.mission;
    const Board& board = mission.board;
    const float s = tileRect(board, Cell{0, 0}).width;
    for (RobotId robot : allRobots) {
        const int i = static_cast<int>(robot);
        const Vector2 offset{(i - 1) * s * 0.08f, (i - 1) * s * 0.08f};
        const Color color = robotColors[i];
        const bool active = app.selected && *app.selected == robot;
        Vector2 previous = tileCenter(board, robotStart(board.level(), robot));
        previous = {previous.x + offset.x, previous.y + offset.y};
        int step = 0;
        for (const Command& command : mission.planner.commands(robot)) {
            if (!command) continue;
            Vector2 next = tileCenter(board, *command);
            next = {next.x + offset.x, next.y + offset.y};
            DrawLineEx(previous, next, active ? 5.0f : 3.5f, withAlpha(color, active ? 0.95f : 0.6f));
            DrawCircleV(next, active ? 6.0f : 4.5f, color);
            previous = next;
            ++step;
        }
        if (step > 0) DrawRing(previous, s * 0.11f, s * 0.11f + 3, 0, 360, 32, color); // planned endpoint
    }
}

// Highlights the selected robot and previews the BFS route to the hovered tile.
void drawSelection(const App& app) {
    if (!app.selected) return;
    const Mission& mission = *app.mission;
    const Board& board = mission.board;
    const int i = static_cast<int>(*app.selected);
    const float s = tileRect(board, Cell{0, 0}).width;
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5);

    const Rectangle home = tileRect(board, mission.sim.robot(*app.selected));
    roundedOutline({home.x - 2, home.y - 2, home.width + 4, home.height + 4}, 10, 3, withAlpha(robotColors[i], 0.6f + 0.4f * pulse));

    const std::optional<Cell> hover = cellAt(board, GetMousePosition());
    if (!hover) return;
    const std::optional<RobotId> under = robotAt(mission.sim, *hover);
    if (under && under != app.selected) return; // that click would select another robot
    const Rectangle target = tileRect(board, *hover);
    const auto preview = findPath(board, mission.planner.plannedEnd(*app.selected), *hover);
    if (!preview) {
        roundedOutline(target, 8, 2, withAlpha(gateClosedColor, 0.8f));
        return;
    }
    for (Cell cell : *preview) {
        DrawCircleV(tileCenter(board, cell), s * 0.05f, withAlpha(robotColors[i], 0.45f));
    }
    roundedOutline(target, 8, 2, withAlpha(robotColors[i], 0.9f));
}

void drawOrders(const App& app) {
    const Mission& mission = *app.mission;
    drawCard(ordersCard, "ORDERS");
    drawText("Click a robot, then a destination. W adds a wait.", ordersCard.x + 120, ordersCard.y + 15, 13, mutedColor);

    for (RobotId robot : allRobots) {
        const int i = static_cast<int>(robot);
        const Rectangle row = orderRow(i);
        const bool active = app.selected && *app.selected == robot;
        roundedRect(row, 9, active ? Color{36, 42, 60, 255} : (hovered(row) ? Color{32, 36, 47, 255} : Color{30, 33, 43, 255}));
        if (active) roundedOutline(row, 9, 2, robotColors[i]);
        DrawCircleV({row.x + 20, row.y + row.height / 2}, 8, robotColors[i]);
        drawText(robotName(robot), row.x + 36, row.y + 8, 16, textColor, true);

        // One chip per command; if they do not fit, the tail is summarised.
        const std::vector<Command>& commands = mission.planner.commands(robot);
        float x = row.x + 130;
        float right = row.x + row.width - 12;
        if (app.mode != Mode::Planning) {
            // During a run the row ends with the front of the robot's queue.
            const auto next = mission.sim.nextCommand(robot);
            const std::string label = !next ? "done" : (*next ? cellName(**next) : "Wait");
            const float w = textWidth(label, 13, true) + 16;
            drawText("NEXT", right - w - 42, row.y + 11, 12, mutedColor, true);
            roundedRect({right - w, row.y + 7, w, 22}, 6, withAlpha(next ? accentColor : mutedColor, 0.35f));
            drawText(label, right - w + 8, row.y + 10, 13, textColor, true);
            right -= w + 52;
        }
        if (commands.empty()) drawText("no orders: stays put", x, row.y + 9, 14, mutedColor);
        for (size_t c = 0; c < commands.size(); ++c) {
            const std::string label = commands[c] ? cellName(*commands[c]) : "Wait";
            const float w = textWidth(label, 13, true) + 16;
            if (x + w > right - 40 && c + 1 < commands.size()) {
                drawText("+" + std::to_string(commands.size() - c), x + 4, row.y + 9, 14, mutedColor, true);
                break;
            }
            const Color tint = commands[c] ? robotColors[i] : mutedColor;
            roundedRect({x, row.y + 7, w, 22}, 6, withAlpha(tint, 0.22f));
            drawText(label, x + 8, row.y + 10, 13, commands[c] ? textColor : mutedColor, true);
            x += w + 5;
        }
    }

    const bool canEdit = app.selected.has_value() && app.mode == Mode::Planning;
    drawButton(waitButton, "Wait", false, canEdit);
    drawButton(clearButton, "Clear plan", false, canEdit);
    const std::string hint = app.selected ? "Editing " + robotName(*app.selected) : "No robot selected";
    drawText(hint, clearButton.x + clearButton.width + 16, clearButton.y + 10, 14, mutedColor, true);
}

// The latest message sits in the header between the title and the map controls,
// wrapped onto at most two lines.
void drawMessage(const App& app) {
    if (app.message.empty()) return;
    const Color color = app.messageIsError ? gateClosedColor : Color{150, 175, 250, 255};
    const float left = 400;
    const float maxWidth = fixedButton.x - left - 24;
    const float size = 14;

    std::string lines[2];
    int line = 0;
    std::string word;
    const auto place = [&](const std::string& w) {
        const std::string candidate = lines[line].empty() ? w : lines[line] + " " + w;
        if (textWidth(candidate, size, true) <= maxWidth || lines[line].empty() || line == 1) {
            lines[line] = candidate;
        } else {
            lines[++line] = w;
        }
    };
    for (char ch : app.message + " ") {
        if (ch == ' ') {
            if (!word.empty()) place(word);
            word.clear();
        } else {
            word += ch;
        }
    }
    const float top = line == 0 ? 31 : 22;
    DrawCircleV({left - 12, top + 8}, 4, color);
    for (int i = 0; i <= line; ++i) drawText(lines[i], left, top + i * 19, size, color, true);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(screenWidth, screenHeight, "Core Relay");
    SetTargetFPS(60);
    loadFonts();

    App app;
    loadFixed(app);

    while (!WindowShouldClose()) {
        handleMapControls(app);
        handlePlayback(app);
        handlePlanning(app);

        BeginDrawing();
        ClearBackground(bgColor);
        drawHeader(app);
        drawBoard(app);
        drawSelection(app);
        drawRoutes(app);
        drawCart(*app.mission);
        drawRobots(*app.mission);
        drawBlocked(app);
        drawOutcomeBanner(app);
        drawMission(app);
        drawOrders(app);
        drawPlayback(app);
        drawEvents(app);
        drawMessage(app);
        EndDrawing();
    }

    unloadFonts();
    CloseWindow();
    return 0;
}
