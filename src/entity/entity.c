#include "entity.h"
#include "../level/level.h"
#include "../level/light.h"
#include "../logger.h"
#include "../renderer.h"
#include "../song.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIST_SQ(x1, y1, x2, y2)                                                \
    (x2 - (x1)) * (x2 - (x1)) + (y2 - (y1)) * (y2 - (y1))

#define NUM_ENT 9

//  {letter, cback, cmain, behav, turns, solid, description}
static struct entity_type ent_types[NUM_ENT] = {
    // 0 - 4
    {'@',  PL_DEF_BG, WHITE,         UNDEF,      1, true,  "That's you :)"},
    {'<',  PL_DEF_BG, PL_GRAY_WHITE, STILL,      1, false, "Stairs up"    },
    {'>',  PL_DEF_BG, PL_GRAY_WHITE, STILL,      1, false, "Stairs down"  },
    {'b',  PL_DEF_BG, PL_ORANGE,     AFRAID,     1, true,  "Bat"          },
    {0x86, PL_DEF_BG, PL_BLUE_DARK,  WANDER,     1, true,  "Firefly"      },

    // 5 - 9
    {'c',  PL_DEF_BG, PL_CYAN_DARK,  AGGRESSIVE, 2, true,  "Crocodile"    },
    {'u',  PL_DEF_BG, PL_SAND,       AFRAID,     1, true,  "Deer"         },
    {' ',  BLANK,     BLANK,         UNDEF,      1, false, ""             },
    {0xEA, PL_DEF_BG, PL_GRAY_WHITE, STILL,      1, true,  "Statue"       },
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

// updates the hint notes for the bat
static void bat_set_notes(entity *e);

entity *new_entity(int x, int y, entity_type_index type)
{
    // standard init
    entity *e   = malloc(sizeof(entity));
    e->x        = x;
    e->y        = y;
    e->type     = type;
    e->en_behav = ent_types[type].default_behav;
    e->tick     = rand() % 6;

    for (int i = 0; i < EFFECT_NUM; i++) {
        e->effects[i] = 0;
    }
    e->max_health = 5;
    e->health     = 5;
    e->light      = NULL;
    // for non-player entities, the player is the default target
    e->target    = (type == ET_PLAYER) ? NULL : get_player_data()->player;
    e->info_menu = NULL;

    // type-specific stuff
    switch (type) {
    case ET_BAT:
        e->target = get_player_data()->player;
        e->hint   = "123";
        bat_set_notes(e);
        break;
    case ET_FIREFLY:
        e->light           = new_light_source(x, y, 3.5, CH_LIGHT);
        e->light->strength = 5;
        break;
    case ET_STAIRS_UP:
        e->light           = new_light_source(x, y, 2.7, CH_LIGHT);
        e->light->strength = 5;
        break;

    case ET_CROC:
    case ET_DEER:
    case ET_PLAYER:
    case ET_STAIRS_DOWN:
    case ET_SHADOW:
    case ET_STATUE:
    default:
        break;
    }

    return e;
}

void free_entity(entity *e)
{
    if (e->light)
        free(e->light);
    free(e);
}

static void bat_set_notes(entity *e)
{
    int song_start   = rand() % (SONG_LEN - 2);
    const char *song = get_song_at_index(SONG_MAP);
    e->hint          = malloc(sizeof(char) * 4);
    e->hint[0]       = song[song_start];
    e->hint[1]       = song[song_start + 1];
    e->hint[2]       = song[song_start + 2];
    e->hint[3]       = '\0';
}

// some local update functions
static void update_entity_wander(entity *e, struct level *lev);
static void update_entity_escape(entity *e, struct level *lev);
static void update_entity_attack(entity *e, struct level *lev);

void update_entity(struct entity *e, struct level *lev)
{
    // tick
    e->tick++;
    if (e->tick == 1024)
        e->tick = 0;

    // tame and fear effects are about to expire
    if (e->effects[EFF_FEAR] == 1 || e->effects[EFF_CALM] == 1) {
        e->en_behav = get_en_type(*e).default_behav;
    }

    // effects: every turn they count down
    for (int i = 0; i < EFFECT_NUM; i++) {
        if (e->effects[i] > 0)
            e->effects[i]--;
    }

    if (e->type == ET_BAT && e->tick % 20 == 0) {
        bat_set_notes(e);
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

    if (e->light) {
        e->light->x = e->x;
        e->light->y = e->y;
    }

    if (e->type == ET_PLAYER)
        update_player(lev);
}

bool move_entity(entity *e, level *lev, int dx, int dy)
{
    if (get_solid_or_occupied(lev, e->x + dx, e->y + dy)) {
        // if the player hits a wall in the dark
        if (e->type == ET_PLAYER && get_solid(lev, e->x + dx, e->y + dy) &&
            get_total_light(lev, e->x + dx, e->y + dy) == 0) {
            set_memory(lev, e->x + dx, e->y + dy, 1);
            new_message("You hit a wall");
            return true;
        }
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

void hit_entity(entity *e, int hp, level *lev)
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
            // nothing, the main cicle will notice
        } else {
            new_message("Something died");
            remove_entity(lev, e);
        }
    }
}

void player_interact(entity *e, entity *p, level *lev)
{
    switch (e->type) {
    case ET_PLAYER:
    case ET_STAIRS_UP:
    case ET_STAIRS_DOWN:
    case ET_SHADOW:
        break;
    case ET_BAT:
        if (e->en_behav == AFRAID)
            new_message("The bat squeaks; he's terrified!");
        else {
            char buf[LOG_MAX_CHARS];
            snprintf(buf, LOG_MAX_CHARS,
                     "The bat sings to see. You hear the notes %3s", e->hint);
            new_message(buf);
        }
        break;
    case ET_FIREFLY:
        if (e->en_behav == AFRAID)
            new_message("The firefly just wants to get away.");
        else
            new_message("The firefly doesn't seem to care.");
        break;
    case ET_CROC:
        if (e->en_behav == AGGRESSIVE)
            new_message("The crocodile is angry!");
        else if (e->en_behav == AFRAID)
            new_message("The crocodile seems scared... of you!?");
        else if (e->en_behav == WANDER)
            new_message("The crocodile seems oddly chill.");
        break;
    case ET_DEER:
        if (get_player_data()->is_riding) {
            new_message("The deer looks at you and you mount, puzzled.");
            break;
        } else if (e->en_behav == AFRAID) {
            new_message("The deer is desperately trying to escape!");
        } else {
            new_message("You convince the deer to let you ride it.");
            get_player_data()->is_riding = true;
            p->x                         = e->x;
            p->y                         = e->y;
            remove_entity(lev, e);
            free_entity(e);
        }
        break;
    case ET_STATUE:
        new_message("You gaze at the statue. E(x)amine it for more details.");
        break;
    }
}

void set_effect(entity *e, effect ei, int n)
{
    if (ei < 0 || ei >= EFFECT_NUM)
        return;
    if (ei == EFF_FEAR)
        e->en_behav = AFRAID;
    else if (ei == EFF_CALM)
        e->en_behav = WANDER;
    e->effects[ei] = n;
}

int get_effect_counter(entity e, effect ei)
{
    if (ei < 0 || ei >= EFFECT_NUM)
        return -1;
    return e.effects[ei];
}