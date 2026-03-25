/**
 * @file uiManager.cpp
 * @brief Handles user input, resource updates, and game rendering (tiles, player, UI).
 */

#include "../../include/uiManager.h"
#include "../../include/mazeGenerator.h"
#include "../../include/slimeTools.h"
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui/src/raygui.h"

/**
 * @brief Processes keyboard input for player movement and aiming.
 * 
 * Implements a move delay to ensure grid-based movement isn't too fast.
 * @param world The CellularWorld to check for collisions.
 * @param player The Player instance to update.
 */
void handle_input(const CellularWorld &world, Player &player) {
  float dt = GetFrameTime();

  // --- 1. MOVEMENT INTENT ---
  player.moveTimer += dt;

  int moveX = 0;
  int moveY = 0;

  if (IsKeyDown(KEY_W))
    moveY = -1;
  else if (IsKeyDown(KEY_S))
    moveY = 1;
  else if (IsKeyDown(KEY_A))
    moveX = -1;
  else if (IsKeyDown(KEY_D))
    moveX = 1;

  if ((moveX != 0 || moveY != 0) && player.moveTimer >= player.moveDelay) {
    int nextX = player.gridX + moveX;
    int nextY = player.gridY + moveY;

    if (world.IsValid(nextX, nextY)) {
      TileState next_state = world.grid[world.GetIndex(nextX, nextY)].state;
      // Prevent walking into walls
      if (next_state != TileState::WALL && next_state != TileState::WEAK_WALL) {
        player.gridX = nextX;
        player.gridY = nextY;
        player.moveTimer = 0.0f;
      }
    }
  }

  // --- 2. AIMING ---
  if (IsKeyDown(KEY_UP))
    player.aimDir = {0, -1};
  if (IsKeyDown(KEY_DOWN))
    player.aimDir = {0, 1};
  if (IsKeyDown(KEY_LEFT))
    player.aimDir = {-1, 0};
  if (IsKeyDown(KEY_RIGHT))
    player.aimDir = {1, 0};

  // --- 3. SPRAY INTENT ---
  if ((IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT) ||
       IsKeyDown(KEY_RIGHT)) &&
      player.waterLevel > 0) {
    player.isSpraying = true;
  } else {
    player.isSpraying = false;
  }
}

/**
 * @brief Updates player resources like spray charge and water level.
 * @param player The Player instance to update.
 * @param dt Delta time since the last frame.
 */
void update_player_resources(Player &player, float dt) {
  // Handle Spray Timer & Delay
  player.sprayTimer += dt;

  if (player.isSpraying) {
    // Increase distance/charge over time while trigger is held
    player.sprayCharge += dt * 1.5f;
    if (player.sprayCharge > 1.0f)
      player.sprayCharge = 1.0f;
  } else {
    // Bleed off charge when not spraying
    player.sprayCharge -= dt * 2.0f;
    if (player.sprayCharge < 0.0f)
      player.sprayCharge = 0.0f;

    // Refill water fuel tank
    player.waterLevel += dt * 20.0f;
    if (player.waterLevel > 100.0f)
      player.waterLevel = 100.0f;
  }
}

/**
 * @brief Renders the grid of tiles to the screen/texture.
 * @param world The CellularWorld instance containing the grid data.
 */
void draw_world_tiles(const CellularWorld &world) {
  for (int y = 0; y < GRID_SIZE; y++) {
    for (int x = 0; x < GRID_SIZE; x++) {
      int index = world.GetIndex(x, y);
      Rectangle rect = {(float)x * TILE_SIZE, (float)y * TILE_SIZE,
                        (float)TILE_SIZE, (float)TILE_SIZE};

      // Draw Floor Overlays (Rooms vs Corridors)
      if (world.grid[index].state == TileState::CLEAN) {
        if (world.grid[index].area == AreaType::ROOM) {
          DrawRectangleRec(rect, (Color){255, 161, 0, 100});
        } else if (world.grid[index].area == AreaType::CORRIDOR) {
          DrawRectangleRec(rect, (Color){0, 121, 241, 100});
        }
      }

      // Draw Tile State
      switch (world.grid[index].state) {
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
}

/**
 * @brief Renders the player and their aim indicator.
 * @param player The Player instance to draw.
 */
void draw_player(const Player &player) {
  // Shadow/Body
  DrawRectangle(player.gridX * TILE_SIZE + 4, player.gridY * TILE_SIZE + 4,
                TILE_SIZE - 8, TILE_SIZE - 8, BLUE);

  // Aim Indicator Line
  Vector2 playerPos = {(float)player.gridX * TILE_SIZE + TILE_SIZE / 2,
                       (float)player.gridY * TILE_SIZE + TILE_SIZE / 2};
  DrawLineEx(
      playerPos,
      {playerPos.x + player.aimDir.x * 20, playerPos.y + player.aimDir.y * 20},
      3, RED);
}

/**
 * @brief Renders the overlay GUI using RayGUI.
 * @param world CellularWorld (for manual reset logic).
 * @param player Player (for resource bar displays).
 * @param sim SimulationState (for pause/status display).
 */
void draw_ui(CellularWorld &world, Player &player, const SimulationState &sim) {
  // RayGUI buttons
  if (GuiButton({10, 10, 90, 30}, "RESET GRID")) {
    for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
      world.grid[i].state = TileState::CLEAN;
    }
    world.isDirty = true;
  }

  if (GuiButton({110, 10, 90, 30}, "GEN MAZE")) {
    generate_maze(world);
    player.gridX = 1;
    player.gridY = 1;
    world.isDirty = true;
  }

  // Spray Charge Bar (Hose Pressure)
  float currentCharge = player.sprayCharge;
  GuiProgressBar({10, 50, 190, 10}, "Charge", NULL, &currentCharge, 0, 1);

  DrawText("Hose Pressure", 10, 40, 10, DARKGRAY);
  DrawText("Water Level", 10, 70, 10, DARKGRAY);
  
  // Water Resource Bar
  GuiProgressBar({10, 80, 190, 10}, "", NULL, &player.waterLevel, 0, 100);

  // Simulation Status
  DrawText(sim.isPaused ? "GAME PAUSED" : "GAME RUNNING", SCREEN_WIDTH - 120,
           10, 15, sim.isPaused ? RED : DARKGREEN);
}