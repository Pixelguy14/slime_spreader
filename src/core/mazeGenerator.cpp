/**
 * @file mazeGenerator.cpp
 * @brief Implementation of the maze generation algorithms including rooms and thick corridors.
 */

#include "../../include/mazeGenerator.h"
#include <algorithm>
#include <random>
#include <stack>
#include <vector>

// --- PRIVATE HELPERS ---

/**
 * @brief Provides a static thread-safe Mersenne Twister random number generator.
 * @return Reference to the MT19937 generator.
 */
static std::mt19937 &get_rng() {
  static std::random_device rd;
  static std::mt19937 g(rd());
  return g;
}

/**
 * @brief Resets the cellular world to a default wall state.
 * @param world The CellularWorld instance to clear.
 */
void clear_world(CellularWorld &world) {
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    world.grid[i].state = TileState::WALL;
    world.grid[i].area = AreaType::NONE;
  }
}

/**
 * @brief Carves an area into the grid with a specific tile state and area type.
 * @param world The CellularWorld instance.
 * @param x Top-left X coordinate.
 * @param y Top-left Y coordinate.
 * @param w Width of the area.
 * @param h Height of the area.
 * @param state The TileState to apply.
 * @param area The AreaType to apply.
 */
void carve_area(CellularWorld &world, int x, int y, int w, int h,
                TileState state, AreaType area) {
  for (int j = y; j < y + h; j++) {
    for (int i = x; i < x + w; i++) {
      if (world.IsValid(i, j) && i > 0 && i < GRID_SIZE - 1 && j > 0 &&
          j < GRID_SIZE - 1) {
        int idx = world.GetIndex(i, j);
        world.grid[idx].state = state;
        world.grid[idx].area = area;
      }
    }
  }
}

/**
 * @brief Represents a single cell coordinate for the backtracking algorithm.
 */
struct Cell {
  int x, y;
};

// --- MODULES ---

/**
 * @brief Places a specified number of randomly sized rooms within the world.
 * @param world The CellularWorld instance.
 * @param count Number of rooms to attempt to place.
 */
void place_random_rooms(CellularWorld &world, int count) {
  for (int r = 0; r < count; r++) {
    int w = GetRandomValue(3, 9);
    int h = GetRandomValue(3, 9);
    int rx = GetRandomValue(1, GRID_SIZE - w - 1);
    int ry = GetRandomValue(1, GRID_SIZE - h - 1);
    carve_area(world, rx, ry, w, h, TileState::CLEAN, AreaType::ROOM);
  }
}

/**
 * @brief Performs a single step of the Recursive Backtracker algorithm.
 * 
 * Uses 2x2 thick carving logic to ensure paths are easily navigable and visually distinct.
 * @param world The CellularWorld instance.
 * @param stack The recursion stack for the backtracker.
 */
void backtracker_step(CellularWorld &world, std::stack<Cell> &stack) {
  if (stack.empty())
    return;

  Cell current = stack.top();
  std::vector<Cell> neighbors;
  // Jump 3 cells to ensure enough space for thick paths and wall boundaries
  int dx[] = {0, 0, 3, -3};
  int dy[] = {3, -3, 0, 0};

  for (int i = 0; i < 4; i++) {
    int nx = current.x + dx[i];
    int ny = current.y + dy[i];

    if (world.IsValid(nx, ny) && nx > 0 && nx < GRID_SIZE - 2 && ny > 0 &&
        ny < GRID_SIZE - 2) {
      if (world.grid[world.GetIndex(nx, ny)].state == TileState::WALL) {
        neighbors.push_back({nx, ny});
      }
    }
  }

  if (!neighbors.empty()) {
    std::shuffle(neighbors.begin(), neighbors.end(), get_rng());
    Cell next = neighbors[0];

    // Carve 2x2 target area
    carve_area(world, next.x, next.y, 2, 2, TileState::CLEAN,
               AreaType::CORRIDOR);

    // Carve 2x2 bridge between current and next
    int bx = (next.x + current.x) / 2;
    int by = (next.y + current.y) / 2;
    if (next.x != current.x)
      carve_area(world, bx, current.y, 2, 2, TileState::CLEAN,
                 AreaType::CORRIDOR);
    else
      carve_area(world, current.x, by, 2, 2, TileState::CLEAN,
                 AreaType::CORRIDOR);

    stack.push(next);
  } else {
    stack.pop();
  }
}

/**
 * @brief Post-processing step to remove small isolated wall segments.
 * 
 * This hardens isolated pillars or small wall clusters into structural 'hardfloor'
 * to avoid messy simulation artifacts.
 * @param world The CellularWorld instance.
 * @param minSize Minimum number of connected wall tiles to keep a wall island.
 */
static void remove_small_wall_islands(CellularWorld &world, int minSize) {
  std::vector<bool> visited(GRID_SIZE * GRID_SIZE, false);

  for (int y = 1; y < GRID_SIZE - 1; y++) {
    for (int x = 1; x < GRID_SIZE - 1; x++) {
      int idx = world.GetIndex(x, y);

      if ((world.grid[idx].state == TileState::WALL ||
           world.grid[idx].state == TileState::WEAK_WALL) &&
          !visited[idx]) {

        std::vector<int> islandIndices;
        std::stack<int> q;

        q.push(idx);
        visited[idx] = true;

        while (!q.empty()) {
          int curr = q.top();
          q.pop();
          islandIndices.push_back(curr);

          int cx = curr % GRID_SIZE;
          int cy = curr / GRID_SIZE;

          int dx[] = {0, 0, 1, -1};
          int dy[] = {1, -1, 0, 0};
          for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (world.IsValid(nx, ny) && nx > 0 && nx < GRID_SIZE - 1 &&
                ny > 0 && ny < GRID_SIZE - 1) {
              int nIdx = world.GetIndex(nx, ny);
              if (!visited[nIdx] &&
                  (world.grid[nIdx].state == TileState::WALL ||
                   world.grid[nIdx].state == TileState::WEAK_WALL)) {
                visited[nIdx] = true;
                q.push(nIdx);
              }
            }
          }
        }

        if ((int)islandIndices.size() <= minSize) {
          for (int index : islandIndices) {
            world.grid[index].state = TileState::HARDFLOOR;
            carve_area(world, index % GRID_SIZE - 1, index / GRID_SIZE - 1, 3,
                       3, TileState::HARDFLOOR, AreaType::NONE);
          }
        }
      }
    }
  }
}

// --- MAIN INTERFACE ---

/**
 * @brief Orchestrates the full maze generation sequence.
 * 1. Clears world.
 * 2. Seeds random rooms.
 * 3. Builds corridor network using thick-path Recursive Backtracker.
 * 4. Cleans up wall artifacts.
 * 5. Seeds interactable tiles (Weak Walls and Slime Sources).
 * @param world The CellularWorld to generate.
 */
void generate_maze(CellularWorld &world) {
  clear_world(world);

  place_random_rooms(world, GetRandomValue(7, 15));

  std::stack<Cell> stack;
  Cell start = {1, 1};
  carve_area(world, start.x, start.y, 2, 2, TileState::CLEAN,
             AreaType::CORRIDOR);
  stack.push(start);

  while (!stack.empty()) {
    backtracker_step(world, stack);
  }

  remove_small_wall_islands(world, 9);

  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    if (world.grid[i].state == TileState::WALL && GetRandomValue(1, 100) <= 5) {
      world.grid[i].state = TileState::WEAK_WALL;
    }
    if (world.grid[i].state == TileState::CLEAN &&
        GetRandomValue(1, 100) <= 5) {
      world.grid[i].state = TileState::SOURCE_SLIME;
    }
  }
  world.isDirty = true;
}

