#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

struct entity;
struct level;

struct player_data {
    struct entity *player;
    struct light_source *player_fov;

    // flags
    bool is_riding;
    int magic_light;
    bool win;
    bool died;
};

void init_player_data();
struct player_data *get_player_data();

void update_player(struct level *lev);
bool player_jump(struct level *lev, int tx, int ty);
// changes x and y of player, light, fov
void teleport_player(int nx, int ny);

#endif