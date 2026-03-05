#ifndef LEVEL_GEN_H
#define LEVEL_GEN_H

struct level *generate_plains(int w, int h, int tile_floor, int tile_tree);

struct level *generate_village(int widt, int height, int tile_wall,
                               int tile_outside, int tile_inside);
struct level *generate_caves(int w, int h, int tile_wall, int tile_floor);

struct level *generate_cave_pond(int w, int h, int tile_wall, int tile_floor,
                                 int tile_pond);

struct level *generate_dungeon(int w, int h, int tile_floor, int tile_wall);

struct level *generate_dungeon_loops(int w, int h, int tile_floor,
                                     int tile_wall);
#endif