#include <ncurses.h>
#include "player.h"

// Author: Daniel Bifield
int main() {

    // Initialize ncurses
    initscr();
    noecho();
    curs_set(0);

    // Create Mario
    Player mario;

    // Set Mario's starting position
    init_player(&mario, COLS / 4, LINES - 2);

    // Draw Mario
    clear();
    draw_player(mario);

    // Update screen
    refresh();

    // Wait for input
    getch();

    // Restore the terminal
    endwin();

    return 0;
}