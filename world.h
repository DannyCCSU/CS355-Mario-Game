/*
world.h file
Author: Joshua Torres (handling game environment)
Should declare everything in the game except for the actual player themselves.
Things like the obstacles, a star power up, an in game timer, and the castle at the end
*/

#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>

//pixel art scale: how many terminal columns one sprite pixel takes
#define WORLD_PIXEL_WIDTH 2

// tuning the constants
#define WORLD_MAX_OBSTACLES 32 // this will be the max amount of obstacles on screen at once
#define WORLD_MIN_GAP 90 // and this will be the min amount of columns between obstacles. there must be more the players jump length in the colums
// world min gap has to be bigger than how many columns one player jump covers
// birds and stars spawn on a timer and move by themselves, even while the player stands still
#define WORLD_BIRD_MIN_MS 3000 // shortest wait between birds (milliseconds)
#define WORLD_BIRD_RANDOM_MS 4000 // extra random wait added to that
#define WORLD_BIRD_MOVE_MS 40 // a bird flies 1 column left every 40 ms
#define WORLD_STAR_MIN_MS 8000 // shortest wait between stars
#define WORLD_STAR_RANDOM_MS 8000 // extra random wait added to that
#define WORLD_STAR_MOVE_MS 90 // a star drifts 1 column left every 90 ms
#define WORLD_RANDOM_GAP 60 // xtra random columns
#define WORLD_STAR_POWER_MS 6000 // how long the power up lasts in milliseconds.
#define WORLD_CASTLE_DISTANCE 1500 //set castle distance
#define WORLD_TOP_LIMIT 2 // nothing spawns above this row (rows 0-1 are for the HUD)

// the castle sprite size and where its door is inside the sprite
#define CASTLE_WIDTH 16
#define CASTLE_HEIGHT 19
#define CASTLE_DOOR_OFFSET 8

// color pairs used by world.c start at this number. player.c uses pairs 1-7, so no clash
#define WORLD_COLOR_FIRST 20
// color pair for HUD text drawn on top of the sky (main.c can use it: attron(COLOR_PAIR(WORLD_COLOR_HUD)))
#define WORLD_COLOR_HUD 19

// Author: Joshua Torres
// 1 = paint a blue sky behind everything, 0 = keep the terminal's own background
#define WORLD_DRAW_SKY 1

//the different types of obstacles
typedef enum {
    OBSTACLE_ROCK, // boulder on the ground (small or big)
    OBSTACLE_SPIKE, // row of spikes on the ground
    OBSTACLE_PIT, // hole in the ground: if you stand over it then you're falling
    OBSTACLE_BIRD // flies above a standing player, it only hits you if you jump into it
} ObstacleType;

//One obstacle, it covers columns x .. x+width-1 and rows topRow .. bottomRow (for the pit, the ground row itself).
typedef struct {
    bool isActive;
    ObstacleType type;
    int variant; // which sprite to use (rocks: 0 = small, 1 = big)
    int x; // leftmost screen column
    int width; // width in columns
    int topRow;
    int bottomRow;
} Obstacle;

// everything in the environment, one of these is created in main.c
typedef struct {
    //layout
    int screenWidth; // columns the world is drawn in
    int groundRow; // screen row of the grass (top of the ground)
    int playerHeight; // rows tall the player is (MARIO_HEIGHT)
    int playerJumpHeight; // rows the player rises at the top of a jump

    //progress
    long distance; // columns scrolled so far
    long elapsedMs; // play time (not counting pauses)
    long castleDistance; // castles left edge

    // timers for the objects that move by themselves
    long birdSpawnTimerMs; // counts down to the next bird
    long birdMoveTimerMs; // counts up to the next bird step
    long starSpawnTimerMs; // counts down to the next star
    long starMoveTimerMs; // counts up to the next star step

    // obstacles
    Obstacle obstacles[WORLD_MAX_OBSTACLES];
    int stepsUntilNextObstacle;
    int obstaclesSmashed; // destroyed when under the star power

    // star power up section
    bool isStarVisible;
    int starX; // leftmost column of the star sprite
    int starRow; // top row of the star sprite
    long starPowerRemainingMs; // if ms > 0, then that means the player has star power
    int starsCollected;

    // castle which is the goal
    bool isCastleVisible;
    int castleX; // leftmost column of the castle sprite
} World;

//setup
void world_init_colors(void);
void world_init(World *world, int screenWidth, int groundRow, int playerHeight, int playerJumpHeight, long castleDistance);

//updating (call from the game loop)
void world_update_timers(World *world, long deltaMs);
void world_scroll(World *world);
void world_update_objects(World *world, long deltaMs);

//questions player.c / main.c can ask. The player is passed as a box:
//columns playerLeft..playerRight and rows playerTop..playerBottom
bool world_check_obstacle_hit(World *world, int playerLeft, int playerRight, int playerTop, int playerBottom, ObstacleType *hitType);
bool world_collect_star(World *world, int playerLeft, int playerRight, int playerTop, int playerBottom);
bool world_has_star_power(const World *world);
bool world_reached_castle(const World *world, int playerLeft, int playerRight);
const char *world_obstacle_message(ObstacleType type);

// drawing
void world_draw(const World *world);

#endif //WORLD_H