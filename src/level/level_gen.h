#ifndef LEVEL_GEN_H
#define LEVEL_GEN_H

struct level *generate_from_image(const char *path);

struct level *generate_forest(int w, int h, int depth, int tile_floor,
                              int tile_tree);

struct level *generate_village(int widt, int height, int depth, int tile_wall,
                               int tile_outside, int tile_inside);
struct level *generate_caves(int w, int h, int depth, int tile_wall,
                             int tile_floor);

struct level *generate_cave_pond(int w, int h, int depth, int tile_wall,
                                 int tile_floor, int tile_pond);

struct level *generate_rooms(int w, int h, int depth, int tile_floor,
                             int tile_wall);

struct level *generate_maze_level(int w, int h);

struct level *generate_mazy_rooms(int w, int h, int depth, int tile_floor,
                                  int tile_wall);
#endif