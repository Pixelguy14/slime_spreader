#include "../../include/uiManager.h"
#include "../../include/mazeGenerator.h"
#include "../../include/slimeTools.h"
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui/src/raygui.h"

void handle_input(Tile grid[GRID_SIZE * GRID_SIZE], Player &player) {
  float dt = GetFrameTime();

  // --- 1. SMOOTH MOVEMENT (Timed Polling) ---
  player.moveTimer += dt;

  int moveX = 0;
  int moveY = 0;

  // Use IsKeyDown for continuous movement
  if (IsKeyDown(KEY_W))
    moveY = -1;
  else if (IsKeyDown(KEY_S))
    moveY = 1;
  else if (IsKeyDown(KEY_A))
    moveX = -1;
  else if (IsKeyDown(KEY_D))
    moveX = 1;

  // Only process move if the "cooldown" has passed
  if ((moveX != 0 || moveY != 0) && player.moveTimer >= player.moveDelay) {
    int nextX = player.gridX + moveX;
    int nextY = player.gridY + moveY;

    if (nextX >= 0 && nextX < GRID_SIZE && nextY >= 0 && nextY < GRID_SIZE) {
      TileState next_state = grid[nextY * GRID_SIZE + nextX].state;
      if (next_state != TileState::WALL && next_state != TileState::WEAK_WALL) {
        player.gridX = nextX;
        player.gridY = nextY;
        player.moveTimer = 0.0f; // Reset timer after a successful move
      }
    }
  }

  // --- 2. AIMING (Instant) ---
  if (IsKeyDown(KEY_UP))
    player.aimDir = {0, -1};
  if (IsKeyDown(KEY_DOWN))
    player.aimDir = {0, 1};
  if (IsKeyDown(KEY_LEFT))
    player.aimDir = {-1, 0};
  if (IsKeyDown(KEY_RIGHT))
    player.aimDir = {1, 0};

  // --- 3. CONTINUOUS SPRAY & CHARGE ---
  player.sprayTimer += dt;
  // if (IsKeyDown(KEY_SPACE) && player.waterLevel > 0) {
  if ((IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT) ||
       IsKeyDown(KEY_RIGHT)) &&
      player.waterLevel > 0) {

    // Increase distance/charge over time
    player.sprayCharge += dt * 1.5f; // Charging speed multiplier
    if (player.sprayCharge > 1.0f)
      player.sprayCharge = 1.0f;

    // Signal the sprayManager to spawn particles this frame
    if (player.sprayTimer >= player.sprayDelay) {
      player.isSpraying = true;
      player.sprayTimer = 0.0f;
    }
  } else {
    // Stop spraying and bleed off charge when key is released
    player.isSpraying = false;
    player.sprayCharge -= dt * 2.0f;
    if (player.sprayCharge < 0.0f)
      player.sprayCharge = 0.0f;

    // Refill water
    player.waterLevel += dt * 20.0f; // Refill 20 units per second
    if (player.waterLevel > 100.0f)
      player.waterLevel = 100.0f;
  }
}

void draw_grid(const Tile grid[GRID_SIZE * GRID_SIZE], Player player) {
  BeginDrawing();
  ClearBackground(RAYWHITE);

  for (int y = 0; y < GRID_SIZE; y++) {
    for (int x = 0; x < GRID_SIZE; x++) {
      int index = y * GRID_SIZE + x;
      Rectangle rect = {(float)x * TILE_SIZE, (float)y * TILE_SIZE,
                        (float)TILE_SIZE, (float)TILE_SIZE};

      // 1. Draw Background / Room Colors
      if (grid[index].state == TileState::CLEAN) {
        if (grid[index].area == AreaType::ROOM) {
          DrawRectangleRec(rect, (Color){255, 161, 0, 100}); // Orange tint
        } else if (grid[index].area == AreaType::CORRIDOR) {
          DrawRectangleRec(rect, (Color){0, 121, 241, 100}); // Blue tint
        }
      }

      // 2. Draw Main Tile State
      switch (grid[index].state) {
      case TileState::WALL:
        DrawRectangleRec(rect, DARKGRAY);
        break;
      case TileState::HARDFLOOR:
        DrawRectangleRec(rect, GRAY);
        break;
      case TileState::SOURCE_SLIME:
        DrawRectangleRec(rect, PINK);
        break;
      case TileState::SLIME:
        DrawRectangleRec(rect, LIME);
        break;
      case TileState::WEAK_SLIME:
        DrawRectangleRec(rect, DARKGREEN);
        break;
      case TileState::WEAK_WALL:
        DrawRectangleRec(rect, BEIGE);
        break;
      case TileState::CLEAN:
        DrawRectangleRec(rect, LIGHTGRAY);
        break;
      default:
        break;
      }
    }
  }

  // Draw Player
  DrawRectangle(player.gridX * TILE_SIZE + 4, player.gridY * TILE_SIZE + 4,
                TILE_SIZE - 8, TILE_SIZE - 8, BLUE);

  // Draw Aim Indicator (RayGUI-ish arrow or simple line)
  Vector2 playerPos = {(float)player.gridX * TILE_SIZE + TILE_SIZE / 2,
                       (float)player.gridY * TILE_SIZE + TILE_SIZE / 2};
  DrawLineEx(
      playerPos,
      {playerPos.x + player.aimDir.x * 20, playerPos.y + player.aimDir.y * 20},
      3, RED);
}

void draw_ui(Tile grid[GRID_SIZE * GRID_SIZE], Player &player) {
  // A simple button using RayGUI to reset the grid
  if (GuiButton({10, 10, 90, 30}, "RESET GRID")) {
    for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
      grid[i].state = TileState::CLEAN;
    }
  }

  if (GuiButton({110, 10, 90, 30}, "GEN MAZE")) {
    generate_maze(grid);
    player.gridX = 1;
    player.gridY = 1;
  }

  // Spray Charge Bar
  float currentCharge = player.sprayCharge;
  GuiProgressBar({10, 50, 190, 10}, "Charge", NULL, &currentCharge, 0, 1);

  DrawText("Hose Pressure", 10, 40, 10, DARKGRAY);

  DrawText("Water Level", 10, 70, 10, DARKGRAY);
  GuiProgressBar({10, 80, 190, 10}, "", NULL, &player.waterLevel, 0, 100);

  EndDrawing();
}