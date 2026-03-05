#ifndef ENTITY_H
#define ENTITY_H

#include "../../include/raylib.h"

struct level;
struct teleport_target;
struct log_handler;
struct menu;

typedef enum entity_behaviour {
    UNDEF      = 0,
    STILL      = 1,
    WANDER     = 2,
    AFRAID     = 3,
    AGGRESSIVE = 4
} entity_behaviour;

#define NUM_EFFECT 4
typedef enum effect {
    EFF_DARK = 0, // in a dark tile
    EFF_STUN = 1,
    EFF_FEAR = 2,
    EFF_CALM = 3,
} effect;

// see entity.c

typedef enum entity_type_index {
    ET_PLAYER      = 0,
    ET_STAIRS_UP   = 1,
    ET_STAIRS_DOWN = 2,
    ET_BAT         = 3,
    ET_FIREFLY     = 4,
    ET_CROC        = 5,
    ET_DEER        = 6,
    ET_SHADOW      = 7, // not a real entity
    ET_STATUE      = 8,
} entity_type_index;

typedef struct teleport_target {
    int level;
    int x;
    int y;
} teleport_target;

typedef struct entity_type {
    // render data
    char letter;
    struct Color color_bg;
    struct Color color_main;

    entity_behaviour default_behav;
    // i -> acts every i turns
    int turns;
    bool solid;

    const char *description;
} entity_type;

struct entity {
    enum entity_type_index type;
    entity_behaviour en_behav;
    int x;
    int y;

    // +1 every update
    int tick;
    unsigned int effects[NUM_EFFECT];

    int max_health;
    int health;

    // 'components' that an entity might or might not have
    struct light_source *light;
    struct entity *target; // for aggressive and afraid monsters
    struct menu *info_menu;

    struct teleport_target t_target;
};
typedef struct entity entity;

entity *new_entity(int x, int y, int type);
void free_entity(entity *e);
entity *new_firefly(int x, int y);
entity *new_bat(int x, int y, entity *p);
entity *new_deer(int x, int y, entity *p);
entity *new_croc(int x, int y, entity *p);

void update_entity(struct entity *e, struct level *lev);
bool move_entity(entity *e, struct level *lev, int dx, int dy);
void hit_entity(entity *e, int hp, struct level *lev);

entity_type get_en_type(entity e);

void player_interact(entity *e, entity *p, struct level *lev);

#endif