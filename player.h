#ifndef PLAYER_H
#define PLAYER_H

#define MARIO_HEIGHT 16
#define MARIO_WIDTH 12

#include <ncurses.h>
#include <stdbool.h>

// Author: Daniel Bifield
// Store Mario's position
typedef struct{
    int x;
    int y;
    int groundY;
    int velocityY;
    bool isJumping;
} Player;

// Initialize Mario's Position
void init_player(Player *player, int x, int y);

// Draw Mario on the screen
void draw_player(Player player);

// Initialize Mario's colors
void init_player_colors(void);

// Move Mario horizontally across the screen
void move_player(Player *player, int direction);

// Make Mario jump if he is on the ground
void player_jump(Player *player);

// Update Mario's vertical position and apply the gravity to bring him back down
void update_player(Player *player);

#endif