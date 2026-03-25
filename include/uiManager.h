// Contains input and rendering interface
#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "slimeTools.h"

void draw_world_tiles(const CellularWorld &world);
void draw_player(const Player &player);
void handle_input(const CellularWorld &world, Player& player);
void update_player_resources(Player& player, float dt);
void draw_ui(CellularWorld& world, Player& player, const SimulationState& sim);

#endif