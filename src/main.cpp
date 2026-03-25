#include "../include/mazeGenerator.h"
#include "../include/simEngine.h"
#include "../include/slimeTools.h"
#include "../include/sprayManager.h"
#include "../include/uiManager.h"
#include "raylib.h"

int main() {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
             "The Slime Spreader - Architecture V1");
  SetTargetFPS(60);

  // Initialization: 1D Array representing our 2D world
  Tile grid[GRID_SIZE * GRID_SIZE];
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    grid[i] = {TileState::CLEAN, 0.0f};
  }

  Player player = {1, 1, {0, 1}, 0.0f, false};

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    handle_input(grid, player);
    update_simulation(grid);
    update_spray(player, grid, dt);

    draw_grid(grid, player);
    draw_spray();
    draw_ui(grid, player);
  }

  CloseWindow();
  return 0;
}