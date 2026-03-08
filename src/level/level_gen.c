#include "../entity/entity.h"
#include "../entity/player.h"
#include "../entity/statue.h"
#include "../renderer.h"
#include "level.h"
#include "level_gen_utils.h"
#include "tile.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define SHRINES_PER_LEVEL 1

struct level *generate_from_image(const char *path)
{
    Image img = LoadImage(path);
    if (!IsImageValid(img)) {
        printf("Error! Image for level at %s not loaded", path);
        return NULL;
    }
    level *lev = new_level(img.width, img.height);
    set_base_light(lev, MAX_LIGHT);
    Color c;
    for (int i = 0; i < img.width; i++) {
        for (int j = 0; j < img.height; j++) {
            c = GetImageColor(img, i, j);
            if (ColorIsEqual(c, PL_GREEN)) {
                lev->tiles[i + j * img.width] = TILE_GRASS;
            } else if (ColorIsEqual(c, PL_SAND)) {
                lev->tiles[i + j * img.width] = TILE_DIRT;
            } else if (ColorIsEqual(c, PL_BLUE_LIGHT)) {
                lev->tiles[i + j * img.width] = TILE_WATER;
            } else if (ColorIsEqual(c, PL_BLUE_DARK)) {
                lev->tiles[i + j * img.width] = TILE_WATER_DEEP;
            } else if (ColorIsEqual(c, PL_GRAY_LIGHT)) {
                lev->tiles[i + j * img.width] = TILE_FLOOR;
            } else if (ColorIsEqual(c, PL_GRAY_MED)) {
                lev->tiles[i + j * img.width] = TILE_WALL_ROCK;
            } else if (ColorIsEqual(c, PL_CYAN_DARK)) {
                lev->tiles[i + j * img.width] = TILE_TREE;
            } else {
                lev->tiles[i + j * img.width] = TILE_WATER_DEEP;
            }
        }
    }

    UnloadImage(img);

    return lev;
}

// PLAINS
// floor with random trees
struct level *generate_forest(int w, int h, int depth, int tile_floor,
                              int tile_tree)
{

    bool *tiles = cellular_cave(w, h);

    printf("Generating a forest level...\n");

    level *lev = new_level(w, h);
    set_base_tile(lev, tile_floor);

    for (int i = 0; i < w * h; i++) {
        int r = rand() % 100;
        if (tiles[i] && r < 40) {
            lev->tiles[i] = tile_tree;
        } else if (tiles[i]) {
            lev->tiles[i] = TILE_GRASS_HIGH;
        } else if (!tiles[i] && r < 1) {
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

    printf("    done with the forest!\n");
    return lev;
}

// VILLAGE
// some rooms in an open field

level *generate_village(int width, int height, int depth, int tile_wall,
                        int tile_outside, int tile_inside)
{
    printf("Generating village level...\n");

    level *lev = new_level(width, height);
    set_base_light(lev, 2);
    set_base_tile(lev, tile_outside);

#define MAXW 10
#define MAXH 10
    int n_rooms      = (width * height) / ((MAXW * 2) * (MAXH * 2));
    int curr_n_rooms = 0;
    int i            = 0;
    // data of the new room to add
    int nrx, nry, nrw, nrh;
    rect r;
    light_source *l;

    rect rooms[n_rooms];

    // insert 3 shrines
    while (curr_n_rooms < 3 && i < 20) {
        nrx                 = RAND_RANGE(10, width - 20);
        nry                 = RAND_RANGE(10, height - 20);
        nrw                 = 5;
        nrh                 = 5;
        rooms[curr_n_rooms] = (rect){nrx, nry, nrw, nrh};
        curr_n_rooms++;
        draw_shrine(lev, nrx, nry, RAND_RANGE(3, 5), TILE_MARBLE_FLOOR,
                    TILE_MARBLE_WALL);
        set_tile(lev, nrx, nry, TILE_MARBLE_WALL);
        set_tile(lev, nrx, nry + nrh - 1, TILE_MARBLE_WALL);
        set_tile(lev, nrx + nrw - 1, nry + nrh - 1, TILE_MARBLE_WALL);
        set_tile(lev, nrx + nrw - 1, nry, TILE_MARBLE_WALL);
    }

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

        draw_room(lev, r, tile_inside, tile_wall);

        // doors and windows
        int dx, dy;
        for (int i = 0; i < 3; i++) {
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
            set_tile(lev, dx, dy, TILE_WINDOW);
        }
        set_tile(lev, dx, dy, tile_inside);

        // light
        l = new_light_source(nrx + (nrw / 2), nry + (nrh / 2),
                             RAND_RANGE(4, 9) + 0.5, CH_LIGHT);
        add_light_source(lev, l);

        curr_n_rooms++;
        i++;
    }

    bool solid[width * height];
    for (int i = 0; i < width * height; i++) {
        solid[i] = is_tile_solid(lev->tiles[i]);
    }

    // stairs
    // the first 3 rooms are shrines
    int su, sd;
    while (1) {
        su = RAND_RANGE(3, n_rooms - 1);
        sd = su;
        while (sd == su) {
            sd = RAND_RANGE(3, n_rooms - 1);
        }
        int sux = rooms[su].x + rooms[su].w / 2;
        int suy = rooms[su].y + rooms[su].h / 2;
        int sdx = rooms[sd].x + rooms[sd].w / 2;
        int sdy = rooms[sd].y + rooms[sd].h / 2;

        // -1 if the two are not connected
        if (compute_distance(width, height, solid, sux, suy, sdx, sdy) > 0) {
            insert_stairs(lev, sux, suy, sdx, sdy);
            break;
        }
    }

    insert_random_monsters(lev, width * height / 100, ET_FIREFLY);

    printf("    done with village!\n");
    return lev;
}

// CAVES
// Using cellular stuff
level *generate_caves(int w, int h, int depth, int tile_wall, int tile_floor)
{

    printf("Generating caves level...\n");

    level *lev = new_level(w, h);

    int iter    = 0;
    bool *tiles = cellular_cave(w, h);
    ;
    while (iter < 100) {
        for (int i = 0; i < w * h; i++) {
            // tiles
            if (tiles[i])
                lev->tiles[i] = tile_floor;
            else
                lev->tiles[i] = tile_wall;
        }
        if (insert_random_stairs(lev, (w + h) / 4)) {
            free(tiles);
            break;
        }
        // probably the caves are not connected enough:
        // they need to be generated again!
        *tiles = cellular_cave(w, h);
        iter++;
    }

    // shrines
    insert_random_shrines(lev, SHRINES_PER_LEVEL, TILE_MARBLE_FLOOR,
                          TILE_MARBLE_WALL);

    // light
    int n_lights;
    if (depth == 1) {
        set_base_light(lev, 1);
        n_lights = w * h / 100;
    } else if (depth == 2) {
        set_base_light(lev, 1);
        n_lights = w * h / 200;
    } else {
        set_base_light(lev, 0);
        n_lights = w * h / 400;
    }

    insert_random_lights(lev, n_lights, 2, 6);
    insert_random_monsters(lev, w * h / 200, ET_BAT);

    printf("    done with caves!\n");
    return lev;
}

// CAVES AND PONDS: a cellular automata

struct level *generate_cave_pond(int w, int h, int depth, int tile_wall,
                                 int tile_floor, int tile_pond)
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
    free(tiles);
    free(tiles_iter);

    insert_random_shrines(lev, SHRINES_PER_LEVEL, TILE_MARBLE_FLOOR,
                          TILE_MARBLE_WALL);

    if (!insert_random_stairs(lev, (w + h) / 4)) {
        // if this fails, probably the caves are not big enough
        printf("    generation failed! let's try again.\n");
        free_level(lev);
        return generate_cave_pond(w, h, depth, tile_wall, tile_floor,
                                  tile_pond);
    }

    // light and monsters
    int n_lights;
    int n_crocs;
    if (depth == 1) {
        set_base_light(lev, 5);
        n_lights = w * h / 50;
        n_crocs  = w * h / 400;
    } else if (depth == 2) {
        set_base_light(lev, 3);
        n_lights = w * h / 100;
        n_crocs  = w * h / 300;
    } else {
        set_base_light(lev, 1);
        n_lights = w * h / 200;
        n_crocs  = w * h / 50;
    }

    // insert crocs in water only
    int iter     = 0;
    int entities = 0;
    int x, y;
    entity *e;
    while (entities < n_crocs && iter < n_crocs * 20) {
        x = rand() % lev->width;
        y = rand() % lev->height;
        e = get_entity_at(lev, x, y);
        if (get_tile(lev, x, y) != tile_pond || (e && get_en_type(*e).solid))
            continue;
        e = new_entity(x, y, ET_CROC);
        add_entity(lev, e);
        entities++;
        iter++;
    }

    insert_random_lights(lev, n_lights, 3, 10);

    printf("    done with ponds!\n");
    return lev;
}

// ROOMS
// Commected rooms, possibly forming loops

struct level *generate_rooms(int w, int h, int depth, int tile_floor,
                             int tile_wall)
{

    printf("Generating rooms...\n");

    int max_rooms = w * h / 100;
    int n_rooms = 1, iter1 = 0, iter2 = 0;
    rect rooms[max_rooms];
    int doors[max_rooms * 2];
    rect new_room;

    // later this wil indicate the room type
    bool shrine;
    bool is_room_shrine[max_rooms];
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
    doors[0]          = rooms[0].x + 1;
    doors[1]          = rooms[0].y + 1;
    is_room_shrine[0] = false;

    while (iter1 < max_rooms * 10 && n_rooms < max_rooms) {
        if (n_shrines < n_rooms / 10 && n_shrines < SHRINES_PER_LEVEL) {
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
                rooms[n_rooms]          = new_room;
                doors[2 * n_rooms]      = dx;
                doors[2 * n_rooms + 1]  = dy;
                is_room_shrine[n_rooms] = shrine;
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

    int light_chance;
    if (depth == 1) {
        set_base_light(lev, 2);
        light_chance = 9;
    } else {
        set_base_light(lev, 0);
        light_chance = 8;
    }

    for (int i = 0; i < n_rooms; i++) {
        draw_room(lev, rooms[i], tile_floor, tile_wall);
        set_tile(lev, doors[2 * i], doors[2 * i + 1], tile_floor);

        if (is_room_shrine[i]) {
            printf("Shrine! %d - ", i);
            draw_shrine(lev, rooms[i].x, rooms[i].y, 4.5, TILE_MARBLE_FLOOR,
                        TILE_MARBLE_WALL);
            continue;
        }

        // add lights in most rooms
        if (rand() % 10 < light_chance) {
            light_source *l = new_light_source(rooms[i].x + rooms[i].w / 2,
                                               rooms[i].y + rooms[i].h / 2,
                                               rand() % 10 + 4, CH_LIGHT);
            add_light_source(lev, l);
        }
    }

    // find places where a short corridor connects distant rooms
    connect_distant(lev, n_rooms / 5, 30, tile_floor);
    insert_random_grates(lev, n_rooms * 2);

    if (!insert_random_stairs(lev, 50)) {
        printf("    Couldn't find far enough stairs! We need to try again\n");
        free_level(lev);
        return generate_rooms(w, h, depth, tile_floor, tile_wall);
    }

    printf("    done! %d rooms.\n", n_rooms);
    return lev;
}

level *generate_mazy_rooms(int w, int h, int depth, int tile_floor,
                           int tile_wall)
{
    printf("generating mazy rooms level...\n");

    level *lev = new_level(w, h);

    bool tiles[w * h];
    for (int i = 0; i < w * h; i++)
        tiles[i] = 0;
    generate_maze_dicotomic(tiles, w, 2, (rect){1, 1, w - 2, h - 2});

    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) {
            if (i == 0 || j == 0 || i == w - 1 || j == h - 1)
                lev->tiles[i + j * w] = tile_wall;
            else if (tiles[i + j * w] == 0)
                lev->tiles[i + j * w] = tile_floor;
            else if (tiles[i + j * w] == 1)
                lev->tiles[i + j * w] = tile_wall;
        }
    }

    // light
    set_base_light(lev, 3);

    // a corner for the up stair, the other for the shrine
    int st_x, st_x0, st_x1, sh_x, sh_x0, sh_x1;
    int st_y, st_y0, st_y1, sh_y, sh_y0, sh_y1;
    if (rand() % 2) {
        st_x0 = 1;
        st_x1 = w / 2 - w / 5;
        sh_x0 = w / 2 + w / 5;
        sh_x1 = w;
    } else {
        sh_x0 = 1;
        sh_x1 = w / 2 - w / 5;
        st_x0 = w / 2 + w / 5;
        st_x1 = w;
    }
    if (rand() % 2) {
        st_y0 = 1;
        st_y1 = h / 2 - w / 5;
        sh_y0 = h / 2 + w / 5;
        sh_y1 = h;
    } else {
        sh_y0 = 1;
        sh_y1 = h / 2 - w / 5;
        st_y0 = h / 2 + w / 5;
        st_y1 = h;
    }

    // stairs up
    st_x = -1;
    st_y = -1;
    while (get_solid_or_occupied(lev, st_x, st_y)) {
        st_x = RAND_RANGE(st_x0, st_x1);
        st_y = RAND_RANGE(st_y0, st_y1);
    }
    insert_stairs(lev, st_x, st_y, -1, -1);

    // shrine (sh_xy are the center coordiantes)
    sh_x = -1;
    sh_y = -1;
    while (!rect_in_range((rect){sh_x - 6, sh_y - 6, 13, 13}, w, h)) {
        sh_x = RAND_RANGE(sh_x0, sh_x1);
        sh_y = RAND_RANGE(sh_y0, sh_y1);
    }
    draw_room(lev, (rect){sh_x - 5, sh_y - 5, 11, 11}, tile_floor, tile_floor);
    draw_fancy_shrine(lev, sh_x - 3, sh_y - 3, STF_MOUS);

    // some random grates and passages
    // n_rooms è circa w*h/9
    connect_distant(lev, w * h / 36, (w + h) / 4, tile_floor);
    insert_random_grates(lev, w * h / 36);
    insert_random_lights(lev, w * h / 36, 5, 10);

    printf("    done with the mazy rooms!\n");
    return lev;
}

level *generate_maze_level(int w, int h)
{
    int tile_wall  = TILE_WALL_STONE;
    int tile_floor = TILE_GRASS;

    printf("generating maze level...");
    level *lev = new_level(w, h);
    // borders of the level

    bool tiles[w * h];
    for (int i = 0; i < w * h; i++)
        tiles[i] = 0;
    generate_maze_dicotomic(tiles, w, 1, (rect){1, 1, w - 2, h - 2});

    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) {
            if (i == 0 || j == 0 || i == w - 1 || j == h - 1)
                lev->tiles[i + j * w] = tile_wall;
            else if (tiles[i + j * w] == 0)
                lev->tiles[i + j * w] = tile_floor;
            else if (tiles[i + j * w] == 1)
                lev->tiles[i + j * w] = tile_wall;
        }
    }

    printf("    done with the maze!");
    return lev;
}