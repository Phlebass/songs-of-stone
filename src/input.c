
#include "input.h"
#include "../include/raylib.h"
#include "menu.h"
#include "options.h"

bool process_input_play(int *data);
bool process_input_look(int *data);
bool process_input_menu(int *data);
bool process_input_song(int *data);

bool process_input(game_state gs, int *data)
{
    switch (gs) {
    case GS_PLAY:
        return process_input_play(data);
    case GS_LOOK:
        return process_input_look(data);
    case GS_MENU:
        return process_input_menu(data);
    case GS_SONG:
        return process_input_song(data);
    }
    return false;
}

bool process_input_play(int *data)
{
    struct key_options opt = get_key_options();

    // for going up, left, etc.
    int dpx = 0, dpy = 0;

    // pause menu
    // this is an acual key, not a char
    if (IsKeyPressed(KEY_ESCAPE)) {
        data[0] = PLAY_OPEN_MENU;
        data[1] = MENU_PAUSE;
        return true;
    } else if (IsKeyPressed(KEY_UP)) {
        dpy = -1;
    } else if (IsKeyPressed(KEY_DOWN)) {
        dpy = +1;
    } else if (IsKeyPressed(KEY_LEFT)) {
        dpx = -1;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        dpx = +1;
    }

    int car = GetCharPressed();

    // MOVEMENT
    if (car == opt.n) {
        dpy = -1;
    } else if (car == opt.s) {
        dpy = +1;
    } else if (car == opt.e) {
        dpx = +1;
    } else if (car == opt.w) {
        dpx = -1;
    } else if (car == opt.ne) {
        dpx = 1;
        dpy = -1;
    } else if (car == opt.nw) {
        dpx = -1;
        dpy = -1;
    } else if (car == opt.se) {
        dpx = 1;
        dpy = 1;
    } else if (car == opt.sw) {
        dpx = -1;
        dpy = 1;
    }

    if (dpx != 0 || dpy != 0) {
        data[0] = PLAY_MOVE;
        data[1] = dpx;
        data[2] = dpy;
        return true;
    }

    // OTHER
    if (car == opt.wait) {
        data[0] = PLAY_WAIT;
        return true;
    } else if (car == opt.look) {
        data[0] = PLAY_LOOK;
        data[1] = EXAMINE;
        return true;
    } else if (car == opt.up) {
        data[0] = PLAY_STAIRS;
        data[1] = 0;
        return true;
    } else if (car == opt.down) {
        data[0] = PLAY_STAIRS;
        data[1] = 1;
        return true;
    } else if (car == opt.jump) {
        data[0] = PLAY_LOOK;
        data[1] = JUMP;
        return true;
    } else if (car == opt.unride) {
        data[0] = PLAY_UNRIDE;
        return true;
    } else if (car == opt.cast) {
        data[0] = PLAY_SONG;
        return true;
    } else if (car == opt.map) {
        data[0] = PLAY_OPEN_MENU;
        data[1] = MENU_MAP;
        return true;
    } else if (car == '?') {
        data[0] = PLAY_OPEN_MENU;
        data[1] = MENU_HELP;
        return true;
    }

    return false;
}

bool process_input_look(int *data)
{
    int dpx = 0, dpy = 0;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        data[0] = LOOK_SELECT;
        return true;
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        data[0] = LOOK_EXIT;
        return true;
    } else if (IsKeyPressed(KEY_UP)) {
        dpy = -1;
    } else if (IsKeyPressed(KEY_DOWN)) {
        dpy = +1;
    } else if (IsKeyPressed(KEY_LEFT)) {
        dpx = -1;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        dpx = +1;
    }

    int car                = GetCharPressed();
    struct key_options opt = get_key_options();

    if (car == opt.n) {
        dpy = -1;
    } else if (car == opt.s) {
        dpy = +1;
    } else if (car == opt.e) {
        dpx = +1;
    } else if (car == opt.w) {
        dpx = -1;
    } else if (car == opt.ne) {
        dpx = 1;
        dpy = -1;
    } else if (car == opt.nw) {
        dpx = -1;
        dpy = -1;
    } else if (car == opt.se) {
        dpx = 1;
        dpy = 1;
    } else if (car == opt.sw) {
        dpx = -1;
        dpy = 1;
    }

    if (dpx != 0 || dpy != 0) {
        data[0] = LOOK_MOVE;
        data[1] = dpx;
        data[2] = dpy;
        return true;
    }

    return false;
}

bool process_input_menu(int *data)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        data[0] = MENU_LEAVE;
        return true;
    }

    int key = GetCharPressed();
    // if a number or a letter
    if ((key >= '0' && key <= '9') || (key >= 'a' && key <= 'z')) {
        data[0] = MENU_CHANGE;
        data[1] = key;
        return true;
    }
    return false;
}

bool process_input_song(int *data)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        data[0] = SONG_LEAVE;
        return true;
    } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        data[0] = SONG_CONFIRM;
        return true;
    } else if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) {
        data[0] = SONG_REMOVE;
        return true;
    }

    int key = GetCharPressed();
    // letters A-G (upper or lowercase)
    if ((key >= 'A' && key <= 'Z')) {
        data[0] = SONG_NOTE;
        data[1] = key;
        return true;
    } else if ((key >= 'a' && key <= 'z')) {
        data[0] = SONG_NOTE;
        data[1] = key - 32;
        return true;
    }
    return false;
}