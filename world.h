/*
world.h file
Author: Joshua Torres (handling game environment)
Should declare everything in the game except for the actual player themselves.
Things like the obstacles, a star power up, an in game timer, and the castle at the end
*/

#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>

// tuning the constants
#define WORLD_MAX_OBSTACLES 32 // this will be the max amount of obstacles on screen at once
#define WORLD_MIN_GAP 22 // and this will be the min amount of columns between obstacles. there must be more the players jump length in the colums
// world min gap has to be bigger than how many columns one player jump covers
#define WORLD_RANDOM_GAP 24 // xtra random columns
#define WORLD_STAR_CHANCE 150 // 1 in n chance each scroll step to spawn a star
#define WORLD_STAR_POWER_MS 6000 // how long the power up lasts in milliseconds.
#define WORLD_CASTLE_DELAY_MS 45000 // the regular play time before the castle appears

// the castle sprite size and where its door is inside the sprite
#define CASTLE_WIDTH 11
#define CASTLE_HEIGHT 7
#define CASTLE_DOOR_OFFSET 5

// color pair numbers used by world.c, working on it
#define WORLD_COLOR_GROUND 20
#define WORLD_COLOR_DIRT 21
#define WORLD_COLOR_ROCK 22
#define WORLD_COLOR_SPIKE 23
#define WORLD_COLOR_BIRD 24
#define WORLD_COLOR_STAR 25
#define WORLD_COLOR_CASTLE 26
#define WORLD_COLOR_FLAG 27

#endif //WORLD_H