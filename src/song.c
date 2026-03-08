#include "song.h"
#include "entity/entity.h"
#include "entity/player.h"
#include "level/level.h"
#include "logger.h"
#include "utils.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char songs[SONG_NUM][SONG_LEN + 1];
bool discovered[SONG_NUM];

int notes                                  = 0;
char buffer[SONG_LEN + 1]                  = {'\0'};
char descriptions[SONG_NUM][SONG_DESC_LEN] = {
    "None",               // 0
    "Song of light",      // 1
    "Song of calm",       // 2
    "Song of fear",       // 3
    "Song of mapping",    // 4
    "Song of levitation", // 5
    "Song of win",        // 6
};

void init_songs()
{
    // i = 1 because 0 is SONG_NONE
    for (int i = 1; i < SONG_NUM; i++) {
        // for debug only!
        discovered[i] = false;

        printf("Songs (looking at this counts as cheating!):\n");

        for (int j = 0; j < SONG_LEN; j++) {
            songs[i][j] = rand() % (MAX_NOTE - 'A' + 1) + 65;
        }
        songs[i][SONG_LEN] = '\0';
        printf("%6s: %s\n", songs[i], descriptions[i]);

        // check that this is different from the previous songs
        for (int j = 0; j < i; j++) {
            if (strncmp(songs[i], songs[j], SONG_LEN) == 0) {
                i--;
                break;
            }
        }
    }
}

void reset_song_buffer()
{
    for (int i = 0; i < SONG_LEN; i++) {
        buffer[i] = '\0';
    }
    notes = 0;
}

void add_note(char n)
{
    if (n < 'A' || n > MAX_NOTE || notes >= SONG_LEN)
        return;
    buffer[notes] = n;
    notes++;
}

void remove_note()
{
    if (notes <= 0)
        return;
    notes--;
    buffer[notes] = '\0';
}

void get_song_buffer(char *str) { strncpy(str, buffer, 6); }

bool confirm_notes(level *lev)
{
    if (notes != SONG_LEN)
        return false;

    song_index i = get_song_index(buffer);
    if (i == 0) {
        new_message("This song isn't special");
        return false;
    }
    discovered[i] = 1;

    entity *p = get_player_data()->player;
    list *iter;
    entity *e;

    // ACTUAL SONG LOGIC HERE
    switch (i) {
    case SONG_LIGHT:
#define SONG_LIGHT_TURNS 200
        get_player_data()->magic_light = SONG_LIGHT_TURNS;
        p->light->radius               = SONG_LIGHT_TURNS / 20.0;
        p->light->strength             = (SONG_LIGHT_TURNS / 20.0) + 2;
        break;
    case SONG_TAME:
        iter = lev->entities->next;
        while (iter) {
            e = iter->arg;
            // an entity chills out if...
            if ((e->en_behav == WANDER ||
                 e->en_behav == AFRAID) // it's afraid (or already chill)
                // && get_light(lev, e->x, e->y, CH_FOV) // it is in fov
                && e->type != ET_PLAYER) // it is not the player
                set_effect(e, EFF_CALM, 100);
            iter = iter->next;
        }
        break;
    case SONG_FEAR:
        iter = lev->entities->next;
        while (iter) {
            e = iter->arg;
            if ((e->en_behav == WANDER || e->en_behav == AFRAID ||
                 e->en_behav == AGGRESSIVE) // its not a statue or similar
                // && get_light(lev, e->x, e->y, CH_FOV) // it is in fov
                && e->type != ET_PLAYER) // it is not the player
                set_effect(e, EFF_FEAR, 100);
            iter = iter->next;
        }
        break;
    case SONG_MAP:
#define SONG_MAP_DIST 30
#define SONG_MAP_DIST_SQ 900
        for (int xx = -SONG_MAP_DIST; xx <= SONG_MAP_DIST; xx++) {
            for (int yy = -SONG_MAP_DIST; yy <= SONG_MAP_DIST; yy++) {
                if (xx * xx + yy * yy < SONG_MAP_DIST_SQ) {
                    set_memory(lev, p->x + xx, p->y + yy, true);
                }
            }
        }
        break;
    case SONG_LEVITATE:
        new_message("You were not supposed to sing this!");
        break;
    case SONG_WIN:
        get_player_data()->win = true;
        break;
    default:
        break;
    }

    char mes[LOG_MAX_CHARS];
    snprintf(mes, LOG_MAX_CHARS, "You sing %s: %s", buffer, descriptions[i]);
    new_message(mes);
    return true;
}

// This string will be dispayed
// It must have size SONG_INFO_LEN
void print_songs_info(char *str)
{
    char known_songs[KNOWN_SONGS_STR_LEN] = "";
    for (int i = 1; i < SONG_NUM; i++) {
        if (discovered[i]) {
            strncat(known_songs, songs[i], 6);
            strncat(known_songs, " - ", 4);
            strncat(known_songs, descriptions[i], SONG_DESC_LEN);
            strncat(known_songs, "\n", 2);
        }
    }

    snprintf(str, SONG_INFO_LEN,
             "Type notes (A-G)\n"
             "%s\n"
             "Known songs:\n"
             "%s",
             buffer, known_songs);
}

const char *get_song_at_index(song_index si) { return songs[si]; }

song_index get_song_index(char song[SONG_LEN])
{
    for (int i = 1; i < SONG_NUM; i++) {
        if (!strncmp(song, songs[i], 6)) {
            return i;
        }
    }
    return 0;
}
