#ifndef TILE_H
#define TILE_H

#include "../../include/raylib.h"

struct Color;

typedef struct tile {
    bool solid;
    bool transparent;
    char letter;
    const char *description;
    struct Color color_bg;
    struct Color color_main;
} tile;

// See tile_types array in tile.c
enum tile_type {
    TILE_DIRT         = 1,
    TILE_FLOOR        = 2,
    TILE_GRASS        = 3,
    TILE_WALL_WOOD    = 4,
    TILE_WALL_ROCK    = 5,
    TILE_FAKE_WALL    = 6,
    TILE_WATER        = 7,
    TILE_WATER_DEEP   = 8,
    TILE_TREE         = 9,
    TILE_GRASS_HIGH   = 10,
    TILE_GRATE        = 11,
    TILE_WINDOW       = 12,
    TILE_MARBLE_FLOOR = 13,
    TILE_MARBLE_WALL  = 14,
    TILE_HOLE         = 15,
    TILE_WALL_STONE   = 16,
};

tile get_tile_type(int);
bool is_tile_solid(int);
bool is_tile_transparent(int);

#endif