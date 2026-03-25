#ifndef SPRAY_MANAGER_H
#define SPRAY_MANAGER_H

#include "slimeTools.h"

void update_spray(Player &player, Tile grid[GRID_SIZE * GRID_SIZE],
                  float delta_time);
void draw_spray();

#endif
