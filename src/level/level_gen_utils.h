#ifndef LEVEL_GEN_UTILS
#define LEVEL_GEN_UTILS

#include <stdbool.h>

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define RAND_RANGE(a, b) rand() % (b + 1 - (a)) + a

#define RECT(x, y, w, h)                                                       \
    (rect) { x, y, w, h }

typedef struct rect {
    int x;
    int y;
    int w;
    int h;
} rect;

typedef struct cell {
    int x;
    int y;
} cell;

struct level;
struct entity;

// This assumes the new rect has W and H already set
void find_adiacent_rect(rect old, rect *newr, int *dx, int *dy);
bool rect_collide(rect r1, rect r2);
// collision on the edges is accepted
bool rect_collide_soft(rect r1, rect r2);
bool rect_in_range(rect r, int w, int h);
void draw_room(struct level *lev, rect r, int tile_floor, int tile_wall);

bool insert_random_stairs(struct level *lev, int min_dist);
void insert_random_monsters(struct level *lev, int n, int et);
void insert_random_lights(struct level *lev, int n, int min_r, int max_r);
// pass a negative number to not insert stairs up/down
void insert_stairs(struct level *lev, int sux, int suy, int sdx, int sdy);

bool *cellular_cave(int w, int h);

void draw_shrine(struct level *lev, int x, int y, float light_r, int tile_floor,
                 int tile_wall);
void draw_fancy_shrine(struct level *lev, int x, int y, int statue);
bool insert_random_shrines(struct level *lev, int n, int tile_floor,
                           int tile_wall);

// remember to free the result!
// sortof A+, withoud diagonals
float *compute_distance_map(int w, int h, bool *solid, int source_x,
                            int source_y);
float compute_distance(int w, int h, bool *solid, int source_x, int source_y,
                       int target_x, int target_y);

bool generate_maze_dicotomic(bool *tiles, int mapw, int room_size, rect r);

void connect_distant(struct level *lev, int max_connections, int min_dist,
                     int tile_floor);

void insert_random_grates(struct level *lev, int max_grates);

#endif