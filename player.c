#include "player.h"

// Author: Daniel Bifield
// Pixel art sprite for Mario
// Each letter represents a color that will be drawn
static const char *mario_sprite[] = {
    "...RRRRR....",
    "..RRRRRRRRR.",
    "..HHHSSKS...",
    ".HSHSSSKSSS.",
    ".HSHHSSSHSSS",
    ".HHSSSSHHHH.",
    "...SSSSSSS..",
    "..RRBRRR....",
    ".RRRBRRBRRR.",
    "RRRRBBBBRRRR",
    "WWRBYBBYBRWW",
    "WWWBBBBBBWWW",
    "WWBBBBBBBBWW",
    "..BBB..BBB..",
    ".HHH....HHH.",
    "HHHH....HHHH"
};

// Same concept but Mario is in a jumping stance
static const char *mario_jump_sprite[] = {
    "...RRRRR..WW",
    "..RRRRRRRRRW",
    "..HHHSSKS.RR",
    ".HSHSSSKSSSR",
    ".HSHHSSSHSSS",
    ".HHSSSSHHHHR",
    "...SSSSSSSRR",
    "..RRBRRR.RRR",
    ".RRRBRRBRRR.",
    "RRRRBBBBRR..",
    "WWRBYBBYB...",
    "WWWBBBBBB...",
    "WWBBBBBBBB..",
    "..BBB..BBB..",
    ".HHH....HHH.",
    "HHHH....HHHH"
};

// Author: Daniel Bifield
// Initialize Mario's colors by creating custom colors
// and assigning color pairs for the sprite
void init_player_colors(void){

    if(!has_colors()){
        return;
    }

    start_color();

    // Custom Brown for Mario's hair, facial hair, and shoes
    init_color(94, 400, 200, 50);

    // Assign colors for switch cases
    init_pair(1, 196, 196); // Red
    init_pair(2, 216, 216); // Skin
    init_pair(3, 21, 21);   // Blue
    init_pair(4, 94, 94);   // Brown
    init_pair(5, 231, 231); // White
    init_pair(6, 16, 16);   // Black
    init_pair(7, 226, 226); // Yellow
}

// Author: Daniel Bifield
// Initialize Mario's starting position and jumping variables
void init_player(Player *player, int x, int y){
    player->x = x;
    player->y = y;
    player->groundY = y;
    player->velocityY = 0;
    player->isJumping = false;
}

// Author: Daniel Bifield
// Move Mario horizontally depending on user input
// -> also prevents Mario from walking off the screen
void move_player(Player *player, int direction){
    player->x += direction;

    // Stop Mario from going off screen to the left
    if(player->x < 0){
        player->x = 0;
    }

    // Stop Mario from going off screen to the right
    if(player->x > COLS - (MARIO_WIDTH * 2)){
        player->x = COLS - (MARIO_WIDTH * 2);
    }
}

// Author: Daniel Bifield
// Make Mario jump only if he's currently on the ground 
void player_jump(Player *player){
    if(!player->isJumping){
        player->velocityY = -5;
        player->isJumping = true;
    }
}

// Author: Daniel Bifield
// Update Mario's vertical position and apply the gravity
void update_player(Player *player){
    if(player->isJumping){
        // Apply gravity
        player->velocityY++;

        // Update Mario's vertical pos
        player->y += player->velocityY;

        // Check if Mario has landed
        if(player->y >= player->groundY){
            player->y = player->groundY;
            player->velocityY = 0;
            player->isJumping = false;
        }
    }
}

// Author: Daniel Bifield
// Draw Mario on the screen using the pixel art sprite
// Each pixel is drawn twice horizontally to make it wider
void draw_player(Player player){
    for (int row = 0; row < MARIO_HEIGHT; row++){
        for(int col = 0; col < MARIO_WIDTH; col++){

            char pixel;
            if (player.isJumping) {
                pixel = mario_jump_sprite[row][col];
            } else {
                pixel = mario_sprite[row][col];
            }
            int color;

            // Skip transparent pixels
            if(pixel == '.'){
                continue;
            }

            // Determine color of each pixel
            switch(pixel){
                case 'R':
                    color = 1;
                    break;
                case 'S':
                    color = 2;
                    break;
                case 'B':
                    color = 3;
                    break;
                case 'H':
                    color = 4;
                    break;
                case 'W':
                    color = 5;
                    break;
                case 'K':
                    color = 6;
                    break;
                case 'Y':
                    color = 7;
                    break;
                default:
                    continue;
            }

            // Draw each pixel twice horizontally   
            mvaddch(player.y + row, player.x + col * 2, ' ' | COLOR_PAIR(color));
            mvaddch(player.y + row, player.x + col * 2 + 1, ' ' | COLOR_PAIR(color));
        }
    }
}