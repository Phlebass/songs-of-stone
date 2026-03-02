#ifndef TILE_H
#define TILE_H

#include "../include/raylib.h"

#define TILE(solid, transparent, letter, description, color_bg, color_main)    \
    {solid, transparent, letter, description, color_bg, color_main}
typedef struct tile {
    bool solid;
    bool transparent;
    char letter;
    const char *description;
    Color color_bg;
    Color color_main;
} tile;

// See tile_types array in tile.c
enum tile_type {
    TILE_DIRT = 1,
    TILE_FLOOR = 2,
    TILE_GRASS = 3,
    TILE_WALL_WOOD = 4,
    TILE_WALL_STONE = 5,
    TILE_FAKE_WALL = 6,
};

tile get_tile_type(int);
bool is_tile_solid(int);
bool is_tile_transparent(int);

#endif