// Contains helper functions for slime simulation.
#ifndef SLIME_TOOLS_H
#define SLIME_TOOLS_H

#include "raylib.h"

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 800;
const int GRID_SIZE = 40; // 20x20 grid
const int TILE_SIZE = SCREEN_WIDTH / GRID_SIZE;

enum class TileState {
  CLEAN,
  SOURCE_SLIME, // highest chance to spread
  SLIME,        // lesser chance to spread
  WEAK_SLIME,   // no spread
  WALL,         // unwalkable
  HARDFLOOR,    // unslimeable
  WEAK_WALL     // breakable / can be turned into source slime
};

enum class AreaType { NONE, ROOM, CORRIDOR };

struct Tile {
  TileState state;
  float slimeDecayTimer; // Essential for the "Every 1 second" load
  AreaType area;
};

// --- NEW ENCAPSULATION ---

struct CellularWorld {
  Tile grid[GRID_SIZE * GRID_SIZE];
  bool isDirty = true; // For RenderTexture optimization

  inline int GetIndex(int x, int y) const { return y * GRID_SIZE + x; }
  inline bool IsValid(int x, int y) const {
    return x >= 0 && x < GRID_SIZE && y >= 0 && y < GRID_SIZE;
  }
};

struct SimulationState {
  double lastUpdateTime = 0.0;
  float tickRate = 1.0f; // Seconds per tick
  bool isPaused = false;
};

struct Player {
  int gridX;
  int gridY;
  Vector2 aimDir;
  float sprayCharge;
  bool isSpraying;
  float moveTimer = 0.0f;
  float moveDelay = 0.15f; // Seconds between grid steps
  float waterLevel = 100.0f;
  float sprayTimer = 0.0f;  // Timer for spraying
  float sprayDelay = 0.05f; // Emit every 0.05s
};

#endif