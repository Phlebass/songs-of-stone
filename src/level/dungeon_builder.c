#include "dungeon_builder.h"
#include "../entity/entity.h"
#include "../entity/statue.h"
#include "level.h"
#include "level_gen.h"
#include "level_gen_utils.h"
#include "tile.h"
#include <stdio.h>
#include <stdlib.h>

void build_dungeon(level **levels, int num)
{

    // Entrance level: a forest and a cave

    level *lev0;
#define MAP_W 80
#define MAP_H 60
#define MOUNTAIN_H 70

    // the upper side of the level is a forest
    // the lower is the entrance to the main dungeon
    lev0 = generate_forest(MAP_W, MAP_H + MOUNTAIN_H, 0, TILE_GRASS, TILE_TREE);

    // light
    for (int x = 0; x < MAP_W; x++) {
        // in the north there is light
        for (int y = 0; y < MAP_H; y++) {
            add_light(lev0, x, y, MAX_LIGHT, CH_STATIC);
        }
        // the beginning of the cave is dimly lit
        for (int y = 0; y < MAX_LIGHT; y++) {
            add_light(lev0, x, y + MAP_H, MAX_LIGHT - y, CH_STATIC);
        }
    }

    // mountain in the south
    for (int i = 0; i < MAP_W; i++) {
        for (int j = MAP_H; j < MAP_H + MOUNTAIN_H; j++) {
            set_tile(lev0, i, j, TILE_WALL_ROCK);
        }
    }

    // jagged mountain edge: a cellular "strip"
    bool *tiles = cellular_cave(MAP_W, 20);
    for (int i = 0; i < MAP_W; i++) {
        for (int j = 0; j < 20; j++) {
            if (tiles[i + j * MAP_W] == 0)
                set_tile(lev0, i, j + MAP_H - 10, TILE_WALL_ROCK);
        }
    }
    free(tiles);

    // dungeon entrance
    int entrance_x = RAND_RANGE(MAP_W / 4, 3 * MAP_W / 4);
    for (int j = 0; j < 20; j++) {
        if (rand() % 20 < j)
            set_tile(lev0, entrance_x, j + MAP_H - 15, TILE_DIRT);
        else
            set_tile(lev0, entrance_x, j + MAP_H - 15, TILE_GRASS);
        if (rand() % 20 < j)
            set_tile(lev0, entrance_x - 1, j + MAP_H - 15, TILE_DIRT);
        else
            set_tile(lev0, entrance_x - 1, j + MAP_H - 15, TILE_GRASS);
        if (rand() % 20 < j)
            set_tile(lev0, entrance_x + 1, j + MAP_H - 15, TILE_DIRT);
        else
            set_tile(lev0, entrance_x + 1, j + MAP_H - 15, TILE_GRASS);
    }
    // main corridor
    for (int j = MAP_H + 5; j < MAP_H + MOUNTAIN_H - 10; j++) {
        set_tile(lev0, entrance_x, j, TILE_DIRT);
        set_tile(lev0, entrance_x - 1, j, TILE_DIRT);
        set_tile(lev0, entrance_x + 1, j, TILE_DIRT);
    }

    // main room
    int mrcx = entrance_x;
    int mrcy = MAP_H + 30;
    draw_room(lev0, (rect){mrcx - 4, mrcy - 4, 9, 9}, TILE_DIRT, TILE_DIRT);
    add_light_source(lev0, new_light_source(mrcx, mrcy, 7.5, CH_LIGHT));
    // add_entity(lev0, take_statue(mrcx, mrcy));
    draw_shrine(lev0, mrcx - 8, mrcy - 2, 0, TILE_MARBLE_FLOOR,
                TILE_MARBLE_WALL);
    draw_shrine(lev0, mrcx + 4, mrcy - 2, 0, TILE_MARBLE_FLOOR,
                TILE_MARBLE_WALL);

    // broken corridor
    int by = mrcy + 15;
    // xxx xx0 x00 xxx 0xx xx0 xxx x0x x00
    char *holes = "xxxxx0x00xxx0xxxx0xxxx0xx00";
    for (int i = 0; i < 9; i++) {
        for (int x = 0; x < 3; x++) {
            if (holes[3 * i + x] == 'x')
                set_tile(lev0, mrcx + x - 1, by + i, TILE_HOLE);
        }
    }

    // final room
    int fy = by + 15;
    draw_room(lev0, (rect){mrcx - 2, fy - 3, 5, 6}, TILE_DIRT, TILE_DIRT);
    draw_room(lev0, (rect){mrcx - 3, fy - 2, 7, 4}, TILE_DIRT, TILE_DIRT);
    add_entity(lev0, get_fancy_statue(mrcx, fy, STF_KING));

    // deers are added (in the upper half)
    int n_deer = MAP_W * MAP_H / 200;
    int n      = 0;
    int i      = 0;
    int x, y;
    while (n < n_deer && i < n_deer * 20) {
        x = rand() % MAP_W;
        y = rand() % MAP_H;
        if (!get_solid_or_occupied(lev0, x, y)) {
            n++;
            add_entity(lev0, new_entity(x, y, ET_DEER));
        }
        i++;
    }

    // these are used later to link other levels
    int main_stairs_x[4] = {mrcx - 2, mrcx - 2, mrcx + 2, mrcx + 2};
    int main_stairs_y[4] = {mrcy - 2, mrcy + 2, mrcy - 2, mrcy + 2};

    levels[0]     = lev0;
    lev0->spawn_x = -1;
    lev0->spawn_y = -1;
    while (get_tile(lev0, lev0->spawn_x, lev0->spawn_y) != TILE_GRASS) {
        lev0->spawn_x = RAND_RANGE(MAP_W / 4, 3 * MAP_W / 4);
        lev0->spawn_y = RAND_RANGE(5, MAP_H - 30);
    }
    // // for debugging
    // lev0->spawn_x = mrcx;
    // lev0->spawn_y = mrcy - 2;

    // OTHER LEVELS

    entity *su, *sd;
#define LINK_LEVELS(i, j)                                                      \
    {                                                                          \
        sd           = get_stairs_down(levels[i]);                             \
        su           = get_stairs_up(levels[j]);                               \
        sd->t_target = (teleport_target){j, su->x, su->y};                     \
        su->t_target = (teleport_target){i, sd->x, sd->y};                     \
    }

    entity *e;
    // i = 0,1,2,3 (see main_stairs[])
    // l = target level
#define LINK_MAIN_WITH(i, l)                                                   \
    {                                                                          \
        e = new_entity(main_stairs_x[i], main_stairs_y[i], ET_STAIRS_DOWN);    \
        e->t_target = (teleport_target){l, get_stairs_up(levels[l])->x,        \
                                        get_stairs_up(levels[l])->y};          \
        add_entity(levels[0], e);                                              \
        get_stairs_up(levels[l])->t_target =                                   \
            (teleport_target){0, main_stairs_x[i], main_stairs_y[i]};          \
    }

#define REMOVE_STAIRS_DOWN(i)                                                  \
    remove_entity(levels[i], get_stairs_down(levels[i]))

// 0 - caves branch
#define CAVE_INDEX(i) i + 1

    levels[CAVE_INDEX(0)] =
        generate_caves(MAP_W, MAP_H, 1, TILE_DIRT, TILE_WALL_ROCK);
    levels[CAVE_INDEX(1)] =
        generate_caves(MAP_W, MAP_H, 2, TILE_DIRT, TILE_WALL_ROCK);
    levels[CAVE_INDEX(2)] =
        generate_caves(MAP_W, MAP_H, 3, TILE_DIRT, TILE_WALL_ROCK);

    // the branch end is static
    levels[CAVE_INDEX(3)] = generate_from_image("res/levels/cave_final.png");
    insert_stairs(levels[CAVE_INDEX(3)], 65, 25, -1, -1);
    draw_fancy_shrine(levels[CAVE_INDEX(3)], 9, 22, STF_FUNG);
    set_base_light(levels[CAVE_INDEX(3)], 0);

    LINK_MAIN_WITH(0, CAVE_INDEX(0));
    LINK_LEVELS(CAVE_INDEX(0), CAVE_INDEX(1));
    LINK_LEVELS(CAVE_INDEX(1), CAVE_INDEX(2));
    LINK_LEVELS(CAVE_INDEX(2), CAVE_INDEX(3));

// 1 - ponds branch
#define POND_INDEX(i) i + 5

    levels[POND_INDEX(0)] = generate_cave_pond(MAP_W, MAP_H, 1, TILE_WALL_ROCK,
                                               TILE_GRASS, TILE_WATER);
    levels[POND_INDEX(1)] = generate_cave_pond(MAP_W, MAP_H, 2, TILE_WALL_ROCK,
                                               TILE_GRASS, TILE_WATER);
    levels[POND_INDEX(2)] = generate_cave_pond(MAP_W, MAP_H, 3, TILE_WALL_ROCK,
                                               TILE_GRASS, TILE_WATER);

    levels[POND_INDEX(3)] = generate_from_image("res/levels/pond_final.png");
    insert_stairs(levels[POND_INDEX(3)], 32, 39, -1, -1);
    draw_fancy_shrine(levels[POND_INDEX(3)], 42, 28, STF_CROC);
    set_base_light(levels[POND_INDEX(3)], 5);

    LINK_MAIN_WITH(1, POND_INDEX(0));
    LINK_LEVELS(POND_INDEX(0), POND_INDEX(1));
    LINK_LEVELS(POND_INDEX(1), POND_INDEX(2));
    LINK_LEVELS(POND_INDEX(2), POND_INDEX(3));

    // 2 - rooms branch
#define ROOMS_INDEX(i) i + 9

    levels[ROOMS_INDEX(0)] =
        generate_rooms(MAP_W, MAP_H, 1, TILE_FLOOR, TILE_WALL_STONE);
    levels[ROOMS_INDEX(1)] =
        generate_rooms(MAP_W, MAP_H, 2, TILE_FLOOR, TILE_WALL_STONE);
    levels[ROOMS_INDEX(2)] =
        generate_mazy_rooms(MAP_W, MAP_H, 3, TILE_FLOOR, TILE_WALL_STONE);

    LINK_MAIN_WITH(2, ROOMS_INDEX(0))
    LINK_LEVELS(ROOMS_INDEX(0), ROOMS_INDEX(1));
    LINK_LEVELS(ROOMS_INDEX(1), ROOMS_INDEX(2));

    // 3 - ruined village
    levels[12] = generate_village(MAP_W, MAP_H, 1, TILE_WALL_WOOD, TILE_GRASS,
                                  TILE_FLOOR);

    LINK_MAIN_WITH(3, 12);
    REMOVE_STAIRS_DOWN(12);

    printf("all levels are generated!\n\n");
}