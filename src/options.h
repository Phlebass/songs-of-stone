#ifndef OPTIONS_H
#define OPTIONS_H

#define OPT_FILE_PATH "OPTIONS"

struct screen_options {
    int width;
    int height;
    int grid_width;
    int grid_height;
    int scale;
};

struct key_options {
    // movement
    int n;
    int s;
    int e;
    int w;
    int ne;
    int nw;
    int se;
    int sw;

    // other
    int look;
    int wait;
    int up;
    int down;
    int jump;
    int unride;
    int cast;
    int map;
};

void read_options();
struct screen_options get_screen_options();
struct key_options get_key_options();

#endif