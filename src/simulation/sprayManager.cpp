/**
 * @file sprayManager.cpp
 * @brief Manages the water spray mechanics, particle systems, and collision impact.
 */

#include "../../include/sprayManager.h"
#include "raymath.h"
#include <vector>

/**
 * @brief Represents an individual water particle in the spray system.
 */
struct SprayParticle {
  Vector2 pos;    ///< Starting position on the grid.
  Vector2 target; ///< Calculated impact target on the grid.
  float t;        ///< Normalized time along the trajectory (0.0 to 1.0).
  bool active;    ///< If true, the particle is currently moving.
};

// --- INTERNAL DATA ---
static std::vector<SprayParticle> particles;

// --- PRIVATE HELPERS ---

/**
 * @brief Emits a new water particle from the player's position towards their aim direction.
 * 
 * Performs ray-casting to determine where the particle will impact (the first wall hit or max distance).
 * Manages water consumption and dynamic firing rates.
 * @param player The Player instance emitting the spray.
 * @param world The CellularWorld instance for ray-cast collision checks.
 */
static void emit_particle(Player &player, CellularWorld &world) {
  // Check if we can emit based on timer
  if (player.sprayTimer < player.sprayDelay)
    return;

  player.sprayTimer = 0.0f; // Reset timer

  // Maximum distance scaled by hose pressure (sprayCharge)
  float maxDist = player.sprayCharge * 3.0f; // Max 3 cells
  Vector2 startPos = {(float)player.gridX, (float)player.gridY};
  Vector2 targetPos = {startPos.x + player.aimDir.x * maxDist,
                       startPos.y + player.aimDir.y * maxDist};

  // Ray-cast to detect walls and truncate target
  float stepSize = 0.2f;
  for (float d = 0; d <= maxDist; d += stepSize) {
    int cx = (int)round(startPos.x + player.aimDir.x * d);
    int cy = (int)round(startPos.y + player.aimDir.y * d);

    if (world.IsValid(cx, cy)) {
      TileState s = world.grid[world.GetIndex(cx, cy)].state;
      if (s == TileState::WALL || s == TileState::WEAK_WALL) {
        targetPos = {(float)cx, (float)cy};
        break;
      }
    }
  }

  particles.push_back({startPos, targetPos, 0.0f, true});

  // Deplete water resource
  player.waterLevel -= 0.5f;

  // Dynamic spray delay based on water level (Hose starts sputtering when low)
  if (player.waterLevel < 50.0f) {
    player.sprayDelay = 0.10f; // Slow down
  } else {
    player.sprayDelay = 0.05f; // Standard fast rate
  }

  // Handle empty tank penalty
  if (player.waterLevel <= 0.0f) {
    player.waterLevel = 0.0f;
    player.isSpraying = false;
    player.sprayCharge = 0.0f;
    player.sprayDelay = 0.2f; // Refill cooldown penalty
  }
}

/**
 * @brief Handles logic when a particle impacts a tile.
 * 
 * Cleans slime at the impact point and has a chance to splash adjacent tiles.
 * @param target The grid position of the impact.
 * @param world The CellularWorld instance to modify.
 */
static void handle_impact(Vector2 target, CellularWorld &world) {
  int tx = (int)round(target.x);
  int ty = (int)round(target.y);

  if (!world.IsValid(tx, ty))
    return;

  int index = world.GetIndex(tx, ty);
  TileState &state = world.grid[index].state;

  // Direct Hit Logic: Cleans any slime type
  if (state == TileState::SLIME || state == TileState::WEAK_SLIME ||
      state == TileState::SOURCE_SLIME) {
    state = TileState::CLEAN;
    world.isDirty = true;
  }

  // Splash/Probability Brush: 30% chance to clean neighbors
  int dx[] = {0, 0, 1, -1};
  int dy[] = {1, -1, 0, 0};
  for (int i = 0; i < 4; i++) {
    int nx = tx + dx[i];
    int ny = ty + dy[i];
    if (world.IsValid(nx, ny)) {
      if (GetRandomValue(1, 100) <= 30) {
        TileState &n_state = world.grid[world.GetIndex(nx, ny)].state;
        if (n_state == TileState::SLIME || n_state == TileState::WEAK_SLIME) {
          n_state = TileState::CLEAN;
          world.isDirty = true;
        }
      }
    }
  }
}

/**
 * @brief Removes inactive particles from the global particle vector to free memory.
 */
static void cleanup_particles() {
  for (auto it = particles.begin(); it != particles.end();) {
    if (!it->active)
      it = particles.erase(it);
    else
      ++it;
  }
}

// --- PUBLIC INTERFACE ---

/**
 * @brief Updates the spray system logic.
 * 
 * 1. Handles emission of new particles based on player state.
 * 2. Advances movement of existing particles.
 * 3. Triggers impact logic for finished trajectories.
 * 4. Cleans up stale memory.
 * @param player The Player instance.
 * @param world The CellularWorld instance.
 * @param delta_time Time since the last frame.
 */
void update_spray(Player &player, CellularWorld &world, float delta_time) {
  // 1. Emission
  if (player.isSpraying)
    emit_particle(player, world);

  // 2. Movement & Lifecycle
  for (auto &p : particles) {
    if (!p.active)
      continue;

    p.t += delta_time * 2.5f; // Velocity of the projectile
    if (p.t >= 1.0f) {
      p.t = 1.0f;
      p.active = false;
      handle_impact(p.target, world);
    }
  }

  // 3. Memory Management
  cleanup_particles();
}

/**
 * @brief Renders the visual representation of spray particles.
 * 
 * Uses a parabolic arch formula to calculate height, giving the illusion of depth.
 * Draws a shadow on the floor and the blue projectile in the air.
 */
void draw_spray() {
  for (const auto &p : particles) {
    // Parabolic trajectory formula for visual height: h = 20 * (4 * t * (1-t))
    float height = 20.0f * (4.0f * p.t * (1.0f - p.t));

    Vector2 worldStart = {p.pos.x * TILE_SIZE + TILE_SIZE / 2,
                          p.pos.y * TILE_SIZE + TILE_SIZE / 2};
    Vector2 worldEnd = {p.target.x * TILE_SIZE + TILE_SIZE / 2,
                        p.target.y * TILE_SIZE + TILE_SIZE / 2};
    Vector2 currentPos = Vector2Lerp(worldStart, worldEnd, p.t);

    DrawCircleV(currentPos, 3, Fade(BLUE, 0.3f));                // Shadow
    DrawCircleV({currentPos.x, currentPos.y - height}, 5, BLUE); // Projectile
  }
}