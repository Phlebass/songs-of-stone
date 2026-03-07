// a room occupies positions x, x+1 ... x+w-1
#include "level_gen_utils.h"
#include "../entity/entity.h"
#include "../entity/player.h"
#include "../entity/statue.h"
#include "level.h"
#include "tile.h"
#include <stdbool.h>
#include <stdlib.h>

bool rect_collide(rect r1, rect r2)
{
    return (r1.x < r2.x + r2.w) && (r2.x < r1.x + r1.w) &&
           (r1.y < r2.y + r2.h) && (r2.y < r1.y + r1.h);
}

// a room occupies positions x, x+1 ... x+w-1
bool rect_collide_soft(rect r1, rect r2)
{
    return (r1.x < r2.x + r2.w - 1) && (r2.x < r1.x + r1.w - 1) &&
           (r1.y < r2.y + r2.h - 1) && (r2.y < r1.y + r1.h - 1);
}

bool rect_in_range(rect r, int w, int h)
{
    return (r.x >= 0) && (r.x + r.w <= w) && (r.y >= 0) && (r.y + r.h <= h);
}

void find_adiacent_rect(rect old, rect *new, int *dx, int *dy)
{
    int s = RAND_RANGE(0, 3);
    if (s == 0) {
        // top
        new->x = RAND_RANGE(old.x - new->w + 3, old.x + old.w - 3);
        new->y = old.y - new->h + 1;
        *dx    = RAND_RANGE(MAX(old.x, new->x) + 1,
                            MIN(old.x + old.w, new->x + new->w) - 2);
        *dy    = old.y;
    } else if (s == 1) {
        // bottom
        new->x = RAND_RANGE(old.x - new->w + 3, old.x + old.w - 3);
        new->y = old.y + old.h - 1;
        *dx    = RAND_RANGE(MAX(old.x, new->x) + 1,
                            MIN(old.x + old.w, new->x + new->w) - 2);
        *dy    = old.y + old.h - 1;
    } else if (s == 2) {
        // left
        new->y = RAND_RANGE(old.y - new->h + 3, old.y + old.h - 3);
        new->x = old.x - new->w + 1;
        *dx    = old.x;
        *dy    = RAND_RANGE(MAX(old.y, new->y) + 1,
                            MIN(old.y + old.h, new->y + new->h) - 2);
    } else {
        // right
        new->y = RAND_RANGE(old.y - new->h + 3, old.y + old.h - 3);
        new->x = old.x + old.w - 1;
        *dx    = old.x + old.w - 1;
        *dy    = RAND_RANGE(MAX(old.y, new->y) + 1,
                            MIN(old.y + old.h, new->y + new->h) - 2);
    }
}

void draw_room(level *lev, rect r, int tile_floor, int tile_wall)
{
    for (int i = 0; i < r.w; i++) {
        for (int j = 0; j < r.h; j++)
            if (i == 0 || i == r.w - 1 || j == 0 || j == r.h - 1)
                set_tile(lev, i + r.x, j + r.y, tile_wall);
            else
                set_tile(lev, i + r.x, j + r.y, tile_floor);
    }
}

void insert_random_monsters(struct level *lev, int n, int et)
{
    int iter     = 0;
    int entities = 0;
    int x, y;
    entity *e;
    while (entities < n && iter < n * 10) {
        x = rand() % lev->width;
        y = rand() % lev->height;
        if (get_solid_or_occupied(lev, x, y))
            continue;
        e = new_entity(x, y, et);
        add_entity(lev, e);
        entities++;
        iter++;
    }
}

bool insert_random_stairs(level *lev)
{
    int sux = -1;
    int suy = -1;
    int sdx = -1;
    int sdy = -1;

    bool solid[lev->width * lev->height];
    for (int i = 0; i < lev->width * lev->height; i++) {
        solid[i] = is_tile_solid(lev->tiles[i]);
    }

    int iter = 0;
    while (iter < 500) {
        while (get_solid_or_occupied(lev, sux, suy)) {
            sux = rand() % lev->width;
            suy = rand() % lev->height;
        }
        while (get_solid_or_occupied(lev, sdx, sdy)) {
            sdx = rand() % lev->width;
            sdy = rand() % lev->height;
        }
        // -1 if the two are not connected
        if (compute_distance(lev->width, lev->height, solid, sux, suy, sdx,
                             sdy) > 0)
            break;

        iter++;
    }
    if (iter == 500)
        return false;

    insert_stairs(lev, sux, suy, sdx, sdy);
    lev->spawn_x = sux;
    lev->spawn_y = suy;
    return true;
}

void insert_stairs(level *lev, int sux, int suy, int sdx, int sdy)
{
    entity *esu = new_entity(sux, suy, ET_STAIRS_UP);
    add_entity(lev, esu);
    lev->links[0] = esu;

    entity *esd = new_entity(sdx, sdy, ET_STAIRS_DOWN);
    add_entity(lev, esd);
    lev->links[1] = esd;
}

// 1 = wall
// 0 = floor
bool *cellular_cave(int w, int h)
{
    bool *tiles      = malloc(sizeof(bool) * w * h);
    bool *tiles_iter = malloc(sizeof(bool) * w * h);
    bool *swap;

    // init
    for (int i = 0; i < w * h; i++) {
#define floor_chance 6
        if (rand() % 10 < floor_chance) {
            tiles[i] = 0;
        } else {
            tiles[i] = 1;
        }
        tiles_iter[i] = 1;
    }

    // buffer of walls around the edges
    for (int x = 0; x < w; x++) {
        tiles[x + 0 * w]       = 1;
        tiles[x + (h - 1) * w] = 1;
    }
    for (int y = 0; y < h; y++) {
        tiles[0 + y * w]     = 1;
        tiles[w - 1 + y * w] = 1;
    }

#define N_ITER 2

    for (int i = 0; i < N_ITER; i++) {
        // neighbour count
        int neig_count = 0;
        for (int x = 1; x < w - 1; x++) {
            for (int y = 1; y < h - 1; y++) {

#define cell_cave_tile_at(x, y) tiles[x + (y) * w]
                neig_count += cell_cave_tile_at(x + 1, y);
                neig_count += cell_cave_tile_at(x + 1, y + 1);
                neig_count += cell_cave_tile_at(x + 1, y - 1);
                neig_count += cell_cave_tile_at(x - 1, y);
                neig_count += cell_cave_tile_at(x - 1, y + 1);
                neig_count += cell_cave_tile_at(x - 1, y - 1);
                neig_count += cell_cave_tile_at(x, y + 1);
                neig_count += cell_cave_tile_at(x, y - 1);

#define cell_under 2
#define cell_over 5

                if (neig_count <= cell_under)
                    tiles_iter[x + y * w] = 0;
                else if (neig_count >= cell_over)
                    tiles_iter[x + y * w] = 1;
                else
                    tiles_iter[x + y * w] = tiles[x + y * w];

                neig_count = 0;
            }
        }

        // switching addresses of tiles and tiles_iter
        swap       = tiles;
        tiles      = tiles_iter;
        tiles_iter = swap;
    }

    free(tiles_iter);

    return tiles;
}

void draw_shrine(struct level *lev, int x, int y, float light_r, int tile_floor,
                 int tile_wall)
{
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (i != 0 && i != 4 && j != 0 && j != 4)
                set_tile(lev, x + i, y + j, tile_floor);
            else if (get_solid(lev, x + i, y + j))
                set_tile(lev, x + i, y + j, tile_wall);
        }
    }
    add_entity(lev, take_statue(x + 2, y + 2));
    if (light_r > 0)
        add_light_source(lev,
                         new_light_source(x + 2, y + 2, light_r, CH_LIGHT));
}

// tries to insert a 5x5 room
bool insert_random_shrines(level *lev, int n, int tile_floor, int tile_wall)
{
    int x, y;
    int iter = 0;
    int ns   = 0;
    while (iter < lev->width * lev->height && ns < n) {
        int solid_borders = 0;
        x                 = RAND_RANGE(0, lev->width - 5);
        y                 = RAND_RANGE(0, lev->height - 5);
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                if ((i == 0 || i == 4 || j == 0 || j == 4) &&
                    get_solid(lev, x + i, y + j))
                    solid_borders++;
            }
        }

        // there are 16 tiles in the borders of this 5x5 room
        // i want the shrine to be partially inside a wall
        if (7 <= solid_borders && solid_borders <= 13) {
            // insert shrine
            draw_shrine(lev, x, y, 3.5, tile_floor, tile_wall);
            ns++;
        }
        iter++;
    }

    if (ns == n)
        return true;

    return false;
}

// Sort of A*, but with no diagonals
float *compute_distance_map(int w, int h, bool *solid, int source_x,
                            int source_y)
{
    // this will be returned
    float *distances = malloc(sizeof(float) * w * h);
    float curr_dist;

    // this is a queue of vectors
    // visit = look at its neighbours
    int must_visit_x[w * h];
    int must_visit_y[w * h];
    must_visit_x[0]     = source_x;
    must_visit_y[0]     = source_y;
    int must_visit_head = 0;
    int must_visit_tail = 1;
#define HEADX must_visit_x[must_visit_head]
#define HEADY must_visit_y[must_visit_head]

    // adiacent dx and dy, in order
    int adx[] = {-1, 0, 0, 1};
    int ady[] = {0, -1, 1, 0};
    int nx, ny;

    for (int i = 0; i < w * h; i++) {
        distances[i] = -1;
    }
    distances[source_x + source_y * w] = 0;

    while (must_visit_head < must_visit_tail) {
        curr_dist = distances[HEADX + HEADY * w];
        for (int j = 0; j < 4; j++) {
            nx = HEADX + adx[j];
            ny = HEADY + ady[j];
            // continue if the new cell is out of range, or a wall, or already
            // considered
            if (nx < 0 || nx >= w || ny < 0 || ny >= h || solid[nx + ny * w] ||
                distances[nx + ny * w] >= 0)
                continue;
            // this is a new cell to visit: add it to the queue
            distances[nx + ny * w]        = curr_dist + 1;
            must_visit_x[must_visit_tail] = nx;
            must_visit_y[must_visit_tail] = ny;
            must_visit_tail++;
        }
        must_visit_head++;
    }

    return distances;
}

// basically the same above, but returns once the target is found
float compute_distance(int w, int h, bool *solid, int source_x, int source_y,
                       int target_x, int target_y)
{
    // this will be returned
    float distances[w * h];
    float curr_dist;

    // this is a queue of vectors
    // visit = look at its neighbours
    int must_visit_x[w * h];
    int must_visit_y[w * h];
    must_visit_x[0]     = source_x;
    must_visit_y[0]     = source_y;
    int must_visit_head = 0;
    int must_visit_tail = 1;
#define HEADX must_visit_x[must_visit_head]
#define HEADY must_visit_y[must_visit_head]

    // adiacent dx and dy, in order
    int adx[] = {-1, 0, 0, 1};
    int ady[] = {0, -1, 1, 0};
    int nx, ny;

    for (int i = 0; i < w * h; i++) {
        distances[i] = -1;
    }
    distances[source_x + source_y * w] = 0;

    while (must_visit_head < must_visit_tail) {
        curr_dist = distances[HEADX + HEADY * w];
        for (int j = 0; j < 4; j++) {
            nx = HEADX + adx[j];
            ny = HEADY + ady[j];
            // have we found the target?
            if (nx == target_x && ny == target_y)
                return curr_dist + 1;

            // continue if the new cell is out of range, or a wall, or already
            // considered
            if (nx < 0 || nx >= w || ny < 0 || ny >= h || solid[nx + ny * w] ||
                distances[nx + ny * w] >= 0)
                continue;
            // this is a new cell to visit: add it to the queue
            distances[nx + ny * w]        = curr_dist + 1;
            must_visit_x[must_visit_tail] = nx;
            must_visit_y[must_visit_tail] = ny;
            must_visit_tail++;
        }
        must_visit_head++;
    }

    return -1;
}