
#include "entity.h"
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

static void insert_stairs(level *lev, int sux, int suy, int sdx, int sdy);

// VILLAGE
// some rooms in an open field

level *generate_village(int width, int height, int tile_wall, int tile_outside,
                        int tile_inside, entity *p)
{
    printf("Generating village level...\n");

    level *lev = new_level(width, height);
    set_base_light(lev, 2);
    set_base_tile(lev, tile_outside);

#define MAXW 10
#define MAXH 10
    int n_rooms = (width * height) / ((MAXW + 3) * (MAXH + 3));
    int curr_n_rooms = 0;
    int i = 0;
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
            printf("%d: rect outside range! ", i);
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
            printf("%d: collison! ", i);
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

        printf("%d room inserted! ", i);
        curr_n_rooms++;
        i++;
    }

    // ENTITIES
    entity *e;
    int n_firefly = width * height / 200;
    i = 0;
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

    printf("done with rooms!\n");
    return lev;
}

// CAVES
// Using cellular stuff
// 1 = alive = floor
// 0 = dead = wall
level *generate_caves(int w, int h, int tile_wall, int tile_floor,
                      entity *player)
{

    printf("Generating caves level...\n");

    bool *tiles = malloc(sizeof(bool) * w * h);
    bool *tiles_iter = malloc(sizeof(bool) * w * h);
    bool *swap;

    // init
    for (int i = 0; i < w * h; i++) {
#define alive_chance 7
        if (rand() % 10 < alive_chance)
            tiles[i] = 1;
        else
            tiles[i] = 0;
    }

    // buffer of walls around the edges
    for (int x = 0; x < w; x++) {
        tiles[x + 0 * w] = 0;
        tiles[x + (h - 1) * w] = 0;
    }
    for (int y = 0; y < h; y++) {
        tiles[0 + y * w] = 0;
        tiles[w - 1 + y * w] = 0;
    }

#define N_ITER 2

    for (int i = 0; i < N_ITER; i++) {
        // neighbour count
        int neig_count = 0;
        for (int x = 0; x < w; x++) {
            for (int y = 0; y < h; y++) {
                // left side
                if (x >= 1) {
                    if (tiles[x - 1 + y * w])
                        neig_count++;
                    if (y >= 1 && tiles[x - 1 + (y - 1) * w])
                        neig_count++;
                    if (y < h - 1 && tiles[x - 1 + (y + 1) * w])
                        neig_count++;
                }

                // right side
                if (x < w - 1) {
                    if (tiles[x + 1 + y * w])
                        neig_count++;
                    if (y >= 1 && tiles[x + 1 + (y - 1) * w])
                        neig_count++;
                    if (y < h - 1 && tiles[x + 1 + (y + 1) * w])
                        neig_count++;
                }

                // above and below
                if (y >= 1 && tiles[x + (y - 1) * w])
                    neig_count++;
                if (y < h - 1 && tiles[x + (y + 1) * w])
                    neig_count++;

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
        swap = tiles;
        tiles = tiles_iter;
        tiles_iter = swap;
    }

    // defining a spawn point
    int sx, sy;
    while (true) {
        sx = rand() % w;
        sy = rand() % h;
        if (tiles[sx + sy * w])
            break;
    }

    // putting stuff in the level
    level *lev = new_level(w, h);
    lev->spawn_x = sx;
    lev->spawn_y = sy;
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
    int i = 0;
    while (i < n_bats) {
        x = rand() % w;
        y = rand() % h;
        if (!tiles[x + y * w])
            continue;
        e = new_bat(x, y, player);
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

    free(tiles);
    free(tiles_iter);
    printf("Done with caves!\n");
    return lev;
}

// DUNGEON
// some rooms connected to each other

level *generate_dungeon(int w, int h, int tile_floor, int tile_wall,
                        entity *player)
{
    level *lev = new_level(w, h);
    set_base_tile(lev, tile_floor);
#define MAXW 10
#define MAXH 10
    int n_rooms_max = (w * h) / ((MAXW) * (MAXH));
    printf("Generating a dungeon with %d rooms\n", n_rooms_max);
    rect rooms[n_rooms_max];
    int doors[n_rooms_max * 2]; // x and y of doors

    rooms[0] = RECT(w / 2, h / 2, RAND_RANGE(3, MAXW), RAND_RANGE(3, MAXH));
    lev->spawn_x = rooms[0].x + rooms[0].w / 2;
    lev->spawn_y = rooms[0].y + rooms[0].h / 2;
    int n = 1;
    int iter = 1;

    while (n < n_rooms_max && iter < n_rooms_max * 10) {
        // we select a random old room and a random side
        // we then try to attach a new room to that side
        int ori = RAND_RANGE(0, n - 1);
        rect or = rooms[ori];
        int s = RAND_RANGE(0, 3);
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
            dx = or.x;
            dy =
                RAND_RANGE(MAX(or.y, nry) + 1, MIN(or.y + or.h, nry + nrh) - 2);
        } else {
            // right
            nry = RAND_RANGE(or.y - nrh + 3, or.y + or.h - 3);
            nrx = or.x + or.w - 1;
            dx = or.x + or.w - 1;
            dy =
                RAND_RANGE(MAX(or.y, nry) + 1, MIN(or.y + or.h, nry + nrh) - 2);
        }

        rect new_room = RECT(nrx, nry, nrw, nrh);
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
            rooms[n] = new_room;
            doors[2 * n] = dx;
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

    printf("Done with the dungeon level!\n");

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

void insert_stairs(level *lev, int sux, int suy, int sdx, int sdy)
{
    entity *esu = new_entity(sux, suy, EN_STAIRS_UP);
    add_entity(lev, esu);
    lev->links[0] = esu;

    entity *esd = new_entity(sdx, sdy, EN_STAIRS_DOWN);
    add_entity(lev, esd);
    lev->links[1] = esd;
}