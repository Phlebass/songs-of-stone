
#ifndef LIGHT_H
#define LIGHT_H

// see level.h
struct level;

// For rendering purposes: light>=max gives pure colors
#define MAX_LIGHT 10

#define N_CHANNELS 3
typedef enum light_channel {
    CH_FOV    = 0,
    CH_LIGHT  = 1,
    CH_STATIC = 2
} light_channel;

typedef struct light_source {
    int x, y;
    // distance reached
    float radius;
    // strenght at the center
    int strength;
    light_channel channel;
} light_source;

light_source *new_light_source(int x, int y, float radius, light_channel ch);
void cast_light(struct level *lev, light_source *light);

#endif