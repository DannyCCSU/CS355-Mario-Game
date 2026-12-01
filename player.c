#include "player.h"

// Initialize Mario's starting position
void init_player(Player *player, int x, int y){
    player->x = x;
    player->y = y;
}

// Draw Mario on the sreen
void draw_player(Player player){
    mvaddch(player.y, player.x, 'M');
}