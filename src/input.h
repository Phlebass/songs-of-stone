#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

// Move somewhere else?
typedef enum game_state {
    GS_PLAY = 1,
    GS_LOOK = 2,
    GS_MENU = 3,
    GS_SONG = 4,
} game_state;

typedef enum substate_look {
    EXAMINE = 0,
    JUMP    = 1,
    AIM     = 2,
} substate_look;

// the result is written in data
// data[0] gives the action type
// returns 1 if there actually is something to do
bool process_input(game_state gs, int *data);

typedef enum action_type {
    CHANGE_STATE = 0,

    // Actions for the play game state
    PLAY_MOVE      = 1,
    PLAY_WAIT      = 2,
    PLAY_OPEN_MENU = 3,
    PLAY_LOOK      = 4,
    PLAY_STAIRS    = 5,
    PLAY_UNRIDE    = 6,
    PLAY_SONG      = 7,

    // Actions for the look game state
    LOOK_MOVE   = 21,
    LOOK_SELECT = 22,
    LOOK_EXIT   = 23,

    // Action for the move game state
    MENU_LEAVE  = 31,
    MENU_CHANGE = 32,

    // Action for the song game state
    SONG_LEAVE   = 41,
    SONG_NOTE    = 42,
    SONG_REMOVE  = 43,
    SONG_CONFIRM = 44,

} action_type;

#endif