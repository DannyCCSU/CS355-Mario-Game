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

    // Initialize the world
    world_init(&world, COLS, LINES - 1, WORLD_CASTLE_DELAY_MS);

    int running = 1;
    int input;

    // Main game loop
    while(running){

        // Get keyboard input
        input = getch();

        // Handle keyboard controls
        switch(input){

            // Move Mario right with d D or right arrow key
            case KEY_RIGHT:
                case 'd':
                case 'D':
                    move_player(&mario, 1);
                    break;

            // Move Mario left with a A or left arrow key
            case KEY_LEFT:
                case 'a':
                case 'A':
                    move_player(&mario, -1);
                    break;
            
            // Quit game with q or Q
            case 'q':
            case 'Q':
                running = 0;
                break;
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