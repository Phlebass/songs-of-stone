#include "entity.h"
#include "level.h"
#include "light.h"
#include "logger.h"
#include "renderer.h"
#include <stdio.h>
#include <stdlib.h>

#define DIST_SQ(x1, y1, x2, y2)                                                \
    (x2 - (x1)) * (x2 - (x1)) + (y2 - (y1)) * (y2 - (y1))

#define NUM_ENT 5

//  {letter, cback, cmain, behav, solid, description}
static struct entity_type ent_types[NUM_ENT] = {
    // 0 - 4
    {'@', PL_DEF_BG, WHITE, UNDEF, true, "That's you :)"},
    {'<', PL_DEF_BG, PL_GRAY_WHITE, STILL, false, "Stairs up"},
    {'>', PL_DEF_BG, PL_GRAY_WHITE, STILL, false, "Stairs down"},
    {'b', PL_DEF_BG, PL_ORANGE, AFRAID, true, "Bat"},
    {0x86, PL_DEF_BG, PL_BLUE_DARK, WANDER, true, "Firefly"},
};
#define ET_WRONG                                                               \
    (entity_type){'?', PINK, YELLOW, UNDEF, false, "something wrong..."}

entity_type get_en_type(entity e)
{
    int t = e.type;
    if (t >= 0 && t < NUM_ENT) {
        return ent_types[t];
    }
    return ET_WRONG;
}

entity *new_entity(int x, int y, int type)
{
    entity *e = malloc(sizeof(entity));
    e->x = x;
    e->y = y;
    e->type = type;
    e->en_behav = ent_types[type].default_behav;
    e->light = NULL;
    e->target = NULL;
    return e;
}

entity *new_firefly(int x, int y)
{
    entity *e = new_entity(x, y, ET_FIREFLY);
    e->light = new_light_source(x, y, 3, CH_LIGHT);
    e->light->strength = 5;
    return e;
}

entity *new_bat(int x, int y, entity *p)
{
    entity *e = new_entity(x, y, ET_BAT);
    e->target = p;
    return e;
}

// some local update functions
void update_entity_wander(entity *e, struct level *lev);
void update_entity_escape(entity *e, struct level *lev);

void update_entity(struct entity *e, struct level *lev)
{

    switch (e->en_behav) {
    case WANDER:
        update_entity_wander(e, lev);
        break;
    case AFRAID:
        if (e->target == NULL) {
            update_entity_wander(e, lev);
            break;
        }
#define ESC_DIST_SQ 4 * 4 // escape distance squared
        if (DIST_SQ(e->x, e->y, e->target->x, e->target->y) >= ESC_DIST_SQ) {
            update_entity_wander(e, lev);
        } else {
            update_entity_escape(e, lev);
        }
        break;
    case UNDEF:
    case STILL:
    case AGGRESSIVE:
        break;
    }

    if (e->light) {
        e->light->x = e->x;
        e->light->y = e->y;
        cast_light(lev, e->light);
    }
}

bool move_entity(entity *e, level *lev, int dx, int dy)
{
    if (get_solid_or_occupied(lev, e->x + dx, e->y + dy)) {
        // if (get_solid_or_occupied(lev, e->x, e->y + dy)) {
        //     if (get_solid_or_occupied(lev, e->x + dx, e->y)) {
        //         return false;
        //     } else {
        //         e->x += dx;
        //         return true;
        //     }
        // } else {
        //     e->y += dy;
        //     return true;
        // }
        return false;
    }
    e->x += dx;
    e->y += dy;
    return true;
}

void update_entity_wander(entity *e, struct level *lev)
{
    int dx = rand() % 3 - 1;
    int dy = rand() % 3 - 1;
    move_entity(e, lev, dx, dy);
}

void update_entity_escape(entity *e, struct level *lev)
{
    // check the surrounding 8 squares
    // choose the one that maximises the distance from target

    int mxx = e->x, myy = e->y;
    int max_d_sq = DIST_SQ(mxx, myy, e->target->x, e->target->y);
    for (int xx = e->x - 1; xx <= e->x + 1; xx++) {
        for (int yy = e->y - 1; yy <= e->y + 1; yy++) {
            if (!get_solid_or_occupied(lev, xx, yy)) {
                int new_d = DIST_SQ(xx, yy, e->target->x, e->target->y);
                if (new_d > max_d_sq) {
                    max_d_sq = new_d;
                    mxx = xx;
                    myy = yy;
                }
            }
        }
    }
    // no need to call the move function
    e->x = mxx;
    e->y = myy;
}

void player_interact(entity *e, entity *p, struct log_handler *lh)
{
    switch (e->type) {
    case ET_PLAYER:
    case EN_STAIRS_UP:
    case EN_STAIRS_DOWN:
    case ET_BAT:
        new_message(lh, "The bat squeaks; he's terrified!");
        break;
    case ET_FIREFLY:
        new_message(lh, "The firefly doesn't seem to care");
        break;
        break;
    }
}
