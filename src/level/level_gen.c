#include "../entity/entity.h"
#include "../entity/player.h"
#include "level.h"
#include "level_gen_utils.h"
#include "tile.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// PLAINS
// floor with random trees
struct level *generate_plains(int w, int h, int tile_floor, int tile_tree)
{

    bool *tiles = cellular_cave(w, h);

    printf("Generating a plains level...\n");

    level *lev = new_level(w, h);
    set_base_tile(lev, tile_floor);
    set_base_light(lev, MAX_LIGHT);

    for (int i = 0; i < w * h; i++) {
        int r = rand() % 100;
        if (tiles[i] && r < 20) {
            lev->tiles[i] = tile_tree;
        } else if (tiles[i] && r < 40) {
            lev->tiles[i] = TILE_GRASS_HIGH;
        } else if (!tiles[i] && r < 5) {
            lev->tiles[i] = TILE_GRASS_HIGH;
        }
    }

    // trees on the edges
    for (int x = 0; x < w; x++) {
        lev->tiles[x + 0 * w]       = tile_tree;
        lev->tiles[x + (h - 1) * w] = tile_tree;
    }
    for (int y = 0; y < h; y++) {
        lev->tiles[0 + y * w]     = tile_tree;
        lev->tiles[w - 1 + y * w] = tile_tree;
    }

    insert_random_stairs(lev);

    insert_random_monsters(lev, w * h / 200, ET_DEER);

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
    int n_shrines    = 3;
    int curr_n_rooms = 0;
    int i            = 0;
    // data of the new room to add
    int nrx, nry, nrw, nrh;
    rect r;
    light_source *l;

    rect rooms[n_rooms + n_shrines];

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

    i = 0;
    while (curr_n_rooms < n_rooms + n_shrines && i < 100) {
        nrx = rand() % (width - 5);
        nry = rand() % (height - 5);

        // check for collisions
        bool collision = false;
        for (int pr = 0; pr < curr_n_rooms; pr++) {
            if (rect_collide((rect){nrx, nry, 5, 5}, (rooms[pr]))) {
                collision = true;
                break;
            }
        }
        if (collision) {
            i++;
            continue;
        }
        rooms[curr_n_rooms] = (rect){nrx, nry, 5, 5};
        curr_n_rooms++;
        i++;

        draw_shrine(lev, nrx, nry, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);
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

    insert_random_monsters(lev, width * height / 100, ET_FIREFLY);

    printf("    done with rooms!\n");
    return lev;
}

// CAVES
// Using cellular stuff
level *generate_caves(int w, int h, int tile_wall, int tile_floor)
{

    printf("Generating caves level...\n");

    bool *tiles = cellular_cave(w, h);

    // putting stuff in the level
    level *lev = new_level(w, h);
    for (int i = 0; i < w * h; i++) {
        // tiles
        if (tiles[i])
            lev->tiles[i] = tile_wall;
        else
            lev->tiles[i] = tile_floor;
    }

    // shrines
    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);
    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);
    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);

    printf("addinbg lights...\n");
    // some random lights
    int n_lights = w * h / 100;
    for (int i = 0; i < n_lights; i++) {
        light_source *ls =
            new_light_source(rand() % w, rand() % h, rand() % 5 + 4, CH_LIGHT);
        add_light_source(lev, ls);
    }

    printf("adding bats...\n");
    insert_random_stairs(lev);
    insert_random_monsters(lev, w * h / 200, ET_BAT);

    free(tiles);
    printf("    done with caves!\n");
    return lev;
}

// CAVES AND PONDS: a cellular automata

struct level *generate_cave_pond(int w, int h, int tile_wall, int tile_floor,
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

    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);
    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);
    insert_random_shrine(lev, TILE_MARBLE_FLOOR, TILE_MARBLE_WALL);

    insert_random_stairs(lev);
    insert_random_monsters(lev, w * h / 200, ET_CROC);

    // some lights
    int i = 0, x, y;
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
    int n_rooms_max = (w * h) / ((MAXW / 2) * (MAXH / 2));
    printf("Generating a dungeon with %d rooms\n", n_rooms_max);
    rect rooms[n_rooms_max];
    rect new_room;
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

        // door
        int dx, dy;
        new_room = (rect){0, 0, RAND_RANGE(3, MAXW), RAND_RANGE(3, MAXW)};
        find_adiacent_rect(or, &new_room, &dx, &dy);
        bool collision = !rect_in_range(new_room, w, h);

        // check for collisions with the other rooms
        for (int i = 0; i < n && !collision; i++) {
            if (i == ori)
                continue;
            if (rect_collide_soft(new_room, rooms[i])) {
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

// DUNGEON LOOPS
// Commected rooms, possibly forming loops

struct level *generate_dungeon_loops(int w, int h, int tile_floor,
                                     int tile_wall)
{

    printf("Generating dungeon with loops...\n");

    // quite high... insert rooms until there is space
    int max_rooms = w * h / 50;
    int n_rooms = 1, iter1 = 0, iter2 = 0;
    rect rooms[max_rooms];
    int doors[max_rooms * 2];
    rect new_room;

    // later this wil indicate the room type
    bool shrine;
    bool is_room_srine[max_rooms];
    int n_shrines = 0;

    int nrw, nrh, dx, dy;
    int ori;
    bool collision;

    nrw      = RAND_RANGE(5, 10);
    nrh      = RAND_RANGE(5, 10);
    rooms[0] = (rect){
        .x = RAND_RANGE(0, w - nrw),
        .y = RAND_RANGE(0, h - nrh),
        .w = nrw,
        .h = nrh,
    };
    // not a real door
    doors[0] = rooms[0].x + 1;
    doors[1] = rooms[0].y + 1;

    while (iter1 < max_rooms * 10 && n_rooms < max_rooms) {
        if (n_shrines < n_rooms / 10) {
            nrw    = 5;
            nrh    = 5;
            shrine = true;
        } else {
            nrw    = RAND_RANGE(5, 10);
            nrh    = RAND_RANGE(5, 10);
            shrine = false;
        }
        // two cycles to give big rooms more chances to be inserted
        iter2 = 0;
        while (iter2 < 10) {
            // find an old room and put a new room newxt to it
            new_room = (rect){0, 0, nrw, nrh};
            ori      = rand() % n_rooms;
            find_adiacent_rect(rooms[ori], &new_room, &dx, &dy);
            collision = !rect_in_range(new_room, w, h);
            if (!collision) {
                for (int i = 0; i < n_rooms; i++) {
                    if (i != ori && rect_collide_soft(rooms[i], new_room)) {
                        collision = true;
                        break;
                    }
                }
            }
            if (!collision) {
                // new room!
                rooms[n_rooms]         = new_room;
                doors[2 * n_rooms]     = dx;
                doors[2 * n_rooms + 1] = dy;
                is_room_srine[n_rooms] = shrine;
                if (shrine)
                    n_shrines++;
                n_rooms++;
                break;
            } else {
                iter2++;
            }
        }
        iter1++;
    }

    level *lev = new_level(w, h);
    set_base_tile(lev, tile_wall);

    for (int i = 0; i < n_rooms; i++) {
        draw_room(lev, rooms[i], tile_floor, tile_wall);
        set_tile(lev, doors[2 * i], doors[2 * i + 1], tile_floor);

        if (is_room_srine[i]) {
            draw_shrine(lev, rooms[i].x, rooms[i].y, TILE_MARBLE_FLOOR,
                        TILE_MARBLE_WALL);
            continue;
        }

        // add lights in most rooms
        if (rand() % 4) {
            light_source *l = new_light_source(rooms[i].x + rooms[i].w / 2,
                                               rooms[i].y + rooms[i].h / 2,
                                               rand() % 10 + 4, CH_LIGHT);
            add_light_source(lev, l);
        }
    }

    // find places where a short corridor connects distant rooms
    bool tiles[w * h];
    for (int i = 0; i < w * h; i++) {
        tiles[i] = is_tile_solid(lev->tiles[i]);
    }
#define CONNECT_DIST 30
    int max_connections = n_rooms / 5;
    int num_connections = 0;
    iter1               = 0;
    int x, y;
    while (num_connections < max_connections && iter1 < max_connections * 50) {
        x = RAND_RANGE(2, w - 3);
        y = RAND_RANGE(2, h - 3);
        if (get_solid(lev, x, y)) {
            // horizontal path?
            if (!get_solid(lev, x - 2, y) && !get_solid(lev, x + 2, y) &&
                compute_distance(w, h, tiles, x - 2, y, x + 2, y) >
                    CONNECT_DIST) {
                for (int xx = -1; xx <= 1; xx++) {
                    set_tile(lev, x + xx, y, tile_floor);
                    tiles[x + xx + y * w] = 0;
                }
                num_connections++;
            }
            // vertical path?
            if (!get_solid(lev, x, y - 2) && !get_solid(lev, x, y + 2) &&
                compute_distance(w, h, tiles, x, y - 2, x, y + 2) >
                    CONNECT_DIST) {
                for (int yy = -1; yy <= 1; yy++) {
                    set_tile(lev, x, y + yy, tile_floor);
                    tiles[x + (y + yy) * w] = 0;
                }
                num_connections++;
            }
        }
        iter1++;
    }

    // find places where grates can be added
    int max_grates = n_rooms * 2;
    int n_grates   = 0;
    iter1          = 0;
    while (n_grates < max_grates && iter1 < max_grates * 10) {
        x = rand() % w;
        y = rand() % h;
        if ((get_solid(lev, x, y) && get_solid(lev, x, y - 1) &&
             get_solid(lev, x, y + 1) && !get_solid(lev, x - 1, y) &&
             !get_solid(lev, x + 1, y)) ||
            (get_solid(lev, x, y) && get_solid(lev, x - 1, y) &&
             get_solid(lev, x + 1, y) && !get_solid(lev, x, y - 1) &&
             !get_solid(lev, x, y + 1))) {
            set_tile(lev, x, y, TILE_GRATE);
            n_grates++;
        }
        iter1++;
    }

    insert_random_stairs(lev);

    printf("    done! %d rooms. %d connections in %d iterations\n", n_rooms,
           num_connections, iter1);
    return lev;
}
