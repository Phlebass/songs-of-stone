
#ifndef LEVEL_H
#define LEVEL_H

// Needed for lightchannel enum
#include "light.h"
#include <stdbool.h>

struct enetity;
struct teleport_target;
struct light_source;

typedef struct level {
    int width, height;
    int spawn_x, spawn_y;

    // index of the tile type
    int *tiles;
    // double array because channels are used:
    // light[CH_FOV] = player fov
    // light[CH_LIGHT] = normal light
    // light[CH_STATIC] = static light (must be explicitly set, not updated)
    float **light;
    // if a tile has been seen
    bool *memory;

    struct list *light_sources;
    struct list *entities;

    // stairs up and down or similar
    // these are NOT used during the game itself:
    // they are generated, and then used to link the levels together
    // links[0] contains the up stairs
    // links[1] contains the down stairs
#define MAX_LEV_LINKS 10
    struct entity *links[MAX_LEV_LINKS];
} level;

// init stuff
level *new_level(int w, int h);
void set_base_tile(level *lev, int tile);
void set_base_light(level *lev, float l);

// update stuff
void update_level(level *lev);
void reset_light(level *lev, light_channel ch);

// draw stuff
void draw_level(level *lev, int offset_x, int offset_y);
void print_level(level *lev, const char *path);
struct Image print_level_map(level *lev);

// utility functions
int get_tile(level *lev, int x, int y);
void set_tile(level *lev, int x, int y, int t);

bool get_transparent(level *lev, int x, int y);
bool get_solid(level *lev, int x, int y);

struct entity *get_entity_at(level *lev, int x, int y);
// solid tile or occupied by a solid entity
bool get_solid_or_occupied(level *lev, int x, int y);

float get_light(level *lev, int x, int y, light_channel ch);
float get_total_light(level *lev, int x, int y);
void add_light(level *lev, int x, int y, float l, light_channel ch);

bool get_memory(level *lev, int x, int y);
void set_memory(level *lev, int x, int y, bool m);

void add_light_source(level *lev, light_source *ls);
void add_entity(level *lev, struct entity *ent);
void remove_entity(level *lev, struct entity *ent);
// different because the player must always be at the end, so that:
// - its rendered on top of things
// - we can get an entity in the player position (eg stairs)
void add_player(level *lev, struct entity *p);

struct entity *get_stairs_up(level *lev);
struct entity *get_stairs_down(level *lev);

// also frees all entities and lights
void free_level(level *lev);

#endif