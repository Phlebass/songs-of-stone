#ifndef LEVEL_GEN_H
#define LEVEL_GEN_H

struct level *generate_village(int widt, int height, int tile_wall,
                               int tile_outside, int tile_inside,
                               struct entity *p);
struct level *generate_caves(int w, int h, int tile_wall, int tile_floor,
                             struct entity *player);
struct level *generate_dungeon(int w, int h, int tile_floor, int tile_wall,
                               struct entity *p);

#endif