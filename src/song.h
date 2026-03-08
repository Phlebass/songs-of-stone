#ifndef SONG_H
#define SONG_H

#include <stdbool.h>

struct level;

#define SONG_LEN 6
#define MAX_NOTE 'G'
#define SONG_DESC_LEN 20
#define KNOWN_SONGS_STR_LEN (SONG_NUM * (SONG_LEN + 3 + SONG_DESC_LEN))
#define SONG_INFO_LEN (KNOWN_SONGS_STR_LEN + (SONG_LEN * SONG_NUM) + 50)

#define SONG_NUM 7
typedef enum song_index {
    SONG_NONE     = 0,
    SONG_LIGHT    = 1,
    SONG_TAME     = 2,
    SONG_FEAR     = 3,
    SONG_MAP      = 4,
    SONG_LEVITATE = 5,
    SONG_WIN      = 6,
} song_index;

void init_songs();

void reset_song_buffer();
void add_note(char n);
void remove_note();
void get_song_buffer(char *str);
bool confirm_notes(struct level *);
void print_songs_info(char *str);

// returns 0 if no match
song_index get_song_index(char song[SONG_LEN]);
const char *get_song_at_index(song_index si);

#endif