#include "raylib.h"

int main() {
    InitWindow(400, 200, "Architect Check");
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Raylib is working!", 100, 90, 20, BLACK);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}