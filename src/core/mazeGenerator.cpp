#include "mazeGenerator.h"
#include <algorithm>
#include <random>
#include <stack>
#include <vector>

// --- PRIVATE HELPERS ---

// Encapsulate the random engine to avoid re-initializing every call
static std::mt19937 &get_rng() {
  static std::random_device rd;
  static std::mt19937 g(rd());
  return g;
}

void clear_grid(Tile grid[]) {
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    grid[i].state = TileState::WALL;
    grid[i].area = AreaType::NONE;
  }
}

void carve_area(Tile grid[], int x, int y, int w, int h, TileState state,
                AreaType area) {
  for (int j = y; j < y + h; j++) {
    for (int i = x; i < x + w; i++) {
      if (i > 0 && i < GRID_SIZE - 1 && j > 0 && j < GRID_SIZE - 1) {
        grid[j * GRID_SIZE + i].state = state;
        grid[j * GRID_SIZE + i].area = area;
      }
    }
  }
}

struct Cell {
  int x, y;
};

// --- MODULES ---

void place_random_rooms(Tile grid[], int count) {
  for (int r = 0; r < count; r++) {
    int w = GetRandomValue(3, 9); // width of the room
    int h = GetRandomValue(3, 9); // height of the room
    // rx and ry avoid the border
    int rx = GetRandomValue(1, GRID_SIZE - w - 1); // x position of the room
    int ry = GetRandomValue(1, GRID_SIZE - h - 1); // y position of the room
    carve_area(grid, rx, ry, w, h, TileState::CLEAN, AreaType::ROOM);
  }
}

void backtracker_step(Tile grid[], std::stack<Cell> &stack) {
  if (stack.empty())
    return;

  Cell current = stack.top();
  std::vector<Cell> neighbors;
  int dx[] = {0, 0, 3, -3};
  int dy[] = {3, -3, 0, 0};

  for (int i = 0; i < 4; i++) {
    int nx = current.x + dx[i];
    int ny = current.y + dy[i];

    if (nx > 0 && nx < GRID_SIZE - 2 && ny > 0 && ny < GRID_SIZE - 2) {
      if (grid[ny * GRID_SIZE + nx].state == TileState::WALL) {
        neighbors.push_back({nx, ny});
      }
    }
  }

  if (!neighbors.empty()) {
    std::shuffle(neighbors.begin(), neighbors.end(), get_rng());
    Cell next = neighbors[0];

    // 1. Carve the destination 2x2 block
    carve_area(grid, next.x, next.y, 2, 2, TileState::CLEAN, AreaType::CORRIDOR);

    // 2. Carve the bridge connecting current to next
    int bx = (next.x + current.x) / 2;
    int by = (next.y + current.y) / 2;
    // Adjust for 2-wide bridge logic
    if (next.x != current.x)
      carve_area(grid, bx, current.y, 2, 2, TileState::CLEAN,
                 AreaType::CORRIDOR);
    else
      carve_area(grid, current.x, by, 2, 2, TileState::CLEAN,
                 AreaType::CORRIDOR);

    stack.push(next);
  } else {
    stack.pop();
  }
}

static void remove_small_wall_islands(Tile grid[], int minSize) {
  std::vector<bool> visited(GRID_SIZE * GRID_SIZE, false);

  for (int y = 1; y < GRID_SIZE - 1; y++) {
    for (int x = 1; x < GRID_SIZE - 1; x++) {
      int idx = y * GRID_SIZE + x;

      // If it's a wall we haven't checked yet
      if ((grid[idx].state == TileState::WALL ||
           grid[idx].state == TileState::WEAK_WALL) &&
          !visited[idx]) {

        // Find all connected wall tiles that we consider an island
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

          // Check 4 neighbors
          int dx[] = {0, 0, 1, -1};
          int dy[] = {1, -1, 0, 0};
          for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            int nIdx = ny * GRID_SIZE + nx;

            if (nx > 0 && nx < GRID_SIZE - 1 && ny > 0 && ny < GRID_SIZE - 1) {
              if (!visited[nIdx] &&
                  (grid[nIdx].state == TileState::WALL ||
                   grid[nIdx].state == TileState::WEAK_WALL)) {
                visited[nIdx] = true;
                q.push(nIdx);
              }
            }
          }
        }

        // If the island is smaller than our threshold, vanish it
        if ((int)islandIndices.size() <= minSize) {
          for (int index : islandIndices) {
            grid[index].state = TileState::HARDFLOOR;
            carve_area(grid, index % GRID_SIZE - 1, index / GRID_SIZE - 1, 3, 3,
                       TileState::HARDFLOOR, AreaType::NONE);
          }
        }
      }
    }
  }
}

// --- MAIN INTERFACE ---

void generate_maze(Tile grid[GRID_SIZE * GRID_SIZE]) {
  clear_grid(grid);

  // Step 1: Decorative/Structural elements
  place_random_rooms(grid, GetRandomValue(7, 15)); // rooms between 5 and 15

  // Step 2: Main Algorithm
  std::stack<Cell> stack;
  Cell start = {1, 1};
  carve_area(grid, start.x, start.y, 2, 2, TileState::CLEAN, AreaType::CORRIDOR);
  stack.push(start);

  while (!stack.empty()) {
    backtracker_step(grid, stack);
  }

  // Step 3: Post-processing

  // Detect and turn isolated walls into floor if they are not
  // connected to any other wall up to a 3x3 area
  remove_small_wall_islands(grid, 9);

  // Turn some remaining walls into weak walls
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    if (grid[i].state == TileState::WALL && GetRandomValue(1, 100) <= 5) {
      grid[i].state = TileState::WEAK_WALL;
    }
  }

  // Place slimes where there is no wall or hardfloor
  for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
    if (grid[i].state == TileState::CLEAN && GetRandomValue(1, 100) <= 5) {
      grid[i].state = TileState::SOURCE_SLIME;
    }
  }
}
