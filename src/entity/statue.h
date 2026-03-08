#ifndef STATUE_H
#define STATUE_H

#include "../song.h"
#include "entity.h"

struct menu;
struct entity;

enum language {
    LANG_MONKEY = 1,
    LANG_MUSHROOM,
};

enum statue_type {
    STN_NONE = 0,
    STN_LIGHT,
    STN_TAME,
    STN_FEAR,
    STF_KING = 4,
    STF_CROC,
    STF_FUNG,
    STF_MOUS,
};

#define STATUE_TITL_LEN 50
#define STATUE_DESC_LEN 500
struct statue {
    char title[STATUE_TITL_LEN];
    char description[STATUE_DESC_LEN];
    char song[SONG_LEN];
    enum language lang;
    enum entity_type_index type;
};

void generate_statues();

// "takes" a statue to be inserted in a level
// every statue is unique, and can be "taken" only once
// the statue data is contained in the entity menu
struct entity *take_statue(int x, int y);
struct entity *get_fancy_statue(int x, int y, enum statue_type type);

#endif