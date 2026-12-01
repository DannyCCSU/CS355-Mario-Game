/*
world.c file
Author: Joshua Torres (handling game environment)
This file implements the game environment: obstacle generation, positioning and movement.
Should also handle the random star generation, the star collection and following power up timer.
Castle generation as well, and drawing all of it with ncurses. Everything involving the player will be in player.c and player.h
*/
#include "world.h"

#include <ncurses.h>
#include <stdlib.h>
#include <string.h>

