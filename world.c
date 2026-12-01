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

/* Castle sprite: CASTLE_HEIGHT rows of CASTLE_WIDTH characters. */
static const char *const CASTLE_SPRITE[CASTLE_HEIGHT] = {
    "    |>     ",
    "    |      ",
    "[]_[]_[]_[]",
    "|         |",
    "|   ___   |",
    "|  |   |  |",
    "|__|   |__|"
};

/* Returns a random integer in the inclusive range [low, high]. */
static int random_between(int low, int high)
{
    return low + rand() % (high - low + 1);
}

/* True if the row ranges [aTop, aBottom] and [bTop, bBottom] overlap. */
static bool rows_overlap(int aTop, int aBottom, int bTop, int bBottom)
{
    return aTop <= bBottom && bTop <= aBottom;
}