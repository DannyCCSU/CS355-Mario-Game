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

// Author: Joshua Torres. Time: 11:30pm
void world_init_colors(void)
// should create the color pairs world.c draws with. call once after start_color() in main.c. Does nothing on terminals without color. 
{
    if (!has_colors()) {
        return;
    }
    if (WORLD_BACKGROUND == -1) {
        use_default_colors();
    }
    init_pair(WORLD_COLOR_GROUND, COLOR_GREEN, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_DIRT, COLOR_YELLOW, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_ROCK, COLOR_WHITE, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_SPIKE, COLOR_RED, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_BIRD, COLOR_MAGENTA, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_STAR, COLOR_YELLOW, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_CASTLE, COLOR_WHITE, WORLD_BACKGROUND);
    init_pair(WORLD_COLOR_FLAG, COLOR_GREEN, WORLD_BACKGROUND);
}

/*
advances the real time timers: the total playtime, the star powerup countdown, and makes the castle appear once 
enough time has passed. Call every frame with the milliseconds since the last call, only while the game is running
so pausing stops the timers.
*/
void world_update_timers(World *world, long deltaMs) {
    world->elapsedMs += deltaMs;

    if (world->starPowerRemainingMs > 0) {
        world->starPowerRemainingMs -= deltaMs;
        if (world->starPowerRemainingMs < 0) {
            world->starPowerRemainingMs = 0;
        }
    }

    if (!world->isCastleVisible && world->elapsedMs >= world->castleDelayMs) {
        world->isCastleVisible = true;
        world->castleX = world->screenWidth + 4; //just off the right edge
    }
}

// returns an unused obstacle slot, or NULL if every slot is in use at the time
static Obstacle *find_free_obstacle(World *world) {
    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        if (!world->obstacles[index].isActive) {
            return &world->obstacles[index];
        }
    }
    return NULL;
}

// Obstacle generation, should create a random obstacle right past the right edge of the screen so it'll scroll into view
static void spawn_obstacle(World *world) {
    Obstacle *obstacle = find_free_obstacle(world);
    if (obstacle == NULL) {
        return;
    }

    int standingRow = world->groundRow - 1; // the row right above the ground
    int roll = random_between(0, 99);

    obstacle->isActive = true;
    obstacle->x = world->screenWidth;

    if (roll < 35) {
        obstacle->type = OBSTACLE_ROCK;
        obstacle->width = random_between(1, 2);
        obstacle->bottomRow = standingRow;
        obstacle->topRow = standingRow - random_between(0, 1); // 1-2 tall
    } else if (roll < 60) {
        obstacle->type = OBSTACLE_SPIKE;
        obstacle->width = random_between(1, 3);
        obstacle->bottomRow = standingRow;
        obstacle->topRow = standingRow;
    } else if (roll < 80) {
        obstacle->type = OBSTACLE_PIT;
        obstacle->width = random_between (2, 4);
        obstacle->bottomRow = world->groundRow;
        obstacle->topRow = world->groundRow;
    } else {
        // birds fly just above the head of a 2-row tall standing player
        obstacle->type = OBSTACLE_BIRD;
        obstacle->width = 2;
        obstacle->bottomRow = standingRow - random_between(2, 3);
        obstacle->topRow = obstacle->bottomRow;
    } 
}