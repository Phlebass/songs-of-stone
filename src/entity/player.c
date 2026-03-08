
#include "player.h"
#include "../level/level.h"
#include "../logger.h"
#include "entity.h"
#include <stdlib.h>
#include <string.h>

#define DIST_SQ(x1, y1, x2, y2)                                                \
    (x2 - (x1)) * (x2 - (x1)) + (y2 - (y1)) * (y2 - (y1))

struct player_data player_data = {NULL, NULL, 0, 0, 0};

void init_player_data()
{
    if (player_data.player != NULL)
        free(player_data.player);
    player_data.player                  = new_entity(0, 0, ET_PLAYER);
    player_data.player->light           = new_light_source(0, 0, 0, CH_LIGHT);
    player_data.player->light->strength = 0;
    player_data.player_fov              = new_light_source(0, 0, 50.0, CH_FOV);
    player_data.win                     = false;
    player_data.died                    = false;
}

struct player_data *get_player_data() { return &player_data; }

void update_player(level *lev)
{
    entity *p                 = player_data.player;
    player_data.player_fov->x = p->x;
    player_data.player_fov->y = p->y;

    // particular effects
    if (p->type == ET_PLAYER && get_total_light(lev, p->x, p->y) <= 0) {
        p->effects[EFF_DARK] += 2;
    } else if (p->type == ET_PLAYER) {
        p->effects[EFF_DARK] = 0;
    }

    if (player_data.magic_light > 0) {
        p->light->radius   = player_data.magic_light / 20.0;
        p->light->strength = p->light->radius + 2;
        player_data.magic_light--;
    } else {
        p->light->radius   = 0;
        p->light->strength = 0;
    }

// consequences of effects
#define DARK_COUNT 10
    if (p->type == ET_PLAYER) {
        if (p->effects[EFF_DARK] == DARK_COUNT) {
            new_message(
                "It's pitch black. You are likely to be eaten by a grue...");
        } else if (p->effects[EFF_DARK] == DARK_COUNT * 2) {
            new_message(
                "You feel a presence getting closer in the dark... run!");
        } else if (p->effects[EFF_DARK] >= DARK_COUNT * 3) {
            hit_entity(p, 1, lev);
        }
    }
}

bool player_jump(level *lev, int tx, int ty)
{
    entity *p = player_data.player;
    if (DIST_SQ(p->x, p->y, tx, ty) == 5 &&
        !get_solid_or_occupied(lev, tx, ty)) {
        teleport_player(tx, ty);
        return true;
    }
    return false;
}

void teleport_player(int nx, int ny)
{
    entity *p                 = player_data.player;
    p->x                      = nx;
    p->y                      = ny;
    p->light->x               = nx;
    p->light->y               = ny;
    player_data.player_fov->x = nx;
    player_data.player_fov->y = ny;
}