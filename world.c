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

// author: joshua torres
//This section will reset the world to the start-of-game state. No obstacles, no star, no castle, timers at zero.

void world_init(World *world, int screenWidth, int groundRow, long castleDelayMs) {
    world->screenWidth = screenWidth;
    world->groundRow = groundRow;
    world->distance = 0;
    world->elapsedMs = 0;
    world->castleDelayMs = castleDelayMs;

    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        world->obstacles[index].isActive = false;
    }
    world->stepsUntilNextObstacle = 10;
    world->obstaclesSmashed = 0;

    world->isStarVisible = false;
    world->starX = 0;
    world->starRow = 0;
    world->starPowerRemainingMs = 0;
    world->starsCollected = 0;

    world->isCastleVisible = false;
    world->castleX = 0;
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

/*
author: joshua torres
random star generation: occasionally places a star off the right side, high enough
that the player has to jump to grab it. There wont be a star while one is on screen,
while the star is active, or once the castle shows.
*/

static void maybe_spawn_star(World *world) {
    if (world->isStarVisible || world_has_star_power(world) || world->isCastleVisible) {
        return;
    }
    
    if (random_between(1, WORLD_STAR_CHANCE) != 1) {
        return;
    }
    world->isStarVisible = true;
    world->starX = world->screenWidth;
    world->starRow = world->groundRow - 1 - random_between (3, 5);
}

/*
author: joshus torres
obstacle / star / castle movement: shifts every world object one column left 
(world moves past player at constant speed), removes objects that left the screen and spawns new ones.
main.c calls this once per game step, at the speed chose at the beginning
*/
void world_scroll(World *world) {
    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive) {
            continue;
        }
        obstacle->x--;
        if (obstacle->x + obstacle->width < 0) {
            obstacle->isActive = false;
        }
    }

    if (world->isStarVisible) {
        world->starX--;
        if (world->starX < 0) {
            world->isStarVisible = false;
        }
    }

    if (world->isCastleVisible) {
        world->castleX--;
    }
    
    //stop making obstacles once the castle is coming: so a clear path to the end
    if (!world->isCastleVisible) {
        world->stepsUntilNextObstacle--;
        if (world->stepsUntilNextObstacle <= 0) {
            spawn_obstacle(world);
            world->stepsUntilNextObstacle = WORLD_MIN_GAP + random_between (0, WORLD_RANDOM_GAP);
        }
    }
    maybe_spawn_star(world);

    world->distance++;

}

/*
author: joshua torres
collion helper for player.c, the player occupies column playerX,
rows playerTopRow..playerBottomRow. returns true if the player hit an obstacle
and should lose, the obstacle type is stored in *hitType, which may be NULL. 
With the star power, touched obstacles are smashed instead of losing, and pits he like flies straight over.
*/

bool world_check_obstacle_hit(World *world, int playerX, int playerTopRow, int playerBottomRow, ObstacleType *hitType) {
    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive) {
            continue;
        }
        if (playerX < obstacle->x || playerX > obstacle->x + obstacle->width - 1) {
            continue;
        }

        bool isTouching;
        if (obstacle->type == OBSTACLE_PIT) {
            // only a player standing on the ground falls in
            isTouching = playerBottomRow >= world->groundRow - 1;
        } else {
            isTouching = rows_overlap(playerTopRow, playerBottomRow, obstacle->topRow, obstacle->bottomRow);
        }
        if (!isTouching) {
            continue;
        }

        if (world_has_star_power(world)) {
            if (obstacle->type != OBSTACLE_PIT) {
                obstacle->isActive = false;
                world->obstaclesSmashed++;
            }
            continue;
        }

        if (hitType != NULL) {
            *hitType = obstacle->type;
        }
        return true;
    }
    return false;
}

/*
author: joshua torres
star collection: if the player touches the star, remove it and start the power-up timer. Returns true on the step the star is collected.
*/

bool world_collect_star(World *world, int playerX, int playerTopRow, int playerBottomRow) {
    if (!world->isStarVisible || world->starX != playerX) {
        return false;
    }

    if (!rows_overlap(playerTopRow, playerBottomRow, world->starRow, world->starRow)) {
        return false;
    }
    world->isStarVisible = false;
    world->starPowerRemainingMs = WORLD_STAR_POWER_MS;
    world->starsCollected++;
    return true;
}

// next portion, true while the star powerup timeer is still running
bool world_has_star_power(const World *world) {
    return world->starPowerRemainingMs > 0;
}

//next portion is true once the castle door has reached the player's column. so Win! pretty much
bool world_reached_castle(const World *world, int playerX) {
    return world->isCastleVisible && world->castleX + CASTLE_DOOR_OFFSET <= playerX;
}

// last portion in this section is the text for the game over screen describing what cause the player to die lol
const char *world_obstacle_message(ObstacleType type) {
    switch (type) {
        case OBSTACLE_ROCK: return "You crashed into a rock!";
        case OBSTACLE_SPIKE: return "You poked yourself with spikes!";
        case OBSTACLE_PIT: return "You fallin forever now kid!";
        case OBSTACLE_BIRD: return "How'd you manage to get in this situation!";
    }
    return "You hit an obstacle!";
}

//drawing section now!

/*
author: yours truly the big Joshua Torres, im losing it help me
should draw one character only if it is inside the worlds columns, so objects can slide in and out of the screens edges
*/

static void draw_cell(const World *world, int row, int column, chtype character) {
    if (column < 0 || column >= world->screenWidth || row < 0) {
        return;
    }
    mvaddch(row, column, character);
}

// this part will be true if a pit covers the given column, so used to leave holes in the ground woohoo

static bool column_is_pit(const World *world, int column) {
    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        const Obstacle *obstacle = &world->obstacles[index];
        if (obstacle->isActive && obstacle->type == OBSTACLE_PIT && column >= obstacle->x && column < obstacle->x + obstacle->width) {
            return true;
        }
    }
    return false;
}

/*
this area is to draw the ground line and the dirt under it, with holes for pits, the dirt pattern moves with the world is visible
*/ 

static void draw_ground(const World *world) {
    for (int column = 0; column < world->screenWidth; column++) {
        bool isPit = column_is_pit(world, column);
        long worldColumn = column + world->distance;

        attron(COLOR_PAIR(WORLD_COLOR_GROUND) | A_BOLD);
        draw_cell(world, world->groundRow, column, isPit ? ' ' : '=');
        attroff(COLOR_PAIR(WORLD_COLOR_GROUND) | A_BOLD);

        attron(COLOR_PAIR(WORLD_COLOR_DIRT));
        for (int row = world->groundRow + 1; row < LINES; row++) {
            chtype dirt = ((worldColumn + row) % 4 == 0) ? '.' : ' ';
            draw_cell(world, row, column, isPit ? ' ' : dirt);
        }
    }
}

// this is what draws every obstacle except the pits, im in the pits

static void draw_obstacles(const World *world) {
    
    bool wingsUp = (world->distance / 4) % 2 == 0;  // bird flapping animation

    for (int index =0; index < WORLD_MAX_OBSTACLES; index++) {
        const Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive || obstacle->type == OBSTACLE_PIT) {
            continue;
        }

        int colorPair = WORLD_COLOR_ROCK;
        if (obstacle->type == OBSTACLE_SPIKE) {
            colorPair = WORLD_COLOR_SPIKE;
        } else if (obstacle->type == OBSTACLE_BIRD) {
            colorPair = WORLD_COLOR_BIRD;
        }

        attron(COLOR_PAIR(colorPair) | A_BOLD);
        for (int row = obstacle->topRow; row <= obstacle->bottomRow; row++) {
            for (int offset = 0; offset < obstacle->width; offset++) {
                chtype character = '#';
                if (obstacle->type == OBSTACLE_SPIKE) {
                    character = '^';
                } else if (obstacle->type == OBSTACLE_BIRD) {
                    character = (offset == 0) ? '<' : (wingsUp ? 'v' : '^');
                }
                draw_cell(world, row, obstacle->x + offset, character);
            }
        }
        attroff(COLOR_PAIR(colorPair) | A_BOLD);
    }
}

// i think i'm almost done, i just have to do the star power up drawing, the castle postioning and drawing, and like the whole environment

//this'll be the star area

static void draw_star(const World *world) {
    if (!world->isStarVisible) {
        return;
    }
    attron(COLOR_PAIR(WORLD_COLOR_STAR) | A_BOLD);
    draw_cell(world, world->starRow, world->starX, '*');
    attroff(COLOR_PAIR(WORLD_COLOR_STAR) | A_BOLD);
}

//and then this is the castle positioning plus the actual drawing itself

static void draw_castle(const World *world) {
    if (!world->isCastleVisible) {
        return;
    }
    for (int spriteRow = 0; spriteRow < CASTLE_HEIGHT; spriteRow++) {
        int row = world->groundRow - CASTLE_HEIGHT + spriteRow;
        for (int spriteColumn = 0; spriteColumn < CASTLE_WIDTH; spriteColumn++) {
            char character = CASTLE_SPRITE[spriteRow][spriteColumn];
            if (character == ' ') {
                continue;
            }
            int colorPair = (character == '>') ? WORLD_COLOR_FLAG : WORLD_COLOR_CASTLE;
            attron(COLOR_PAIR(colorPair) | A_BOLD);
            draw_cell(world, row, world->castleX + spriteColumn, (chtype)character);
            attroff(COLOR_PAIR(colorPair) | A_BOLD);
        }
    }
}

// AND WE DRAWING THE WHOLE ENVIRONEMTN NOW WOOO!!! calls after erase() and before drawing the player and HUD, then refresh() in main.c

void world_draw(const World *world) {
    draw_ground(world);
    draw_castle(world);
    draw_obstacles(world);
    draw_star(world);
}

//and this should be the entirety of world.c, lets go!