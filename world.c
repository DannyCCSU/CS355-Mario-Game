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

/* 
Redid the sprites bc I messed up compared to Daniel's Mario sprite, should work now
*/
/*
Each letter is one pixel and picks a color from WORLD_PALETTE below. 
Sprites are written the same way as mario_sprite in player.c.
*/

#define ROCK_SMALL_W 4
#define ROCK_SMALL_H 3
static const char *const ROCK_SMALL_SPRITE[ROCK_SMALL_H] = {
    ".rr.",
    "rrrk",
    "rkkk"
};

#define ROCK_BIG_W 6
#define ROCK_BIG_H 5
static const char *const ROCK_BIG_SPRITE[ROCK_BIG_H] = {
    "..rr..",
    ".rrrk.",
    "rrrrkk",
    "rrkrkk",
    "rkkkkk"
};

#define SPIKE_W 9
#define SPIKE_H 3
static const char *const SPIKE_SPRITE[SPIKE_H] = {
    ".x..x..x.",
    ".s..s..s.",
    "sssssssss"
};

#define BIRD_W 6
#define BIRD_H 3
static const char *const BIRD_WINGS_UP[BIRD_H] = {
    ".b..b.",
    "obbbb.",
    "..bb.."
};
static const char *const BIRD_WINGS_DOWN[BIRD_H] = {
    "......",
    "obbbb.",
    ".b..b."
};

#define STAR_W 7
#define STAR_H 6
static const char *const STAR_SPRITE[STAR_H] = {
    "...y...",
    "..yYy..",
    "yyyYyyy",
    ".yyYyy.",
    "..yyy..",
    ".yy.yy."
};
// second frame with the two yellows swapped, so the star twinkles
static const char *const STAR_SPRITE_BLINK[STAR_H] = {
    "...Y...",
    "..YyY..",
    "YYYyYYY",
    ".YYyYY.",
    "..YYY..",
    ".YY.YY."
};

/* Castle sprite: CASTLE_HEIGHT rows of CASTLE_WIDTH pixels (tower with a flag, walls, windows, door). */
static const char *const CASTLE_SPRITE[CASTLE_HEIGHT] = {
    "........pff.....",
    "........pfff....",
    "........pff.....",
    "........p.......",
    ".....c.cc.c.....",
    ".....cccccc.....",
    ".....ccnncc.....",
    ".....ccnncc.....",
    ".....cCcccC.....",
    "c.c.cccccccc.c.c",
    "cccccccccccccccc",
    "ccCcccccccccCccc",
    "cnnccccccccccnnc",
    "cccccccnnccccccc",
    "ccCcccnnnncccCcc",
    "ccccccnnnncccccc",
    "ccccccnnnncccccc",
    "cCccccnnnnccccCc",
    "ccccccnnnncccccc"
};

#define CLOUD_W 8
#define CLOUD_H 3
static const char *const CLOUD_SPRITE[CLOUD_H] = {
    "..www...",
    ".wwwwww.",
    "wwwwwwww"
};

/*
Palette: sprite letter -> terminal color. color256 is used on terminals with 256 colors
(like the codespace terminal), color8 is the fallback for basic 8 color terminals.
Color pair number = WORLD_COLOR_FIRST + position in this table.
*/
typedef struct {
    char letter;
    short color256;
    short color8;
} PaletteEntry;

static const PaletteEntry WORLD_PALETTE[] = {
    { 'S', 117, COLOR_BLUE },    // sky
    { 'G',  34, COLOR_GREEN },   // grass
    { 'g',  28, COLOR_GREEN },   // darker grass
    { 'D', 130, COLOR_YELLOW },  // dirt
    { 'd',  94, COLOR_RED },     // darker dirt
    { 'P',  16, COLOR_BLACK },   // inside of a pit
    { 'r', 248, COLOR_WHITE },   // rock
    { 'k', 241, COLOR_CYAN },    // rock shadow
    { 's', 252, COLOR_WHITE },   // spike metal
    { 'x', 160, COLOR_RED },     // spike tip
    { 'b',  98, COLOR_MAGENTA }, // bird body
    { 'o', 208, COLOR_YELLOW },  // bird beak
    { 'y', 226, COLOR_YELLOW },  // star
    { 'Y', 214, COLOR_RED },     // star center
    { 'c', 250, COLOR_WHITE },   // castle stone
    { 'C', 244, COLOR_CYAN },    // castle brick line
    { 'n',  16, COLOR_BLACK },   // castle door / windows
    { 'p', 255, COLOR_WHITE },   // flag pole
    { 'f',  40, COLOR_GREEN },   // flag
    { 'w', 231, COLOR_WHITE }    // cloud
};
#define PALETTE_SIZE ((int)(sizeof(WORLD_PALETTE) / sizeof(WORLD_PALETTE[0])))


/* Returns a random integer in the inclusive range [low, high]. */
static int random_between(int low, int high)
{
    return low + rand() % (high - low + 1);
}

/* True if the ranges [aLow, aHigh] and [bLow, bHigh] overlap (works for rows or columns). */
static bool ranges_overlap(int aLow, int aHigh, int bLow, int bHigh)
{
    return aLow <= bHigh && bLow <= aHigh;
}

// returns the color pair number for a sprite letter, or 0 if the letter isn't in the palette
static int pair_for_letter(char letter)
{
    for (int index = 0; index < PALETTE_SIZE; index++) {
        if (WORLD_PALETTE[index].letter == letter) {
            return WORLD_COLOR_FIRST + index;
        }
    }
    return 0;
}

// Author: Joshua Torres. Time: 11:30pm
void world_init_colors(void)
// should create the color pairs world.c draws with. call once after start_color() in main.c. Does nothing on terminals without color.
{
    if (!has_colors()) {
        return;
    }
    use_default_colors();
    bool hasManyColors = COLORS >= 256;

    // each pixel is a space with a colored background, so foreground = background
    for (int index = 0; index < PALETTE_SIZE; index++) {
        short color = hasManyColors ? WORLD_PALETTE[index].color256 : WORLD_PALETTE[index].color8;
        init_pair(WORLD_COLOR_FIRST + index, color, color);
    }

    // HUD text: dark text on the sky (or the normal terminal colors if the sky is off)
    if (WORLD_DRAW_SKY) {
        init_pair(WORLD_COLOR_HUD, hasManyColors ? 16 : COLOR_WHITE,
                  hasManyColors ? 117 : COLOR_BLUE);
    } else {
        init_pair(WORLD_COLOR_HUD, -1, -1);
    }
}

// Author: Joshua Torres
// the castle sits at a fixed spot in the level. its screen column = level position - how far we've scrolled
static void update_castle_position(World *world) {
    world->castleX = (int)(world->castleDistance - world->distance);
    world->isCastleVisible = world->castleX < world->screenWidth;
}

// author: joshua torres
//This section will reset the world to the start-of-game state. No obstacles, no star, no castle, timers at zero.

void world_init(World *world, int screenWidth, int groundRow, int playerHeight, int playerJumpHeight, long castleDistance) {
    world->screenWidth = screenWidth;
    world->groundRow = groundRow;
    world->playerHeight = playerHeight;
    world->playerJumpHeight = playerJumpHeight;
    world->distance = 0;
    world->elapsedMs = 0;
    world->castleDistance = castleDistance;

    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        world->obstacles[index].isActive = false;
    }
    world->stepsUntilNextObstacle = 40;
    world->obstaclesSmashed = 0;

    world->isStarVisible = false;
    world->starX = 0;
    world->starRow = 0;
    world->starPowerRemainingMs = 0;
    world->starsCollected = 0;

    world->birdSpawnTimerMs = WORLD_BIRD_MIN_MS + random_between(0, WORLD_BIRD_RANDOM_MS);
    world->birdMoveTimerMs = 0;
    world->starSpawnTimerMs = WORLD_STAR_MIN_MS + random_between(0, WORLD_STAR_RANDOM_MS);
    world->starMoveTimerMs = 0;

    update_castle_position(world);
}


/*
advances the real time timers: the total playtime and the star powerup countdown.
(the castle is no longer on a timer, it sits at a fixed distance in the level) Call every frame with the milliseconds since the last call
*/
void world_update_timers(World *world, long deltaMs) {
    world->elapsedMs += deltaMs;

    if (world->starPowerRemainingMs > 0) {
        world->starPowerRemainingMs -= deltaMs;
        if (world->starPowerRemainingMs < 0) {
            world->starPowerRemainingMs = 0;
        }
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

// puts an obstacle with a sprite of widthPx x heightPx pixels on the ground (bottom row = row right above the grass)
static void place_on_ground(World *world, Obstacle *obstacle, int widthPx, int heightPx) {
    obstacle->width = widthPx * WORLD_PIXEL_WIDTH;
    obstacle->bottomRow = world->groundRow - 1;
    obstacle->topRow = obstacle->bottomRow - heightPx + 1;
}

// Ground obstacle generation (rocks, spikes, pits; birds have their own function now), should create a random obstacle right past the right edge of the screen so it'll scroll into view
static void spawn_obstacle(World *world) {
    Obstacle *obstacle = find_free_obstacle(world);
    if (obstacle == NULL) {
        return;
    }

    int roll = random_between(0, 99);

    obstacle->isActive = true;
    obstacle->x = world->screenWidth;
    obstacle->variant = 0;

    if (roll < 45) {
        obstacle->type = OBSTACLE_ROCK;
        obstacle->variant = random_between(0, 1);
        if (obstacle->variant == 0) {
            place_on_ground(world, obstacle, ROCK_SMALL_W, ROCK_SMALL_H);
        } else {
            place_on_ground(world, obstacle, ROCK_BIG_W, ROCK_BIG_H);
        }
    } else if (roll < 75) {
        obstacle->type = OBSTACLE_SPIKE;
        place_on_ground(world, obstacle, SPIKE_W, SPIKE_H);
    } else {
        obstacle->type = OBSTACLE_PIT;
        obstacle->width = random_between(5, 7) * WORLD_PIXEL_WIDTH; // 10-14 columns
        obstacle->bottomRow = world->groundRow;
        obstacle->topRow = world->groundRow;
    }
}

// Author: Joshua Torres
// bird generation: called on a timer, not by distance. birds fly just above the head of a
// standing player, so you only get hit if you jump into one
static void spawn_bird(World *world) {
    int standingTop = world->groundRow - world->playerHeight;
    int bottomRow = standingTop - random_between(2, 4);
    int topRow = bottomRow - BIRD_H + 1;
    if (topRow < WORLD_TOP_LIMIT) {
        return; // terminal too short to fit a bird above the player
    }
    Obstacle *bird = find_free_obstacle(world);
    if (bird == NULL) {
        return;
    }
    bird->isActive = true;
    bird->type = OBSTACLE_BIRD;
    bird->variant = 0;
    bird->x = world->screenWidth;
    bird->width = BIRD_W * WORLD_PIXEL_WIDTH;
    bird->bottomRow = bottomRow;
    bird->topRow = topRow;
}

/*
author: joshua torres
random star generation: called when the star timer runs out. places a star off the right side, high enough
that the player has to jump to grab it. There wont be a star while one is on screen,
while the star is active, or once the castle shows.
*/

static void maybe_spawn_star(World *world) {
    if (world->isStarVisible || world_has_star_power(world) || world->isCastleVisible) {
        return;
    }


    // the star's bottom row is above the standing player's head, but low enough to reach with a jump
    int standingTop = world->groundRow - world->playerHeight;
    int highestReach = world->playerJumpHeight > 1 ? world->playerJumpHeight - 1 : 1;
    int bottomRow = standingTop - random_between(1, highestReach);
    int topRow = bottomRow - STAR_H + 1;
    if (topRow < WORLD_TOP_LIMIT) {
        topRow = WORLD_TOP_LIMIT;
    }

    world->isStarVisible = true;
    world->starX = world->screenWidth;
    world->starRow = topRow;
}

/*
author: joshus torres
obstacle / star / castle movement: shifts every world object one column left
(world moves past player at constant speed), removes objects that left the screen and spawns new ones.
main.c calls this once for every column the player advances past the scroll point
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
        if (world->starX + STAR_W * WORLD_PIXEL_WIDTH < 0) {
            world->isStarVisible = false;
        }
    }

    //stop making ground obstacles shortly before the castle: so a clear path to the end
    bool isNearCastle = world->distance + world->screenWidth >= world->castleDistance - WORLD_MIN_GAP;
    if (!isNearCastle) {
        world->stepsUntilNextObstacle--;
        if (world->stepsUntilNextObstacle <= 0) {
            spawn_obstacle(world);
            world->stepsUntilNextObstacle = WORLD_MIN_GAP + random_between(0, WORLD_RANDOM_GAP);
        }
    }

    world->distance++;
    update_castle_position(world);
}

// Author: Joshua Torres
// moves every bird one column left and removes the ones that flew off the screen
static void move_birds(World *world) {
    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive || obstacle->type != OBSTACLE_BIRD) {
            continue;
        }
        obstacle->x--;
        if (obstacle->x + obstacle->width < 0) {
            obstacle->isActive = false;
        }
    }
}

/*
author: joshua torres
time based updates: spawns and moves birds and stars on their own timers, so they keep
coming even while the player stands still. main.c calls this every frame with the ms since the last frame
(only while the game is running, so pausing freezes them)
*/
void world_update_objects(World *world, long deltaMs) {
    // birds: spawn on a random timer
    world->birdSpawnTimerMs -= deltaMs;
    if (world->birdSpawnTimerMs <= 0) {
        if (!world->isCastleVisible) {
            spawn_bird(world);
        }
        world->birdSpawnTimerMs = WORLD_BIRD_MIN_MS + random_between(0, WORLD_BIRD_RANDOM_MS);
    }

    // birds: fly left one column every WORLD_BIRD_MOVE_MS
    world->birdMoveTimerMs += deltaMs;
    while (world->birdMoveTimerMs >= WORLD_BIRD_MOVE_MS) {
        world->birdMoveTimerMs -= WORLD_BIRD_MOVE_MS;
        move_birds(world);
    }

    // star: spawn on a random timer (maybe_spawn_star skips it if one is already out)
    world->starSpawnTimerMs -= deltaMs;
    if (world->starSpawnTimerMs <= 0) {
        maybe_spawn_star(world);
        world->starSpawnTimerMs = WORLD_STAR_MIN_MS + random_between(0, WORLD_STAR_RANDOM_MS);
    }

    // star: drifts left one column every WORLD_STAR_MOVE_MS
    world->starMoveTimerMs += deltaMs;
    while (world->starMoveTimerMs >= WORLD_STAR_MOVE_MS) {
        world->starMoveTimerMs -= WORLD_STAR_MOVE_MS;
        if (world->isStarVisible) {
            world->starX--;
            if (world->starX + STAR_W * WORLD_PIXEL_WIDTH < 0) {
                world->isStarVisible = false;
            }
        }
    }
}

/*
author: joshua torres
collion helper for player.c, the player occupies column playerX,
rows playerTopRow..playerBottomRow. returns true if the player hit an obstacle
and should lose, the obstacle type is stored in *hitType, which may be NULL. 
With the star power, touched obstacles are smashed instead of losing, and pits he like flies straight over.
*/

bool world_check_obstacle_hit(World *world, int playerLeft, int playerRight,
                              int playerTop, int playerBottom, ObstacleType *hitType) {
    int playerCenter = (playerLeft + playerRight) / 2;

    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive) {
            continue;
        }
        int obstacleRight = obstacle->x + obstacle->width - 1;

        bool isTouching;
        if (obstacle->type == OBSTACLE_PIT) {
            // only a player standing on the ground falls in, once the middle of their body is over the hole
            isTouching = playerBottom >= world->groundRow - 1 &&
                         playerCenter >= obstacle->x && playerCenter <= obstacleRight;
        } else {
            isTouching = ranges_overlap(playerLeft, playerRight, obstacle->x, obstacleRight) &&
                         ranges_overlap(playerTop, playerBottom, obstacle->topRow, obstacle->bottomRow);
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

bool world_collect_star(World *world, int playerLeft, int playerRight,
                        int playerTop, int playerBottom) {
    if (!world->isStarVisible) {
        return false;
    }

    int starRight = world->starX + STAR_W * WORLD_PIXEL_WIDTH - 1;
    int starBottom = world->starRow + STAR_H - 1;
    if (!ranges_overlap(playerLeft, playerRight, world->starX, starRight) ||
        !ranges_overlap(playerTop, playerBottom, world->starRow, starBottom)) {
        return false;
    }
    world->isStarVisible = false;
    world->starPowerRemainingMs = WORLD_STAR_POWER_MS;
    world->starsCollected++;
    return true;
}

// next portion, true while the star powerup timer is still running
bool world_has_star_power(const World *world) {
    return world->starPowerRemainingMs > 0;
}

//next portion is true once the middle of the player has reached the castle door. so Win! pretty much
bool world_reached_castle(const World *world, int playerLeft, int playerRight) {
    int playerCenter = (playerLeft + playerRight) / 2;
    int doorColumn = world->castleX + CASTLE_DOOR_OFFSET * WORLD_PIXEL_WIDTH;
    return world->isCastleVisible && doorColumn <= playerCenter;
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

static void draw_pixel(const World *world, int row, int column, char letter) {
    if (row < 0 || row >= LINES) {
        return;
    }
    chtype block = ' ' | COLOR_PAIR(pair_for_letter(letter));
    for (int offset = 0; offset < WORLD_PIXEL_WIDTH; offset++) {
        int screenColumn = column + offset;
        if (screenColumn >= 0 && screenColumn < world->screenWidth) {
            mvaddch(row, screenColumn, block);
        }
    }
}

// Author: Joshua Torres
// draws a whole sprite with its top-left corner at (topRow, leftColumn). '.' pixels are skipped (transparent)
static void draw_sprite(const World *world, const char *const sprite[], int heightPx, int widthPx,
                        int topRow, int leftColumn) {
    for (int spriteRow = 0; spriteRow < heightPx; spriteRow++) {
        for (int spriteColumn = 0; spriteColumn < widthPx; spriteColumn++) {
            char letter = sprite[spriteRow][spriteColumn];
            if (letter == '.') {
                continue;
            }
            draw_pixel(world, topRow + spriteRow, leftColumn + spriteColumn * WORLD_PIXEL_WIDTH, letter);
        }
    }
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

// Author: Joshua Torres
// paints the blue sky behind everything above the ground (only if WORLD_DRAW_SKY is 1)
static void draw_sky(const World *world) {
    if (!WORLD_DRAW_SKY) {
        return;
    }
    chtype skyBlock = ' ' | COLOR_PAIR(pair_for_letter('S'));
    for (int row = 0; row < world->groundRow && row < LINES; row++) {
        mvhline(row, 0, skyBlock, world->screenWidth);
    }
}

// Author: Joshua Torres
// clouds drift by at 1/3 of the world speed so the background looks further away
static void draw_clouds(const World *world) {
    int spacing = 70;
    int offset = (int)((world->distance / 3) % spacing);
    int lowestCloudRow = world->groundRow - world->playerHeight - world->playerJumpHeight - CLOUD_H;

    for (int cloudIndex = 0; cloudIndex * spacing - offset < world->screenWidth + spacing; cloudIndex++) {
        long worldIndex = cloudIndex + world->distance / 3 / spacing;
        int topRow = 3 + (int)(worldIndex % 3) * 2;
        if (topRow > lowestCloudRow) {
            continue;
        }
        draw_sprite(world, CLOUD_SPRITE, CLOUD_H, CLOUD_W, topRow, cloudIndex * spacing - offset);
    }
}

/*
this area is to draw the ground: a grass row, and dirt under it, with holes for pits. the grass and dirt pattern moves with the world so the scrolling is visible
*/

static void draw_ground(const World *world) {
    for (int column = 0; column < world->screenWidth; column++) {
        bool isPit = column_is_pit(world, column);
        long worldPixel = (column + world->distance) / WORLD_PIXEL_WIDTH;

        for (int row = world->groundRow; row < LINES; row++) {
            char letter;
            if (isPit) {
                letter = 'P';
            } else if (row == world->groundRow) {
                letter = (worldPixel % 4 == 0) ? 'g' : 'G';
            } else {
                letter = ((worldPixel + row) % 3 == 0) ? 'd' : 'D';
            }
            mvaddch(row, column, ' ' | COLOR_PAIR(pair_for_letter(letter)));
        }
    }
}

// this is what draws every obstacle except the pits, im in the pits

static void draw_obstacles(const World *world) {

    bool wingsUp = (world->distance / 6) % 2 == 0;  // bird flapping animation

    for (int index = 0; index < WORLD_MAX_OBSTACLES; index++) {
        const Obstacle *obstacle = &world->obstacles[index];
        if (!obstacle->isActive) {
            continue;
        }

        switch (obstacle->type) {
            case OBSTACLE_ROCK:
                if (obstacle->variant == 0) {
                    draw_sprite(world, ROCK_SMALL_SPRITE, ROCK_SMALL_H, ROCK_SMALL_W, obstacle->topRow, obstacle->x);
                } else {
                    draw_sprite(world, ROCK_BIG_SPRITE, ROCK_BIG_H, ROCK_BIG_W, obstacle->topRow, obstacle->x);
                }
                break;
            case OBSTACLE_SPIKE:
                draw_sprite(world, SPIKE_SPRITE, SPIKE_H, SPIKE_W, obstacle->topRow, obstacle->x);
                break;
            case OBSTACLE_BIRD:
                draw_sprite(world, wingsUp ? BIRD_WINGS_UP : BIRD_WINGS_DOWN, BIRD_H, BIRD_W,
                            obstacle->topRow, obstacle->x);
                break;
            case OBSTACLE_PIT:
                break; // pits are drawn as holes by draw_ground
        }
    }
}

//this'll be the star area. it twinkles by switching between two frames every 200 ms

static void draw_star(const World *world) {
    if (!world->isStarVisible) {
        return;
    }
    bool isBlinkFrame = (world->elapsedMs / 200) % 2 == 0;
    draw_sprite(world, isBlinkFrame ? STAR_SPRITE_BLINK : STAR_SPRITE, STAR_H, STAR_W,
                world->starRow, world->starX);
}

//and then this is the castle positioning plus the actual drawing itself, bottom row sits on the grass

static void draw_castle(const World *world) {
    if (!world->isCastleVisible) {
        return;
    }
    int topRow = world->groundRow - CASTLE_HEIGHT;
    draw_sprite(world, CASTLE_SPRITE, CASTLE_HEIGHT, CASTLE_WIDTH, topRow, world->castleX);
}

// AND WE DRAWING THE WHOLE ENVIRONMENT NOW WOOO!!! calls after erase() and before drawing the player and HUD, then refresh() in main.c

void world_draw(const World *world) {
    draw_sky(world);
    draw_clouds(world);
    draw_castle(world);
    draw_ground(world);
    draw_obstacles(world);
    draw_star(world);
}

//and this should be the entirety of world.c, lets go!