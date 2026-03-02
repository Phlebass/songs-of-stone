#ifndef ENTITY_H
#define ENTITY_H

#include "../include/raylib.h"

struct level;
struct teleport_target;
struct log_handler;

typedef enum entity_behaviour {
    UNDEF = 0,
    STILL = 1,
    WANDER = 2,
    AFRAID = 3,
    AGGRESSIVE = 4
} entity_behaviour;

// see entity.c
typedef enum entity_type_index {
    ET_PLAYER = 0,
    EN_STAIRS_UP = 1,
    EN_STAIRS_DOWN = 2,
    ET_BAT = 3,
    ET_FIREFLY = 4,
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
    bool solid;

    const char *description;
} entity_type;

struct entity {
    enum entity_type_index type;
    entity_behaviour en_behav;
    int x;
    int y;

    // 'components' that an entity might or might not have
    struct light_source *light;
    struct entity *target; // for aggressive and afraid monsters

    struct teleport_target t_target;
};
typedef struct entity entity;

entity *new_entity(int x, int y, int type);
entity *new_firefly(int x, int y);
entity *new_bat(int x, int y, entity *p);

void update_entity(struct entity *e, struct level *lev);
bool move_entity(entity *e, struct level *lev, int dx, int dy);

entity_type get_en_type(entity e);

void player_interact(entity *e, entity *p, struct log_handler *lh);

#endif