#include "statue.h"
#include "../menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STATUES_NUM 20
struct statue *statues = NULL;
int statues_head;

const char *ruin_chars = "*.'\"-";
#define RAND_RUIN_CHAR ruin_chars[rand() % 5];

// types of statues
// see song_index in song.h
struct statue statue_archetypes[] = {
    // 0: none
    {"Ruined statue",
     "The statue is too ruined"
     "to recognise anything",               ""},
    // 1: light
    {"Statue of a monkey priestess",
     "One hand held up towards the light\n"
     "She chants an hymn to brightness.",   ""},
    // 2: tame
    {"Statue of a monkey pilgrim",
     "He sits below a wide old tree\n"
     "and sings with all of nature.",       ""},
    // 3:fear
    {"Statue of a monkey warrior",
     "He boldly wields an iron rod\n"
     "and screams a song of battle!",       ""},
    // 4: long A
    {"Statue of a monkey king",
     "The inscription tells the story\n"
     "of an ancient monkey king.\n"
     "He saved his land and people\n"
     "With a powerful lost song",           ""},
    // 5: long B
    {"Statue of a crocodile",
     "When the water turned to dust\n"
     "and the Sun had lef- the sky\n"
     "The ,isest chiefs of croc.diles\n"
     "-'**,, i'g '-.*,\" ,.-.*-,..-,'",     ""},
    // 6: long C
    {"Statue of a mushroom",
     "You dont understand the mushroom alphabet\n"
     "But you recognise some note symbols", ""},
    // 7: long D
    {"Broken statue of a mouse",
     "This statue was probably destroyed\n"
     "during the war of mice and frogs\n"
     "but you can still notice some notes", ""},
};

void generate_statues()
{
    if (statues != NULL)
        free(statues);
    statues      = malloc(STATUES_NUM * sizeof(struct statue));
    statues_head = 0;

    // normal statues are generated
    // those will be scattered randomly across the levels
    int offset = rand() % 3;
    int index  = 0;

    for (int i = 0; i < STATUES_NUM; i++) {
        index      = (i + offset) % 3 + 1;
        statues[i] = statue_archetypes[index];

        // ruin the description of the statue
        int j = 0;
        while (statues[i].description[j] != '\0') {
            if (rand() % 10 == 0 && statues[i].description[j] != '\n')
                statues[i].description[j] = RAND_RUIN_CHAR;
            j++;
        }

        strncpy(statues[i].song, get_song_at_index(index), SONG_LEN);

        // remove some chars
        int a = rand() % SONG_LEN;
        int b = rand() % SONG_LEN;
        int c = rand() % SONG_LEN;
        while (a == b || a == c || b == c) {
            b = rand() % SONG_LEN;
            c = rand() % SONG_LEN;
        }
        statues[i].song[a] = RAND_RUIN_CHAR;
        statues[i].song[b] = RAND_RUIN_CHAR;
        statues[i].song[c] = RAND_RUIN_CHAR;
    }

    // for these statues, the ruined charachters are not random
    // but these pattern aare randomly shifted

    int shifto = rand() % 6;
    int shiftv = rand() % 4;
    // indices in the arrays
#define _IV(i) (i + shiftv) % 4
#define _IO(j) (j + shifto) % 6
    const char *ruin_patterns[4] = {
        "-1---1", //
        "1---1-", //
        "--1--1", //
        "1--1-1", //
    };

    // for the fancy statues, we ruin the description and the song
    // directy in the archetype (there only is one copy);
    for (int i = STF_KING; i <= STF_MOUS; i++) {

        strncpy(statue_archetypes[i].song, get_song_at_index(SONG_WIN),
                SONG_LEN);
        for (int j = 0; j < SONG_LEN; j++) {
            if (ruin_patterns[_IV(i)][_IO(j)] == '-')
                statue_archetypes[i].song[j] = RAND_RUIN_CHAR;
        }

        // description
        // we only ruin monkey and croc statue
        if (i != STF_KING && i != STF_CROC)
            continue;
        int j = 0;
        while (statue_archetypes[i].description[j] != '\0') {
            if (rand() % 10 == 0 && statue_archetypes[i].description[j] != '\n')
                statue_archetypes[i].description[j] = RAND_RUIN_CHAR;
            j++;
        }
    }
}

// "takes" a statue to be inserted in a level
// every statue is unique, and can be "taken" only once
// the statue data is contained in the entity menu
struct entity *take_statue(int x, int y)
{
    entity *e = new_entity(x, y, ET_STATUE);
    struct statue s;
    if (statues_head >= STATUES_NUM) {
        s = statue_archetypes[0];
    } else {
        s = statues[statues_head];
        statues_head++;
        if (statues_head >= STATUES_NUM) {
            free(statues);
        }
    }

    // generate an info menu
#define __L (STATUE_TITL_LEN + STATUE_DESC_LEN + SONG_LEN + 10)
    char buf[__L];
    snprintf(buf, __L, "%s\n\n%s\n\n%s", s.title, s.description, s.song);
    e->info_menu = new_menu(MENU_DEF_X, MENU_DEF_Y, buf);

    return e;
}

struct entity *get_fancy_statue(int x, int y, enum statue_type type)
{
    entity *e       = new_entity(x, y, ET_STATUE);
    struct statue s = statue_archetypes[type];

    // generate an info menu
#define __L (STATUE_TITL_LEN + STATUE_DESC_LEN + SONG_LEN + 10)
    char buf[__L];
    snprintf(buf, __L, "%s\n\n%s\n\n%s", s.title, s.description, s.song);
    e->info_menu = new_menu(MENU_DEF_X, MENU_DEF_Y, buf);

    return e;
}