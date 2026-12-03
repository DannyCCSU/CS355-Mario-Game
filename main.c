#include <ncurses.h>
#include "player.h"
#include "world.h"

// Author: Daniel Bifield
int main() {

    // Initialize ncurses
    initscr(); 
    // Initalize custom colors for Mario
    init_player_colors();
    // Allow terminal to use its default background color
    use_default_colors();
    // Set background to blank space with the default color
    bkgd(' ' | COLOR_PAIR(0));
    // Prevent keyboard input from appearing on screen/terminal
    noecho();
    // Hide cursor (0 hides, 1 shows)
    curs_set(0);
    // Enable special keys like the arrow keys
    keypad(stdscr, TRUE);
    // Allow game to check for input without waiting for it
    nodelay(stdscr, TRUE);

    // Create Mario
    Player mario;

    // Set Mario's starting position
    init_player(&mario, COLS / 4, LINES - MARIO_HEIGHT - 1);

    // Create World
    World world;
    world_init_colors();

    // Initialize the world (Mario is 16 rows tall and rises 10 rows during a jump)
    world_init(&world, COLS, LINES - 1, MARIO_HEIGHT, 10, WORLD_CASTLE_DELAY_MS);

    // Start scrolling when Mario's left edge reaches this column.
    int scrollAt = COLS / 3;
    if (scrollAt > COLS - MARIO_WIDTH * 2) {
        scrollAt = COLS - MARIO_WIDTH * 2;
    }

    int running = 1;
    int input;

    int jumpTimer = 0;

    // Main game loop
    while(running){

        // Get keyboard input and process all available inputs
        while((input = getch()) != ERR){

            // Handle keyboard controls
            switch(input){

                // Move Mario right with d D or right arrow key
                case KEY_RIGHT:
                    case 'd':
                    case 'D':{
                        // Move 5 cols when jumping or 1 when walking
                        int steps = mario.isJumping ? 5 : 1;

                        // Check scroll point one col at a time
                        for (int i = 0; i < steps; i++) {
                            if (mario.x < scrollAt) {
                                // Move Mario right until he reaches the scroll point
                                move_player(&mario, 1);
                            } else {
                                // Scroll the scenery left as Mario continues moving right
                                world_scroll(&world);
                            }
                        }
                        break;
                    }

                // Move Mario left with a A or left arrow key
                case KEY_LEFT:
                    case 'a':
                    case 'A':
                        if(mario.isJumping){
                            move_player(&mario, -3);
                        } else{
                            move_player(&mario, -1);
                        }
                        break;
                
                // Quit game with q or Q
                case 'q':
                case 'Q':
                    running = 0;
                    break;

                // Make Mario jump with the spacebar
                case KEY_UP:
                    case ' ':
                    player_jump(&mario);
                    break;
            }
        }
        // Update world timer once per frame
        world_update_timers(&world, 30);

        // Update Mario's jumping every 4 game loops
        jumpTimer++;

        if(jumpTimer >= 5){
            update_player(&mario);
            jumpTimer = 0;
        }

        // Clear and redraw screen
        erase();
        world_draw(&world);
        draw_player(mario);
        refresh();

        // Control how frequently the game loop runs
        napms(30);
    }

    // Restore the terminal
    endwin();

    return 0;
}