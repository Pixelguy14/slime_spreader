// Contains input and rendering interface
#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "slimeTools.h"

void draw_grid(const Tile grid[GRID_SIZE * GRID_SIZE], Player player);
void handle_input(Tile grid[GRID_SIZE * GRID_SIZE], Player& player);
void draw_ui(Tile grid[GRID_SIZE * GRID_SIZE], Player& player);

#endif