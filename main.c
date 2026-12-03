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
    world_init(&world, COLS, LINES - 1, MARIO_HEIGHT, 10, WORLD_CASTLE_DISTANCE);

    // Start scrolling when Mario's left edge reaches this column.
    int scrollAt = COLS / 3;
    if (scrollAt > COLS - MARIO_WIDTH * 2) {
        scrollAt = COLS - MARIO_WIDTH * 2;
    }

    int running = 1;
    int input;

    int jumpTimer = 0;

    //author: both
    const char *endMessage = NULL;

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

        // spawn and move birds and stars on their own
        world_update_objects(&world, 30);

        // Update Mario's jumping every 4 game loops
        jumpTimer++;

        if(jumpTimer >= 5){
            update_player(&mario);
            jumpTimer = 0;
        }

        // Author: both
        // Collision detection: Mario's box (3 columns smaller on each side so near misses feel fair)
        int left = mario.x + 3;
        int right = mario.x + MARIO_WIDTH * WORLD_PIXEL_WIDTH - 1 - 3;
        int top = mario.y;
        int bottom = mario.y + MARIO_HEIGHT - 1;

        // Grab the star if Mario touches it (starts star power)
        world_collect_star(&world, left, right, top, bottom);

        // Lose on an obstacle, win at the castle door
        ObstacleType hitType;
        if (world_check_obstacle_hit(&world, left, right, top, bottom, &hitType)) {
            endMessage = world_obstacle_message(hitType);
            running = 0;
        } else if (world_reached_castle(&world, left, right)) {
            endMessage = "You reached the castle! YOU WIN!";
            running = 0;
        }

        // Clear and redraw screen
        erase();
        world_draw(&world);
        draw_player(mario);

    // Author: both
    // HUD: star count, and a countdown while star power is active
        attron(COLOR_PAIR(WORLD_COLOR_HUD) | A_BOLD);
        mvprintw(0, 1, "Stars: %d", world.starsCollected);
        if (world_has_star_power(&world)) {
            mvprintw(0, 15, "*** STAR POWER %.1fs ***", world.starPowerRemainingMs / 1000.0);
        }
        mvprintw(1, 1, "A/D: move   SPACE/UP: jump   Q: quit");
        attroff(COLOR_PAIR(WORLD_COLOR_HUD) | A_BOLD);

        refresh();

        // Control how frequently the game loop runs
        napms(30);
    }

    // Author: both
    // Show the win / lose message and wait for a key before closing
    if (endMessage != NULL) {
        nodelay(stdscr, FALSE);
        attron(A_REVERSE | A_BOLD);
        mvprintw(LINES / 3, COLS / 2 - 20, "  %-36s  ", endMessage);
        mvprintw(LINES / 3 + 1, COLS / 2 - 20, "  %-36s  ", "Press any key to exit");
        attroff(A_REVERSE | A_BOLD);
        refresh();
        napms(500);   // so a held key doesn't skip the message
        flushinp();
        getch();
    }

    // Restore the terminal
    endwin();

    return 0;
}