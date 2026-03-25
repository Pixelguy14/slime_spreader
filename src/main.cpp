/**
 * @file main.cpp
 * @brief Entry point for 'The Slime Spreader'. Initializes state and handles
 * the main game loop.
 */

#include "../include/simEngine.h"
#include "../include/slimeTools.h"
#include "../include/sprayManager.h"
#include "../include/uiManager.h"
#include "raylib.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

// --- GLOBAL STATE ---
// We move these here so that both main() and UpdateDrawFrame() can see them.
// This is necessary because Emscripten takes control of the main loop.
static CellularWorld world;
static Player player = {1, 1, {0, 1}, 0.0f, false};
static SimulationState sim;
static RenderTexture2D gridTexture;

/**
 * @brief Updates and draws a single frame.
 * For Native, this is called manually in a loop.
 * For Web, Emscripten calls this automatically 60 times per second.
 */
void UpdateDrawFrame(void) {
  float dt = GetFrameTime();
  double currentTime = GetTime();

  // --- INPUT & LOGIC ---
  handle_input(world, player);
  update_player_resources(player, dt);

  // --- SIMULATION TICK ---
  if (!sim.isPaused && (currentTime - sim.lastUpdateTime >= sim.tickRate)) {
    update_simulation_rules(world);
    sim.lastUpdateTime = currentTime;
    world.isDirty = true;
  }

  update_spray(player, world, dt);

  // --- RENDERING ---
  BeginDrawing();
  ClearBackground(RAYWHITE);

  if (world.isDirty) {
    BeginTextureMode(gridTexture);
    ClearBackground(BLANK);
    draw_world_tiles(world);
    EndTextureMode();
    world.isDirty = false;
  }

  DrawTextureRec(gridTexture.texture,
                 (Rectangle){0, 0, (float)gridTexture.texture.width,
                             (float)-gridTexture.texture.height},
                 (Vector2){0, 0}, WHITE);

  draw_player(player);
  draw_spray();
  draw_ui(world, player, sim);

  EndDrawing();
}

/**
 * @brief Main execution function.
 */
int main() {
  // Fix for "Not found" assets: Always look where the binary is located.
  ChangeDirectory(GetApplicationDirectory());

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
             "The Slime Spreader - Architecture V2");

  // 1. Initialize Global State
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    world.grid[i] = {TileState::CLEAN, 0.0f, AreaType::NONE};
  }
  player.waterLevel = 100.0f;

  sim.lastUpdateTime = GetTime();
  sim.tickRate = 1.0f;
  sim.isPaused = false;

  gridTexture = LoadRenderTexture(SCREEN_WIDTH, SCREEN_HEIGHT);
  world.isDirty = true;

#if defined(PLATFORM_WEB)
  // On Web, the browser calls our function when it's ready (60 FPS)
  emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
  // On Desktop, we still manage our own loop
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    UpdateDrawFrame();
  }
#endif

  // 2. Cleanup
  UnloadRenderTexture(gridTexture);
  CloseWindow();
  return 0;
}