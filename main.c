#include <ncurses.h>

// Author: Daniel Bifield
int main() {

    // Initialize ncurses
    initscr();

    // Display welcome message
    printw("Welcome to Mario!");

    // Wait for keyboard input
    printw("\nPress any key to exit...");
    refresh();
    getch();

    // Restore the terminal
    endwin();

    return 0;
}

// this is a test commit from Joshua 
