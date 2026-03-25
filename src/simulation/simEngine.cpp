/**
 * @file simEngine.cpp
 * @brief Logic for the cellular automata simulation (slime spread).
 */

#include "../../include/simEngine.h"
#include "../../include/slimeTools.h"
#include "raylib.h"
#include <string.h> // For memcpy

/**
 * @brief Updates the grid state based on cellular automata rules.
 * 
 * Rules:
 * 1. SOURCE_SLIME has a 40% chance to spread to adjacent CLEAN tiles.
 * 2. SLIME has a 15% chance to spread to adjacent CLEAN tiles.
 * 3. Any type of spreading slime can infect adjacent WEAK_WALL tiles, turning them into SOURCE_SLIME.
 * 4. SLIME has a 35% chance to age into WEAK_SLIME after spreading.
 * 5. Uses double-buffering (memcpy) to ensure all cells update based on the same snapshot.
 * 
 * @param world The CellularWorld instance to update.
 */
void update_simulation_rules(CellularWorld &world) {
  // Double buffering: Create a copy of the current state
  Tile next_grid[GRID_SIZE * GRID_SIZE];
  memcpy(next_grid, world.grid, sizeof(Tile) * (GRID_SIZE * GRID_SIZE));

  for (int y = 0; y < GRID_SIZE; y++) {
    for (int x = 0; x < GRID_SIZE; x++) {
      int index = world.GetIndex(x, y);
      TileState current_state = world.grid[index].state;

      // Only SOURCE_SLIME and SLIME can spread
      if (current_state == TileState::SOURCE_SLIME ||
          current_state == TileState::SLIME) {

        // Determine spread probability based on state
        // 40% for source, 15% for normal
        int spread_chance =
            (current_state == TileState::SOURCE_SLIME) ? 40 : 15;

        // Possible neighbor offsets (Von Neumann neighborhood)
        int dx[] = {0, 0, 1, -1};
        int dy[] = {1, -1, 0, 0};

        for (int i = 0; i < 4; i++) {
          int nx = x + dx[i];
          int ny = y + dy[i];

          // Boundary check
          if (world.IsValid(nx, ny)) {
            int n_index = world.GetIndex(nx, ny);

            // Spread to CLEAN tiles
            if (world.grid[n_index].state == TileState::CLEAN) {
              if (GetRandomValue(1, 100) <= spread_chance) {
                next_grid[n_index].state = TileState::SLIME;
              }
            }
            // Infect Weak Walls
            if (world.grid[n_index].state == TileState::WEAK_WALL)
              next_grid[n_index].state = TileState::SOURCE_SLIME;
          }
        }

        // Aging logic: SLIME has a 35% chance to become WEAK_SLIME after
        // spreading
        if (current_state == TileState::SLIME) {
          if (GetRandomValue(1, 100) <= 35) {
            next_grid[index].state = TileState::WEAK_SLIME;
          }
        }
      }
    }
  }

  // Apply next state to current grid
  memcpy(world.grid, next_grid, sizeof(Tile) * (GRID_SIZE * GRID_SIZE));
  world.isDirty = true; // Signal for RenderTexture re-draw
}

