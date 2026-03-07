#include "statue.h"
#include "../menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STATUES_NUM 15
struct statue *statues;
int statues_head = 0;

const char *ruin_chars = "*.'\"-";
#define RAND_RUIN_CHAR ruin_chars[rand() % 5];

// types of statues
// see song_index in song.h
struct statue statue_archetypes[] = {
    // 0: none
    {"Ruined statue",
     "The statue is too ruined "
     "to recognise anything",             ""},
    // 1: light
    {"Statue of a monkey priestess",
     "One hand held up towards the light\n"
     "She chants an hymn to brightness.", ""},
    // 2: tame
    {"Statue of a monkey pilgrim",
     "He sits below a wide old tree\n"
     "and sings with all of nature.",     ""},
    // 3:fear
    {"Statue of a monkey warrior",
     "He boldly wields an iron rod\n"
     "and screams a song of battle!",     ""},
};

void generate_statues()
{
    statues = malloc(STATUES_NUM * sizeof(struct statue));

    for (int i = 0; i < STATUES_NUM; i++) {
        statues[i] = statue_archetypes[i % 3 + 1];
        strncpy(statues[i].song, get_song_at_index(i % 3 + 1), SONG_LEN);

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
