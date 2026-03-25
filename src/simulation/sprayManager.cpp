#include "sprayManager.h"
#include "raymath.h"
#include <vector>

struct SprayParticle {
  Vector2 pos;
  Vector2 target;
  float t; // Time from 0 to 1
  bool active;
};

// --- INTERNAL DATA ---
static std::vector<SprayParticle> particles;

// --- PRIVATE HELPERS ---

static void emit_particle(Player &player, Tile grid[]) {
  float maxDist = player.sprayCharge * 3.0f; // Max 3 cells
  Vector2 startPos = {(float)player.gridX, (float)player.gridY};
  Vector2 targetPos = {startPos.x + player.aimDir.x * maxDist,
                       startPos.y + player.aimDir.y * maxDist};

  // Ray-cast to detect walls
  float stepSize = 0.2f; // Check every 0.2 cells for collision
  for (float d = 0; d <= maxDist; d += stepSize) {
    int cx = (int)round(startPos.x + player.aimDir.x * d);
    int cy = (int)round(startPos.y + player.aimDir.y * d);

    if (cx >= 0 && cx < GRID_SIZE && cy >= 0 && cy < GRID_SIZE) {
      TileState s = grid[cy * GRID_SIZE + cx].state;
      if (s == TileState::WALL || s == TileState::WEAK_WALL) {
        targetPos = {(float)cx, (float)cy};
        break;
      }
    }
  }

  particles.push_back({startPos, targetPos, 0.0f, true});

  // Deplete water
  player.waterLevel -= 0.5f;
  if (player.waterLevel < 50.0f) {
    player.sprayDelay = 0.5f;
  }
  if (player.waterLevel < 0.0f) {
    player.waterLevel = 0.0f;
    player.isSpraying = false;
    player.sprayCharge = 0.0f;
    player.sprayDelay = 0.7f;
  }
}

static void handle_impact(Vector2 target, Tile grid[]) {
  int tx = (int)round(target.x);
  int ty = (int)round(target.y);

  if (tx < 0 || tx >= GRID_SIZE || ty < 0 || ty >= GRID_SIZE)
    return;

  int index = ty * GRID_SIZE + tx;
  TileState &state = grid[index].state;

  // Direct Hit Logic
  if (state == TileState::SLIME || state == TileState::WEAK_SLIME ||
      state == TileState::SOURCE_SLIME) {
    state = TileState::CLEAN;
  }

  // Splash/Probability Brush (30% chance to wet neighbors)
  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};
  for (int i = 0; i < 4; i++) {
    int nx = tx + dx[i];
    int ny = ty + dy[i];
    if (nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE) {
      if (GetRandomValue(1, 100) <= 30) {
        TileState &n_state = grid[ny * GRID_SIZE + nx].state;
        if (n_state == TileState::SLIME || n_state == TileState::WEAK_SLIME) {
          n_state = TileState::CLEAN;
        }
      }
    }
  }
}

static void cleanup_particles() {
  for (auto it = particles.begin(); it != particles.end();) {
    if (!it->active)
      it = particles.erase(it);
    else
      ++it;
  }
}

// --- PUBLIC INTERFACE ---

void update_spray(Player &player, Tile grid[GRID_SIZE * GRID_SIZE],
                  float delta_time) {
  // 1. Emission
  if (player.isSpraying)
    emit_particle(player, grid);

  // 2. Movement & Lifecycle
  for (auto &p : particles) {
    if (!p.active)
      continue;

    p.t += delta_time * 2.0f; // Velocity
    if (p.t >= 1.0f) {
      p.t = 1.0f;
      p.active = false;
      handle_impact(p.target, grid);
    }
  }

  // 3. Memory Management
  cleanup_particles();
}

void draw_spray() {
  for (const auto &p : particles) {
    // Calculate visuals using the parabolic arch formula
    float height = 20.0f * (4.0f * p.t * (1.0f - p.t));

    Vector2 worldStart = {p.pos.x * TILE_SIZE + TILE_SIZE / 2,
                          p.pos.y * TILE_SIZE + TILE_SIZE / 2};
    Vector2 worldEnd = {p.target.x * TILE_SIZE + TILE_SIZE / 2,
                        p.target.y * TILE_SIZE + TILE_SIZE / 2};
    Vector2 currentPos = Vector2Lerp(worldStart, worldEnd, p.t);

    // Draw Shadow
    DrawCircleV(currentPos, 3, Fade(BLUE, 0.3f));
    // Draw Projectile
    DrawCircleV({currentPos.x, currentPos.y - height}, 5, BLUE);
  }
}