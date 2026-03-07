#include "options.h"
#include <stdio.h>
#include <string.h>

static struct screen_options screen_opt = {
    .width       = 800,
    .height      = 500,
    .grid_width  = 16,
    .grid_height = 16,
    .scale       = 1,
};

static struct key_options key_opt = {
    // movement
    .n  = 'k',
    .s  = 'j',
    .e  = 'l',
    .w  = 'h',
    .ne = 'u',
    .nw = 'y',
    .se = 'n',
    .sw = 'b',

    // other
    .look   = 'x',
    .wait   = '.',
    .up     = '<',
    .down   = '>',
    .jump   = 'f',
    .unride = 'c',
    .cast   = 'z',
    .map    = 'm',
};

void read_options()
{
    FILE *opt_file = fopen(OPT_FILE_PATH, "r");
    char key[10]   = {};
    int value; // which can also be a char...

    if (opt_file == NULL) {
        printf("Could not find options file\n");
    }

    // matches screen options
    int matched = 0;
    while (1) {
        matched = fscanf(opt_file, "%9s = %d\n", key, &value);
        if (matched == EOF)
            break;
        else if (matched == 2) {
            // note: strcmp = 0 if they match...
            if (!strcmp(key, "width"))
                screen_opt.width = value;
            else if (!strcmp(key, "height"))
                screen_opt.height = value;
            else if (!strcmp(key, "gridw"))
                screen_opt.grid_width = value;
            else if (!strcmp(key, "gridh"))
                screen_opt.grid_height = value;
        }
    }

    rewind(opt_file);

    // matches key options
    matched = 0;
    while (1) {
        matched = fscanf(opt_file, "%9s = %c\n", key, (char *)&value);
        if (matched == EOF)
            break;
        else if (matched == 2) {
            // note: strcmp = 0 if they match...
            if (!strcmp(key, "mov_n"))
                key_opt.n = value;
            else if (!strcmp(key, "mov_s"))
                key_opt.s = value;
            else if (!strcmp(key, "mov_e"))
                key_opt.e = value;
            else if (!strcmp(key, "mov_w"))
                key_opt.w = value;
            else if (!strcmp(key, "mov_ne"))
                key_opt.ne = value;
            else if (!strcmp(key, "mov_nw"))
                key_opt.nw = value;
            else if (!strcmp(key, "mov_se"))
                key_opt.se = value;
            else if (!strcmp(key, "mov_sw"))
                key_opt.sw = value;
            else if (!strcmp(key, "look"))
                key_opt.look = value;
            else if (!strcmp(key, "wait"))
                key_opt.wait = value;
            else if (!strcmp(key, "up"))
                key_opt.up = value;
            else if (!strcmp(key, "down"))
                key_opt.down = value;
            else if (!strcmp(key, "jump"))
                key_opt.jump = value;
            else if (!strcmp(key, "unride"))
                key_opt.unride = value;
            else if (!strcmp(key, "sing"))
                key_opt.cast = value;
            else if (!strcmp(key, "map"))
                key_opt.map = value;
        }
    }
}

struct screen_options get_screen_options() { return screen_opt; };
struct key_options get_key_options() { return key_opt; };