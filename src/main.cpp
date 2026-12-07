#include <cmath>
#include <memory>
#include <string>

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
const Rectangle guideCard{688, 242, 568, 494};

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

// One loaded map: its fixed board and the shared simulation that holds the moving state.
struct Mission {
    explicit Mission(const Level& level) : board(level), sim(level) {}
    Board board;
    Simulation sim;
};

struct App {
    std::unique_ptr<Mission> mission;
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

void loadLevel(App& app, const Level& level, const std::string& label) {
    app.mission = std::make_unique<Mission>(level);
    app.mapLabel = label;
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

std::string statusBadge(const Simulation& sim) {
    if (sim.outcome() == Outcome::Won) return "WON";
    if (sim.outcome() == Outcome::Failed) return "FAILED";
    return sim.tick() == 0 ? "READY" : "RUNNING";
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

    const std::string badge = statusBadge(sim);
    const Color badgeColor = badge == "WON"      ? exitColor
                             : badge == "FAILED" ? gateClosedColor
                             : badge == "READY"  ? mutedColor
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

void drawGuide(float x, float y) {
    drawCard(guideCard, "HOW THE ROBOTS COOPERATE");
    const struct { int robot; const char* title; const char* line1; const char* line2; } rows[] = {
        {0, "Engineer", "Standing on the plate opens the gate.", "Leaving closes it; a robot inside may still leave."},
        {1, "Scout", "Entering the switch freezes the cart for the run.", "Freezing it on the exit blocks delivery."},
        {2, "Runner", "Entering the core tile collects the core.", "Reaching the exit while carrying it wins."},
    };
    for (int i = 0; i < 3; ++i) {
        const float top = y + 50 + i * 88;
        DrawCircleV({x + 34, top + 22}, 16, robotColors[rows[i].robot]);
        drawTextCentered(std::string(1, rows[i].title[0]), {x + 34, top + 22}, 16, WHITE, true);
        drawText(rows[i].title, x + 64, top, 18, textColor, true);
        drawText(rows[i].line1, x + 64, top + 26, 16, mutedColor);
        drawText(rows[i].line2, x + 64, top + 48, 16, mutedColor);
    }
    drawText("Each tick every robot takes one action: move one square or wait.", x + 20, y + 330, 16, mutedColor);
    drawText("Walls, robots and the cart block entry. Deliver by the end of tick 12.", x + 20, y + 354, 16,
             mutedColor);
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
    InitWindow(screenWidth, screenHeight, "Core Relay");
    SetTargetFPS(60);
    loadFonts();

    App app;
    loadFixed(app);

    while (!WindowShouldClose()) {
        handleMapControls(app);

        BeginDrawing();
        ClearBackground(bgColor);
        drawHeader(app);
        drawBoard(app);
        drawCart(*app.mission);
        drawRobots(*app.mission);
        drawMission(app);
        drawGuide(guideCard.x, guideCard.y);
        drawMessage(app);
        EndDrawing();
    }

    unloadFonts();
    CloseWindow();
    return 0;
}
