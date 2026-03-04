
#include "../entity/entity.h"
#include "../entity/player.h"
#include "level.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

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

static inline bool rect_collide(rect r1, rect r2);
static inline bool rect_in_range(rect r, int w, int h);
static void draw_room(level *lev, rect r, int tile_floor, int tile_wall);

static void insert_random_stairs(level *lev);
static void insert_stairs(level *lev, int sux, int suy, int sdx, int sdy);

// PLAINS
// floor with random trees
struct level *generate_plains(int w, int h, int tile_floor, int tile_tree)
{
    printf("Generating a plains level...\n");

    level *lev = new_level(w, h);
    set_base_tile(lev, tile_floor);
    set_base_light(lev, MAX_LIGHT);

    for (int x = 0; x < w; x++) {
        lev->tiles[x + 0 * w]       = tile_tree;
        lev->tiles[x + (h - 1) * w] = tile_tree;
    }
    for (int y = 0; y < h; y++) {
        lev->tiles[0 + y * w]     = tile_tree;
        lev->tiles[w - 1 + y * w] = tile_tree;
    }

    for (int i = 0; i < w * h; i++) {
        if (rand() % 100 < 10) {
            lev->tiles[i] = tile_tree;
        }
    }

    insert_random_stairs(lev);

    int num_deer = w * h / 200;
    int n        = 0;
    int xx, yy;
    entity *d;
    while (n < num_deer) {
        xx = rand() % w;
        yy = rand() % h;
        if (!get_solid_or_occupied(lev, xx, yy)) {
            d = new_deer(xx, yy, get_player_data()->player);
            add_entity(lev, d);
            n++;
        }
    }

    printf("    done with plains!\n");
    return lev;
}

// VILLAGE
// some rooms in an open field

level *generate_village(int width, int height, int tile_wall, int tile_outside,
                        int tile_inside)
{
    printf("Generating village level...\n");

    level *lev = new_level(width, height);
    set_base_light(lev, 2);
    set_base_tile(lev, tile_outside);

#define MAXW 10
#define MAXH 10
    int n_rooms      = (width * height) / ((MAXW + 3) * (MAXH + 3));
    int curr_n_rooms = 0;
    int i            = 0;
    // data of the new room to add
    int nrx, nry, nrw, nrh;
    rect r;
    light_source *l;

    rect rooms[n_rooms];

    while (curr_n_rooms < n_rooms && i < n_rooms * 50) {
        nrx = RAND_RANGE(1, width - 5);
        nry = RAND_RANGE(1, height - 5);
        nrw = RAND_RANGE(5, MAXW);
        nrh = RAND_RANGE(5, MAXH);

        r = RECT(nrx, nry, nrw, nrh);

        // check thet the whole rect is in the level
        if (!rect_in_range(r, width, height)) {
            i++;
            continue;
        }

        // check for collisions
        bool collision = false;
        for (int pr = 0; pr < curr_n_rooms; pr++) {
            if (rect_collide(r, (rooms[pr]))) {
                collision = true;
                break;
            }
        }
        if (collision) {
            i++;
            continue;
        }

        // this is reached only if there is no collision
        rooms[curr_n_rooms] = r;

        // room and door
        draw_room(lev, r, tile_inside, tile_wall);
        int dx, dy;
        int ran = rand() % 4;
        if (ran == 0) {
            dx = r.x;
            dy = r.y + RAND_RANGE(1, r.h - 2);
        } else if (ran == 1) {
            dx = r.x + r.w - 1;
            dy = r.y + RAND_RANGE(1, r.h - 2);
        } else if (ran == 2) {
            dy = r.y;
            dx = r.x + RAND_RANGE(1, r.w - 2);
        } else {
            dy = r.y + r.h - 1;
            dx = r.x + RAND_RANGE(1, r.w - 2);
        }
        set_tile(lev, dx, dy, tile_inside);

        // light
        l = new_light_source(nrx + (nrw / 2), nry + (nrh / 2),
                             RAND_RANGE(4, 9) + 0.5, CH_LIGHT);
        add_light_source(lev, l);

        curr_n_rooms++;
        i++;
    }

    // ENTITIES
    entity *e;
    int n_firefly = width * height / 200;
    i             = 0;
    int x, y;
    while (i < n_firefly) {
        x = rand() % width;
        y = rand() % height;
        if (get_solid(lev, x, y))
            continue;
        e = new_firefly(x, y);
        add_entity(lev, e);
        i++;
    }

    // stairs
    int su, sd;
    su = rand() % n_rooms;
    sd = su;
    while (sd == su) {
        sd = rand() % n_rooms;
    }
    int sux = rooms[su].x + rooms[su].w / 2;
    int suy = rooms[su].y + rooms[su].h / 2;
    int sdx = rooms[sd].x + rooms[sd].w / 2;
    int sdy = rooms[sd].y + rooms[sd].h / 2;

    insert_stairs(lev, sux, suy, sdx, sdy);

    printf("    done with rooms!\n");
    return lev;
}

// CAVES
// Using cellular stuff
// 1 = alive = floor
// 0 = dead = wall
level *generate_caves(int w, int h, int tile_wall, int tile_floor)
{

    printf("Generating caves level...\n");

    bool *tiles      = malloc(sizeof(bool) * w * h);
    bool *tiles_iter = malloc(sizeof(bool) * w * h);
    bool *swap;

    // init
    for (int i = 0; i < w * h; i++) {
#define alive_chance 7
        if (rand() % 10 < alive_chance) {
            tiles[i] = 1;
        } else {
            tiles[i] = 0;
        }
        tiles_iter[i] = 0;
    }

    // buffer of walls around the edges
    for (int x = 0; x < w; x++) {
        tiles[x + 0 * w]       = 0;
        tiles[x + (h - 1) * w] = 0;
    }
    for (int y = 0; y < h; y++) {
        tiles[0 + y * w]     = 0;
        tiles[w - 1 + y * w] = 0;
    }

#define N_ITER 2

    for (int i = 0; i < N_ITER; i++) {
        // neighbour count
        int neig_count = 0;
        for (int x = 1; x < w - 1; x++) {
            for (int y = 1; y < h - 1; y++) {

#define lg_caves_tile_at(x, y) tiles[x + (y) * w]
                neig_count += lg_caves_tile_at(x + 1, y);
                neig_count += lg_caves_tile_at(x + 1, y + 1);
                neig_count += lg_caves_tile_at(x + 1, y - 1);
                neig_count += lg_caves_tile_at(x - 1, y);
                neig_count += lg_caves_tile_at(x - 1, y + 1);
                neig_count += lg_caves_tile_at(x - 1, y - 1);
                neig_count += lg_caves_tile_at(x, y + 1);
                neig_count += lg_caves_tile_at(x, y - 1);

#define cell_under 4
#define cell_over 7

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

    // putting stuff in the level
    level *lev = new_level(w, h);
    for (int i = 0; i < w * h; i++) {
        // tiles
        if (tiles[i])
            lev->tiles[i] = tile_floor;
        else
            lev->tiles[i] = tile_wall;
    }

    // some random lights
    int n_lights = w * h / 100;
    for (int i = 0; i < n_lights; i++) {
        light_source *ls =
            new_light_source(rand() % w, rand() % h, rand() % 5 + 4, CH_LIGHT);
        add_light_source(lev, ls);
    }

    // some random guys
    entity *e;
    int x, y;
    int n_bats = w * h / 200;
    int i      = 0;
    while (i < n_bats) {
        x = rand() % w;
        y = rand() % h;
        if (!tiles[x + y * w])
            continue;
        e = new_bat(x, y, get_player_data()->player);
        add_entity(lev, e);
        i++;
    }

    // stairs
    int sux = -1;
    int suy = -1;
    int sdx = -1;
    int sdy = -1;
    while (get_solid_or_occupied(lev, sux, suy)) {
        sux = rand() % w;
        suy = rand() % h;
    }
    while (get_solid_or_occupied(lev, sdx, sdy)) {
        sdx = rand() % w;
        sdy = rand() % h;
    }

    insert_stairs(lev, sux, suy, sdx, sdy);
    lev->spawn_x = sux;
    lev->spawn_y = suy;

    free(tiles);
    free(tiles_iter);
    printf("    done with caves!\n");
    return lev;
}

// CAVES AND PONDS: a cellular automata

struct level *generate_cave_pont(int w, int h, int tile_wall, int tile_floor,
                                 int tile_pond)
{
    printf("Generating ponds level...\n");

    // 0 -> wall
    // 1 -> floor
    // 2 -> water
    int *tiles      = malloc(sizeof(int) * w * h);
    int *tiles_iter = malloc(sizeof(int) * w * h);
    int *swap;

    // init
    int r = 0;
    for (int i = 0; i < w * h; i++) {
#define wall_chance 28
#define floor_chance 45
        r = rand() % 100 + 1;
        if (r <= wall_chance)
            tiles[i] = 0;
        else if (r <= wall_chance + floor_chance)
            tiles[i] = 1;
        else
            tiles[i] = 2;
        tiles_iter[i] = 0;
    }

    // buffer of walls around the edges
    for (int x = 0; x < w; x++) {
        tiles[x + 0 * w]       = 0;
        tiles[x + (h - 1) * w] = 0;
    }
    for (int y = 0; y < h; y++) {
        tiles[0 + y * w]     = 0;
        tiles[w - 1 + y * w] = 0;
    }

#define N_ITER_POND 10

    int neig_count[3] = {0, 0, 0};
    for (int i = 0; i < N_ITER_POND; i++) {

        for (int x = 1; x < w - 1; x++) {
            for (int y = 1; y < h - 1; y++) {
                // we count the neighbours of each colour
                // only for the non-border cells

                neig_count[0] = 0;
                neig_count[1] = 0;
                neig_count[2] = 0;
#define lg_ponds_tile_at(x, y) tiles[x + (y) * w]
                neig_count[lg_ponds_tile_at(x + 1, y - 1)]++;
                neig_count[lg_ponds_tile_at(x + 1, y)]++;
                neig_count[lg_ponds_tile_at(x + 1, y + 1)]++;
                neig_count[lg_ponds_tile_at(x - 1, y - 1)]++;
                neig_count[lg_ponds_tile_at(x - 1, y)]++;
                neig_count[lg_ponds_tile_at(x - 1, y + 1)]++;
                neig_count[lg_ponds_tile_at(x, y - 1)]++;
                neig_count[lg_ponds_tile_at(x, y)]++;
                neig_count[lg_ponds_tile_at(x, y + 1)]++;

                if (neig_count[0] >= 4) {
                    // lots of walls => wall
                    tiles_iter[x + y * w] = 0;
                } else if (neig_count[2] >= 4) {
                    // lots of ponds => pond
                    tiles_iter[x + y * w] = 2;
                } else if (neig_count[1] >= 4) {
                    // lots of floor => floor
                    tiles_iter[x + y * w] = 1;
                } else {
                    tiles_iter[x + y * w] = tiles[x + y * w];
                }
            }
        }

        // switching addresses of tiles and tiles_iter
        swap       = tiles;
        tiles      = tiles_iter;
        tiles_iter = swap;
    }

    // putting stuff in the level
    level *lev = new_level(w, h);
    set_base_light(lev, 1);
    for (int i = 0; i < w * h; i++) {
        // tiles
        if (tiles[i] == 0)
            lev->tiles[i] = tile_wall;
        else if (tiles[i] == 1)
            lev->tiles[i] = tile_floor;
        else
            lev->tiles[i] = tile_pond;
    }

    // stairs
    insert_random_stairs(lev);

    // crocs
    entity *e;
    int x, y;
    int n_crocs = w * h / 200;
    int i       = 0;
    while (i < n_crocs) {
        x = rand() % w;
        y = rand() % h;
        if (tiles[x + y * w] != 2)
            continue;
        e = new_croc(x, y, get_player_data()->player);
        add_entity(lev, e);
        i++;
    }

    // some lights
    i = 0;
    light_source *ls;
    int n_lights = w * h / 200;
    while (i < n_lights) {
        x = rand() % w;
        y = rand() % h;
        if (tiles[x + y * w] != 2)
            continue;
        ls = new_light_source(x, y, rand() % 10 + 2, CH_LIGHT);
        add_light_source(lev, ls);
        i++;
    }

    free(tiles);
    free(tiles_iter);
    printf("    done with ponds!\n");
    return lev;
}

// DUNGEON
// some rooms connected to each other

level *generate_dungeon(int w, int h, int tile_floor, int tile_wall)
{
    level *lev = new_level(w, h);
    set_base_tile(lev, tile_floor);
#define MAXW 10
#define MAXH 10
    int n_rooms_max = (w * h) / ((MAXW) * (MAXH));
    printf("Generating a dungeon with %d rooms\n", n_rooms_max);
    rect rooms[n_rooms_max];
    int doors[n_rooms_max * 2]; // x and y of doors

    rooms[0]     = RECT(w / 2, h / 2, RAND_RANGE(3, MAXW), RAND_RANGE(3, MAXH));
    lev->spawn_x = rooms[0].x + rooms[0].w / 2;
    lev->spawn_y = rooms[0].y + rooms[0].h / 2;
    int n        = 1;
    int iter     = 1;

    while (n < n_rooms_max && iter < n_rooms_max * 10) {
        // we select a random old room and a random side
        // we then try to attach a new room to that side
        int ori = RAND_RANGE(0, n - 1);
        rect or = rooms[ori];
        int s   = RAND_RANGE(0, 3);
        // new room info
        int nrw = RAND_RANGE(3, MAXW);
        int nrh = RAND_RANGE(3, MAXH);
        int nrx, nry;
        // door
        int dx, dy;
        if (s == 0) {
            // top
            nrx = RAND_RANGE(or.x - nrw + 3, or.x + or.w - 3);
            nry = or.y - nrh + 1;
            dx =
                RAND_RANGE(MAX(or.x, nrx) + 1, MIN(or.x + or.w, nrx + nrw) - 2);
            dy = or.y;
        } else if (s == 1) {
            // bottom
            nrx = RAND_RANGE(or.x - nrw + 3, or.x + or.w - 3);
            nry = or.y + or.h - 1;
            dx =
                RAND_RANGE(MAX(or.x, nrx) + 1, MIN(or.x + or.w, nrx + nrw) - 2);
            dy = or.y + or.h - 1;
        } else if (s == 2) {
            // left
            nry = RAND_RANGE(or.y - nrh + 3, or.y + or.h - 3);
            nrx = or.x - nrw + 1;
            dx  = or.x;
            dy =
                RAND_RANGE(MAX(or.y, nry) + 1, MIN(or.y + or.h, nry + nrh) - 2);
        } else {
            // right
            nry = RAND_RANGE(or.y - nrh + 3, or.y + or.h - 3);
            nrx = or.x + or.w - 1;
            dx  = or.x + or.w - 1;
            dy =
                RAND_RANGE(MAX(or.y, nry) + 1, MIN(or.y + or.h, nry + nrh) - 2);
        }

        rect new_room  = RECT(nrx, nry, nrw, nrh);
        bool collision = !rect_in_range(new_room, w, h);

        // check for collisions with the other rooms
        for (int i = 0; i < n && !collision; i++) {
            if (i == ori)
                continue;
            if (rect_collide(new_room, rooms[i])) {
                collision = true;
                break;
            }
        }
        if (collision) {
            iter++;
        } else {
            rooms[n]         = new_room;
            doors[2 * n]     = dx;
            doors[2 * n + 1] = dy;
            n++;
            iter++;
        }
    }

    printf("We inserted %d rooms in %d iterations\n", n, iter);

    // the first room has no door
    draw_room(lev, rooms[0], tile_floor, tile_wall);
    for (int i = 1; i < n; i++) {
        draw_room(lev, rooms[i], tile_floor, tile_wall);
        set_tile(lev, doors[2 * i], doors[2 * i + 1], tile_floor);

        // add lights in half the rooms
        if (rand() % 2) {
            light_source *l = new_light_source(rooms[i].x + rooms[i].w / 2,
                                               rooms[i].y + rooms[i].h / 2,
                                               rand() % 10 + 2, CH_LIGHT);
            add_light_source(lev, l);
        }
    }

    // stairs
    int su, sd;
    su = rand() % n;
    sd = su;
    while (sd == su) {
        sd = rand() % n;
    }
    int sux = rooms[su].x + rooms[su].w / 2;
    int suy = rooms[su].y + rooms[su].h / 2;
    int sdx = rooms[sd].x + rooms[sd].w / 2;
    int sdy = rooms[sd].y + rooms[sd].h / 2;

    insert_stairs(lev, sux, suy, sdx, sdy);

    printf("    done with the dungeon level!\n");

    return lev;
}

// a room occupies positions x, x+1 ... x+w-1
bool rect_collide(rect r1, rect r2)
{
    return (r1.x < r2.x + r2.w) && (r2.x < r1.x + r1.w) &&
           (r1.y < r2.y + r2.h) && (r2.y < r1.y + r1.h);
}

bool rect_in_range(rect r, int w, int h)
{
    return (r.x >= 0) && (r.x + r.w <= w) && (r.y >= 0) && (r.y + r.h <= h);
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

static void insert_random_stairs(level *lev)
{
    int sux = -1;
    int suy = -1;
    int sdx = -1;
    int sdy = -1;
    while (get_solid_or_occupied(lev, sux, suy)) {
        sux = rand() % lev->width;
        suy = rand() % lev->height;
    }
    while (get_solid_or_occupied(lev, sdx, sdy)) {
        sdx = rand() % lev->width;
        sdy = rand() % lev->height;
    }

    insert_stairs(lev, sux, suy, sdx, sdy);
    lev->spawn_x = sux;
    lev->spawn_y = suy;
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