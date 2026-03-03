
#include "light.h"
#include "level.h"
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

light_source *new_light_source(int x, int y, float r, light_channel ch)
{
    light_source *ls = malloc(sizeof(light_source));
    ls->x = x;
    ls->y = y;
    ls->channel = ch;
    ls->radius = r;
    ls->strength = (r > MAX_LIGHT) ? r : MAX_LIGHT;

    return ls;
}

// Local variables, used by the functions below
static struct level *curr_lev;
static light_source *curr_ls;
static int oct;
/*
Octants:
 2 1
3   0
4   7
 5 6
*/

static void lc_recursive_step(int a, float smin, float smax);
static bool lc_get_transparent(int a, int b);
static void lc_add_light(int a, int b);

// This is the only "global" function concerning light casting
void cast_light(level *lev, light_source *light)
{
    add_light(lev, light->x, light->y, (float)light->strength, light->channel);
    curr_lev = lev;
    curr_ls = light;
    for (int o = 0; o < 8; o++) {
        oct = o;
        lc_recursive_step(1, 0, 1);
    }
}

/*
a
^.....
|....
|...
|..
|.
@---->b

*/

/*
a: depth/straight distance
smin and smax: min and max slopes
this is recursive shadowcasting
*/
void lc_recursive_step(int a, float smin, float smax)
{

    int count = 0;

    // printf("starting with a: %d\n min: %f, max: %f\n", a, smin, smax);

    if (a > curr_ls->radius)
        return;

    bool prev = 0, curr = 0;
    // prev and curr:
    // 0 -> wall
    // 1 -> transparent

    // starting point
    int b = (smin) * (a + 0.5) + 0.5;

    lc_add_light(a, b);              // set (a,b) as lighted
    curr = lc_get_transparent(a, b); // get(a,b)

    b++;

    while (b < smax * (a + 0.5) + 0.5) {
        // printf("  checking a: %d,b: %d\n", a, b);

        lc_add_light(a, b); // set (a,b) as lighted
        prev = curr;
        curr = lc_get_transparent(a, b); // get(a,b)

        if (prev && !curr) {
            // if we hit a wall after an empty space -> recursion call
            // ... and we go on
            lc_recursive_step(a + 1, smin, (b - 0.5) / (a + 0.5));
            count++;
        } else if (!prev && curr) {
            // if we hit an empty space after a wall
            // we must change the smin for the next recursion call
            // ... and we go on
            smin = (b - 0.5) / (a - 0.5);
        }

        // Onward!
        b++;
    }

    // we reached the end
    // if the last cell (which still is curr) was empty -> recursion call
    if (curr && smin < smax) {
        lc_recursive_step(a + 1, smin, smax);
        count++;
    }

    // printf("Done with a=%d; count: %d\n", a, count);
}

// the arrays are a terrible idea performancewise?
bool lc_get_transparent(int a, int b)
{

    int add_x[8] = {a, b, -b, -a, -a, -b, b, a};
    int add_y[8] = {-b, -a, -a, -b, b, a, a, b};

    int x = curr_ls->x + add_x[oct];
    int y = curr_ls->y + add_y[oct];

    return get_transparent(curr_lev, x, y);
}

void lc_add_light(int a, int b)
{
    int add_x[] = {a, b, -b, -a, -a, -b, b, a};
    int add_y[] = {-b, -a, -a, -b, b, a, a, b};

    int x = curr_ls->x + add_x[oct];
    int y = curr_ls->y + add_y[oct];

    // distance = 0 -> strenght
    // distance = rad -> 0
    float light_str =
        curr_ls->strength -
        (curr_ls->strength / curr_ls->radius) * sqrt(a * a + b * b);

    if (light_str > 0)
        add_light(curr_lev, x, y, light_str, curr_ls->channel);
}