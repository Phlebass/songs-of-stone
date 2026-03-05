#include "song.h"
#include "entity/player.h"
#include "level/level.h"
#include "logger.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

char songs[SONG_NUM][SONG_LEN];
bool discovered[SONG_NUM] = {0};

int notes                                  = 0;
char buffer[SONG_LEN]                      = {'\0'};
char descriptions[SONG_LEN][SONG_DESC_LEN] = {
    "None",               // 0
    "Song of light",      // 1
    "Song of taming",     // 2
    "Song of fear",       // 3
    "Song of mapping",    // 4
    "Song of levitation", // 5
};

void init_songs()
{
    // i = 1 because 0 is SONG_NONE
    for (int i = 1; i < SONG_NUM; i++) {
        for (int j = 0; j < SONG_LEN; j++) {
            songs[i][j] = i + 64;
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

    // ACTUAL SONG LOGIC HERE
    switch (i) {
    case SONG_LIGHT:
        get_player_data()->magic_light = 50;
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

song_index get_song_index(char song[SONG_LEN])
{
    for (int i = 1; i < SONG_NUM; i++) {
        if (!strncmp(song, songs[i], 6)) {
            return i;
        }
    }
    return 0;
}
