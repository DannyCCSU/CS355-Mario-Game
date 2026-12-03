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

// Author: Joshua Torres
// background color for world objects. -1 = the terminal default
#define WORLD_BACKGROUND -1

//the different types of obstacles
typedef enum {
    OBSTACLE_ROCK, // block on the ground, 1-2 rows tall
    OBSTACLE_SPIKE, // spikes on the ground, 1 row tall
    OBSTACLE_PIT, // hole in the ground: if you stand over it then you're falling
    OBSTACLE_BIRD // flies above a standing player, it only hits you if you jump into it
} ObstacleType;

//One obstacle, it covers columns x .. x+width-1 and rows topRow .. bottomRow (for the pit, the ground row itself).
typedef struct {
    bool isActive;
    ObstacleType type;
    int x;
    int width;
    int topRow;
    int bottomRow;
} Obstacle;

// everything in the environment, one of these is created in main.c
typedef struct {
    //layout
    int screenWidth; // column the world is drawn in
    int groundRow; // screen row of the ground line

    //progress
    long distance; // columns scrolled so far
    long elapsedMs; // play time (not counting pauses)
    long castleDelayMs; // when the castle appears

    // obstacles
    Obstacle obstacles[WORLD_MAX_OBSTACLES];
    int stepsUntilNextObstacle;
    int obstaclesSmashed; // destroyed when under the star power

    // star power up section
    bool isStarVisible;
    int starX;
    int starRow;
    long starPowerRemainingMs; // if ms > 0, then that means the player has star power 
    int starsCollected;

    // castle which is the goal
    bool isCastleVisible;
    int castleX; // leftmost column of the castle sprite
} World;

//setup
void world_init_colors(void);
void world_init(World *world, int screenWidth, int groundRow, long castleDelayMs);

//updating (call from the game loop)
void world_update_timers(World *world, long deltaMs);
void world_scroll(World *world);

//questions player.c / main.c can ask 
bool world_check_obstacle_hit(World *world, int playerX, int playerTopRow, int playerBottomRow, ObstacleType *hitType);
bool world_collect_star(World *world, int playerX, int playerTopRow, int playerBottomRow);
bool world_has_star_power(const World *world);
bool world_reached_castle(const World *world, int playerX);
const char *world_obstacle_message(ObstacleType type);

// drawing
void world_draw(const World *world);


#endif //WORLD_H