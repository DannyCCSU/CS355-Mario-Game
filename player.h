#ifndef PLAYER_H
#define PLAYER_H

#include <ncurses.h>

// Author: Daniel Bifield
// Store Mario's position
typedef struct{
    int x;
    int y;
} Player;

// Initialize Mario's Position
void init_player(Player *player, int x, int y);

// Draw Mario on the screen
void draw_player(Player player);

#endif