#include "../../include/simEngine.h"
#include "../../include/slimeTools.h"
#include "raylib.h"
#include <string.h> // For memcpy

void update_simulation(Tile grid[GRID_SIZE * GRID_SIZE]) {
  static double last_update_time = 0.0;
  double current_time = GetTime();

  // Perform simulation update every 1 second
  if (current_time - last_update_time >= 1.0) {
    last_update_time = current_time;

    // Double buffering: Create a copy of the current state
    Tile next_grid[GRID_SIZE * GRID_SIZE];
    memcpy(next_grid, grid, sizeof(Tile) * (GRID_SIZE * GRID_SIZE));

    for (int y = 0; y < GRID_SIZE; y++) {
      for (int x = 0; x < GRID_SIZE; x++) {
        int index = y * GRID_SIZE + x;
        TileState current_state = grid[index].state;

        // Only SOURCE_SLIME and SLIME can spread
        if (current_state == TileState::SOURCE_SLIME ||
            current_state == TileState::SLIME) {

          // Determine spread probability based on state
          // 40% for source, 15% for normal
          int spread_chance =
              (current_state == TileState::SOURCE_SLIME) ? 40 : 15;

          // Possible neighbor offsets (Von Neumann neighborhood)
          // Here we only check up, down, left, right for each slime or source
          int dx[] = {0, 0, 1, -1};
          int dy[] = {1, -1, 0, 0};

          for (int i = 0; i < 4; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];

            // Boundary check
            if (nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE) {
              int n_index = ny * GRID_SIZE + nx;

              // Spread to CLEAN tiles
              if (grid[n_index].state == TileState::CLEAN) {
                if (GetRandomValue(1, 100) <= spread_chance) {
                  next_grid[n_index].state = TileState::SLIME;
                }
              }
              if (grid[n_index].state == TileState::WEAK_WALL)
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
    memcpy(grid, next_grid, sizeof(Tile) * (GRID_SIZE * GRID_SIZE));
  }
}
