#include "raylib.h"

#include <string>

using namespace std;

bool Clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
}

void DrawButton(Rectangle r, const char* text, bool active) {
    DrawRectangleRec(r, active ? SKYBLUE : LIGHTGRAY);
    DrawRectangleLinesEx(r, 2, DARKGRAY);
    DrawText(text, r.x + 14, r.y + 10, 20, BLACK);
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(960, 640, "Core Relay Warm-up");
    SetTargetFPS(60);

    const int size = 5;
    const int tile = 96;
    const int ox = 40;
    const int oy = 80;
    int selRow = -1;
    int selCol = -1;
    int tick = 0;
    bool running = false;
    float timer = 0.0f;
    Rectangle stepBtn = {560, 80, 120, 44};
    Rectangle runBtn = {560, 140, 120, 44};
    Rectangle pauseBtn = {560, 200, 120, 44};

    while (!WindowShouldClose()) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (m.x >= ox && m.y >= oy && m.x < ox + size * tile && m.y < oy + size * tile) {
                selCol = (int)((m.x - ox) / tile);
                selRow = (int)((m.y - oy) / tile);
            }
        }
        if (Clicked(stepBtn) && !running) tick++;
        if (Clicked(runBtn)) running = true;
        if (Clicked(pauseBtn)) running = false;
        if (running) {
            timer += GetFrameTime();
            while (timer >= 0.5f) {
                tick++;
                timer -= 0.5f;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(("Tick " + to_string(tick)).c_str(), 40, 30, 28, DARKGRAY);
        for (int r = 0; r < size; r++) {
            for (int c = 0; c < size; c++) {
                Color fill = (r == selRow && c == selCol) ? GOLD : ((r + c) % 2 == 0 ? LIGHTGRAY : GRAY);
                DrawRectangle(ox + c * tile, oy + r * tile, tile - 2, tile - 2, fill);
            }
        }
        DrawButton(stepBtn, "Step", false);
        DrawButton(runBtn, "Run", running);
        DrawButton(pauseBtn, "Pause", !running);
        string sel = selRow < 0 ? "Selected: none" : "Selected: row " + to_string(selRow) + ", col " + to_string(selCol);
        DrawText(sel.c_str(), 560, 270, 20, DARKGRAY);
        DrawText(running ? "Running" : "Paused", 560, 300, 20, running ? DARKGREEN : MAROON);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
