#include "raylib.h"
#include "relay_game.hpp"

#include <iostream>
#include <string>

using namespace std;
using namespace relay;

enum Mode { PLANNING, RUNNING, PAUSED, FINISHED };

const int boardX = 50;
const int boardY = 90;

Color robotColor[3] = {ORANGE, BLUE, RED};

bool Clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
}

void DrawButton(Rectangle r, string text) {
    DrawRectangleRec(r, LIGHTGRAY);
    DrawRectangleLinesEx(r, 2, DARKGRAY);
    DrawText(text.c_str(), r.x + 12, r.y + 11, 18, BLACK);
}

int TileSize(const Level& level) {
    int a = 600 / levelCols(level);
    int b = 600 / levelRows(level);
    return a < b ? a : b;
}

int CenterX(Cell c, int tile) {
    return boardX + c.col * tile + tile / 2;
}

int CenterY(Cell c, int tile) {
    return boardY + c.row * tile + tile / 2;
}

void DrawBoard(const Simulation& sim, const Plans& plans, int selected) {
    const Level& level = sim.level;
    int tile = TileSize(level);
    for (int c = 0; c < levelCols(level); c++) {
        DrawText(string(1, 'A' + c).c_str(), boardX + c * tile + tile / 2 - 6, boardY - 26, 20, DARKGRAY);
    }
    for (int r = 0; r < levelRows(level); r++) {
        DrawText(to_string(r + 1).c_str(), boardX - 26, boardY + r * tile + tile / 2 - 10, 20, DARKGRAY);
    }
    for (int r = 0; r < levelRows(level); r++) {
        for (int c = 0; c < levelCols(level); c++) {
            Cell cell{r, c};
            Color fill = isWall(level, cell) ? DARKGRAY : BEIGE;
            string label = "";
            if (cell == level.plate) {
                fill = SKYBLUE;
                label = "PLATE";
            }
            if (cell == level.switchTile) {
                fill = VIOLET;
                label = "SWITCH";
            }
            if (cell == level.exit) {
                fill = GREEN;
                label = "EXIT";
            }
            if (cell == level.cartParking) {
                label = "PARK";
            }
            if (cell == level.gate) {
                fill = sim.gateOpen ? LIME : MAROON;
                label = sim.gateOpen ? "GATE OPEN" : "GATE SHUT";
            }
            if (cell == level.core && !sim.hasCore) {
                fill = GOLD;
                label = "CORE";
            }
            DrawRectangle(boardX + c * tile, boardY + r * tile, tile - 2, tile - 2, fill);
            DrawText(label.c_str(), boardX + c * tile + 4, boardY + r * tile + 4, 12, BLACK);
        }
    }
    for (int rb = 0; rb < 3; rb++) {
        Cell prev = robotStart(level, rb);
        for (const Plans::Command& cmd : planFor(plans, rb)) {
            if (!cmd) continue;
            DrawLine(CenterX(prev, tile), CenterY(prev, tile), CenterX(*cmd, tile), CenterY(*cmd, tile), robotColor[rb]);
            DrawCircle(CenterX(*cmd, tile), CenterY(*cmd, tile), 5, robotColor[rb]);
            prev = *cmd;
        }
    }
    for (int rb = 0; rb < 3; rb++) {
        if (!sim.blocked[rb]) continue;
        Cell b = sim.blockedCell[rb];
        Rectangle rect = {(float)(boardX + b.col * tile), (float)(boardY + b.row * tile), (float)(tile - 2), (float)(tile - 2)};
        DrawRectangleLinesEx(rect, 5, RED);
        DrawText("BLOCKED", rect.x + 4, rect.y + tile - 20, 14, WHITE);
    }
    Cell cart = sim.cart;
    DrawRectangle(boardX + cart.col * tile + tile / 5, boardY + cart.row * tile + tile / 4, tile * 3 / 5, tile / 2, BROWN);
    DrawText("CART", boardX + cart.col * tile + tile / 5 + 4, boardY + cart.row * tile + tile / 4 + 4, 14, WHITE);
    DrawText(sim.cartFrozen ? "FROZEN" : "MOVING", boardX + cart.col * tile + tile / 5 + 4, boardY + cart.row * tile + tile / 4 + 22, 12, YELLOW);
    for (int rb = 0; rb < 3; rb++) {
        int x = CenterX(sim.pos[rb], tile);
        int y = CenterY(sim.pos[rb], tile);
        if (rb == selected) DrawCircle(x, y, tile * 0.38f, YELLOW);
        DrawCircle(x, y, tile * 0.3f, robotColor[rb]);
        DrawText(robotName(rb).substr(0, 1).c_str(), x - 7, y - 10, 22, WHITE);
        if (rb == RUNNER && sim.hasCore) DrawText("+CORE", x - 20, y + 14, 14, BLACK);
    }
}

void DoTick(Simulation& sim, Mode& mode) {
    sim.stepTick();
    for (string line : sim.traceLines()) cout << line << endl;
    if (sim.result != ReplayResult::Running) mode = FINISHED;
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1260, 780, "Core Relay");
    SetTargetFPS(60);

    Level level = trainingLevel();
    Plans plans;
    Plans replayPlans;
    Simulation sim;
    sim.load(level);
    Mode mode = PLANNING;
    float timer = 0;
    int selected = -1;
    bool generated = false;
    bool seedActive = false;
    string seedText = "2026";
    string mapLabel = "Fixed training map";
    string message = "Click a robot, then click a destination";

    int px = 700;
    Rectangle runBtn = {(float)px, 90, 120, 42};
    Rectangle pauseBtn = {(float)px + 130, 90, 120, 42};
    Rectangle stepBtn = {(float)px + 260, 90, 120, 42};
    Rectangle resetBtn = {(float)px + 390, 90, 120, 42};
    Rectangle waitBtn = {(float)px, 142, 120, 42};
    Rectangle clearBtn = {(float)px + 130, 142, 120, 42};
    Rectangle loadBtn = {(float)px + 260, 142, 120, 42};
    Rectangle fixedBtn = {(float)px + 390, 142, 120, 42};
    Rectangle seedBox = {(float)px, 194, 180, 42};
    Rectangle genBtn = {(float)px + 190, 194, 120, 42};

    while (!WindowShouldClose()) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            seedActive = CheckCollisionPointRec(m, seedBox);
            int tile = TileSize(level);
            if (m.x >= boardX && m.y >= boardY && m.x < boardX + levelCols(level) * tile && m.y < boardY + levelRows(level) * tile) {
                Cell cell{(int)((m.y - boardY) / tile), (int)((m.x - boardX) / tile)};
                int hit = -1;
                for (int rb = 0; rb < 3; rb++) {
                    if (sim.pos[rb] == cell) hit = rb;
                }
                if (hit != -1 && hit != selected) {
                    selected = hit;
                    message = robotName(hit) + " selected";
                } else if (selected != -1 && mode == PLANNING) {
                    appendRoute(level, plans, selected, cell, message);
                }
            }
        }
        if (seedActive) {
            int key = GetCharPressed();
            while (key > 0) {
                if (key >= '0' && key <= '9' && seedText.size() < 9) seedText += (char)key;
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty()) seedText.pop_back();
        }
        if (Clicked(runBtn)) {
            if (mode == PLANNING) sim.start(plans);
            if (mode == PLANNING || mode == PAUSED) mode = RUNNING;
        }
        if (Clicked(pauseBtn) && mode == RUNNING) mode = PAUSED;
        if (Clicked(stepBtn)) {
            if (mode == PLANNING) {
                sim.start(plans);
                mode = PAUSED;
            }
            if (mode == PAUSED) DoTick(sim, mode);
        }
        if (Clicked(resetBtn)) {
            sim.reset();
            mode = PLANNING;
            timer = 0;
            message = "Reset, plans kept";
        }
        if (Clicked(waitBtn) && mode == PLANNING && selected != -1) {
            appendWait(plans, selected);
            message = robotName(selected) + " +1 Wait";
        }
        if (Clicked(clearBtn) && mode == PLANNING && selected != -1) {
            clearPlan(plans, selected);
            message = robotName(selected) + " plan cleared";
        }
        if (Clicked(loadBtn) && mode == PLANNING) {
            plans = generated ? replayPlans : trainingPlan();
            message = "Plan loaded";
        }
        if (Clicked(fixedBtn)) {
            level = trainingLevel();
            generated = false;
            mapLabel = "Fixed training map";
            message = "Fixed map loaded";
            plans = Plans();
            sim.load(level);
            mode = PLANNING;
            selected = -1;
            timer = 0;
        }
        if (Clicked(genBtn)) {
            unsigned seed = seedText.empty() ? 0 : stoul(seedText);
            Generation g = generateLevel(seed);
            if (g.success) {
                level = g.level;
                replayPlans = g.plans;
                generated = true;
                mapLabel = "Generated map, seed " + to_string(seed) + ", attempt " + to_string(g.attempt);
                message = "Seed " + to_string(seed) + " accepted on attempt " + to_string(g.attempt);
            } else {
                level = trainingLevel();
                generated = false;
                mapLabel = "Fixed training map";
                message = "Generation failed, fixed map loaded";
            }
            cout << message << endl;
            plans = Plans();
            sim.load(level);
            mode = PLANNING;
            selected = -1;
            timer = 0;
        }
        if (mode == RUNNING) {
            timer += GetFrameTime();
            while (timer >= 0.5f && mode == RUNNING) {
                timer -= 0.5f;
                DoTick(sim, mode);
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("CORE RELAY", 24, 22, 30, DARKGRAY);
        DrawText(mapLabel.c_str(), 250, 30, 20, GRAY);
        DrawBoard(sim, plans, selected);
        DrawText(message.c_str(), 24, 710, 20, DARKBLUE);

        DrawButton(runBtn, "Run");
        DrawButton(pauseBtn, "Pause");
        DrawButton(stepBtn, "Step");
        DrawButton(resetBtn, "Reset");
        DrawButton(waitBtn, "Wait");
        DrawButton(clearBtn, "Clear Plan");
        DrawButton(loadBtn, "Load Plan");
        DrawButton(fixedBtn, "Fixed Map");
        DrawRectangleRec(seedBox, WHITE);
        DrawRectangleLinesEx(seedBox, 2, seedActive ? BLUE : DARKGRAY);
        DrawText(("Seed: " + seedText).c_str(), seedBox.x + 10, seedBox.y + 11, 18, BLACK);
        DrawButton(genBtn, "Generate");

        string modeName[4] = {"PLANNING", "RUNNING", "PAUSED", "FINISHED"};
        DrawText(("Tick " + to_string(sim.tick) + " / 12").c_str(), px, 258, 34, BLACK);
        DrawText(modeName[mode].c_str(), px + 230, 266, 22, DARKGRAY);
        DrawText(("Outcome: " + sim.resultText()).c_str(), px, 302, 20, sim.result == ReplayResult::Delivered ? DARKGREEN : DARKGRAY);
        string state = string("Gate: ") + (sim.gateOpen ? "OPEN" : "CLOSED") + "   Cart: " + (sim.cartFrozen ? "FROZEN" : "MOVING") +
                       "   Core: " + (sim.hasCore ? "carried" : cellName(level.core));
        DrawText(state.c_str(), px, 330, 18, DARKGRAY);

        DrawText("Orders", px, 366, 22, DARKGRAY);
        for (int rb = 0; rb < 3; rb++) {
            int y = 396 + rb * 62;
            if (rb == selected) DrawRectangle(px - 6, y - 4, 530, 58, Fade(YELLOW, 0.3f));
            DrawText(robotName(rb).c_str(), px, y, 20, robotColor[rb]);
            DrawText(planText(plans, rb).c_str(), px + 110, y + 2, 18, DARKGRAY);
            string next = "Next: " + sim.nextCommand(rb);
            if (sim.blocked[rb]) next += "   BLOCKED by " + sim.blockedReason[rb];
            DrawText(next.c_str(), px, y + 26, 18, sim.blocked[rb] ? RED : GRAY);
        }

        DrawText("Recent events", px, 586, 22, DARKGRAY);
        int first = sim.events.size() > 8 ? sim.events.size() - 8 : 0;
        for (int i = first; i < sim.events.size(); i++) {
            DrawText(sim.events[i].c_str(), px, 614 + (i - first) * 20, 16, sim.events[i].find("blocked") != string::npos ? RED : DARKGRAY);
        }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
