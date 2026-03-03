#include "entity.h"
#include "level/level.h"
#include "level/light.h"
#include "logger.h"
#include "renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIST_SQ(x1, y1, x2, y2)                                                \
    (x2 - (x1)) * (x2 - (x1)) + (y2 - (y1)) * (y2 - (y1))

#define NUM_ENT 8

//  {letter, cback, cmain, behav, solid, description}
static struct entity_type ent_types[NUM_ENT] = {
    // 0 - 4
    {'@', PL_DEF_BG, WHITE, UNDEF, 1, true, "That's you :)"},
    {'<', PL_DEF_BG, PL_GRAY_WHITE, STILL, 1, false, "Stairs up"},
    {'>', PL_DEF_BG, PL_GRAY_WHITE, STILL, 1, false, "Stairs down"},
    {'b', PL_DEF_BG, PL_ORANGE, AFRAID, 1, true, "Bat"},
    {0x86, PL_DEF_BG, PL_BLUE_DARK, WANDER, 1, true, "Firefly"},
    {'c', PL_DEF_BG, PL_CYAN_DARK, AGGRESSIVE, 2, true, "Crocodile"},
    {'u', PL_DEF_BG, PL_SAND, AFRAID, 1, true, "Deer"},
    {' ', BLANK, BLANK, UNDEF, 1, false, ""},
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
    entity *e   = malloc(sizeof(entity));
    e->x        = x;
    e->y        = y;
    e->type     = type;
    e->en_behav = ent_types[type].default_behav;
    e->tick     = 0;
    for (int i = 0; i < NUM_EFFECT; i++) {
        e->effects[i] = 0;
    }
    e->max_health = 3;
    e->health     = 3;
    e->light      = NULL;
    e->target     = NULL;
    return e;
}

entity *new_firefly(int x, int y)
{
    entity *e          = new_entity(x, y, ET_FIREFLY);
    e->light           = new_light_source(x, y, 3, CH_LIGHT);
    e->light->strength = 5;
    return e;
}

entity *new_bat(int x, int y, entity *p)
{
    entity *e = new_entity(x, y, ET_BAT);
    e->target = p;
    return e;
}

entity *new_deer(int x, int y, entity *p)
{
    entity *e = new_entity(x, y, ET_DEER);
    e->target = p;
    return e;
}

entity *new_croc(int x, int y, entity *p)
{
    entity *e = new_entity(x, y, ET_CROC);
    e->target = p;
    return e;
}

// some local update functions
static void update_entity_wander(entity *e, struct level *lev);
static void update_entity_escape(entity *e, struct level *lev);
static void update_entity_attack(entity *e, struct level *lev);
static void update_player(entity *p, level *lev);
static void hit_entity(entity *e, int hp, level *lev);

void update_entity(struct entity *e, struct level *lev)
{
    // tick
    e->tick++;
    if (e->tick == 1024)
        e->tick = 0;

    // effects: every turn they count down
    for (int i = 0; i < NUM_EFFECT; i++) {
        if (e->effects[i] > 0)
            e->effects[i]--;
    }

    // actual update
    if (e->tick % get_en_type(*e).turns != 0) {
        return;
    }
    switch (e->en_behav) {
    case WANDER:
        update_entity_wander(e, lev);
        break;
    case AFRAID:
        if (e->target == NULL) {
            update_entity_wander(e, lev);
            break;
        }
#define ESC_DIST_SQ 30 // escape distance squared
        if (DIST_SQ(e->x, e->y, e->target->x, e->target->y) >= ESC_DIST_SQ) {
            update_entity_wander(e, lev);
        } else {
            update_entity_escape(e, lev);
        }
        break;
    case AGGRESSIVE:
        if (e->target == NULL) {
            update_entity_wander(e, lev);
            break;
        }
#define ATC_DIST_SQ 30 // attack distance squared
        if (DIST_SQ(e->x, e->y, e->target->x, e->target->y) >= ESC_DIST_SQ) {
            update_entity_wander(e, lev);
        } else {
            update_entity_attack(e, lev);
        }
        break;
        break;
    case UNDEF:
    case STILL:
        break;
    }

    if (e->type == ET_PLAYER)
        update_player(e, lev);

    if (e->light) {
        e->light->x = e->x;
        e->light->y = e->y;
        cast_light(lev, e->light);
    }

    // this must be after the lights
    if (e->type == ET_PLAYER)
        update_player(e, lev);
}

void update_player(entity *p, level *lev)
{
    // particular effects
    if (p->type == ET_PLAYER && get_total_light(lev, p->x, p->y) <= 0) {
        p->effects[EFF_DARK] += 2;
    } else if (p->type == ET_PLAYER) {
        p->effects[EFF_DARK] = 0;
    }

    // consequences of effects
    if (p->type == ET_PLAYER) {
        if (p->effects[EFF_DARK] == 5) {
            new_message("You feel a presence assembling in the dark...");
        } else if (p->effects[EFF_DARK] == 10) {
            new_message("The dark feels heavy and aggressive...");
        } else if (p->effects[EFF_DARK] >= 15) {
            hit_entity(p, 1, lev);
        }
    }

    // the target of player contains its fov
    p->target->x = p->x;
    p->target->y = p->y;
    update_entity(p->target, lev);
}

bool move_entity(entity *e, level *lev, int dx, int dy)
{
    if (get_solid_or_occupied(lev, e->x + dx, e->y + dy)) {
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
                    mxx      = xx;
                    myy      = yy;
                }
            }
        }
    }
    // no need to call the move function
    e->x = mxx;
    e->y = myy;
}

void update_entity_attack(entity *e, level *lev)
{
    // check the surrounding 8 squares
    // choose the one that minimizez the distance from target

    int mxx = e->x, myy = e->y;
    int cur_dist = DIST_SQ(mxx, myy, e->target->x, e->target->y);

    if (cur_dist <= 2) {
        // attack!
        hit_entity(e->target, 1, lev);
    }

    for (int xx = e->x - 1; xx <= e->x + 1; xx++) {
        for (int yy = e->y - 1; yy <= e->y + 1; yy++) {
            if (!get_solid_or_occupied(lev, xx, yy)) {
                int new_d = DIST_SQ(xx, yy, e->target->x, e->target->y);
                if (new_d < cur_dist) {
                    cur_dist = new_d;
                    mxx      = xx;
                    myy      = yy;
                }
            }
        }
    }
    // no need to call the move function: we already checked if the tile is
    // free
    e->x = mxx;
    e->y = myy;
}

static void hit_entity(entity *e, int hp, level *lev)
{
    e->health -= hp;
    if (e->type == ET_PLAYER) {
        char buffer[40];
        snprintf(buffer, 39, "You are hit! Your hp is %d/%d", e->health,
                 e->max_health);
        new_message(buffer);
    }
    if (e->health <= 0) {
        if (e->type == ET_PLAYER) {
            new_message("You died!!!");
        } else {
            new_message("Something died");
            remove_entity(lev, e);
        }
    }
}

void player_interact(entity *e, entity *p)
{
    switch (e->type) {
    case ET_PLAYER:
    case ET_STAIRS_UP:
    case ET_STAIRS_DOWN:
    case ET_SHADOW:
        break;
    case ET_BAT:
        new_message("The bat squeaks; he's terrified!");
        break;
    case ET_FIREFLY:
        new_message("The firefly doesn't seem to care");
        break;
    case ET_CROC:
        new_message("The crocodile is angry!");
        break;
    case ET_DEER:
        new_message("The deer is desperatly trying to flee");
        break;
    }
}

void print_et_description(char *str, int size, entity e)
{
    if (e.en_behav == AGGRESSIVE)
        snprintf(str, size, "%s%s", get_en_type(e).description,
                 " (aggressive)");
    else if (e.en_behav == AFRAID)
        snprintf(str, size, "%s%s", get_en_type(e).description, " (afraid)");
    else
        strncpy(str, get_en_type(e).description, size);
}