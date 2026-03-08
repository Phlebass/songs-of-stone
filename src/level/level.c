#include "level.h"
#include "../entity/entity.h"
#include "../entity/player.h"
#include "../options.h"
#include "../renderer.h"
#include "../utils.h"
#include "tile.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

bool option_memory = true;
struct screen_options opt;

level *new_level(int w, int h)
{
    level *lev = malloc(sizeof(level));

    lev->width   = w;
    lev->height  = h;
    lev->spawn_x = 0;
    lev->spawn_y = 0;
    lev->tiles   = calloc(w * h, sizeof(int));

    // Light: one grid for every channel
    lev->light = calloc(N_CHANNELS, sizeof(float *));
    for (int i = 0; i < N_CHANNELS; i++) {
        lev->light[i] = calloc(w * h, sizeof(float));
    }

    lev->memory = calloc(w * h, sizeof(int));

    lev->light_sources = new_list();
    lev->entities      = new_list();

    for (int i = 0; i < MAX_LEV_LINKS; i++) {
        lev->links[i] = NULL;
    }

    return lev;
}

// linking stuff
struct entity *get_stairs_up(level *lev) { return lev->links[0]; }
struct entity *get_stairs_down(level *lev) { return lev->links[1]; }

void add_light_source(level *lev, light_source *ls)
{
    list_add_front(lev->light_sources, ls);
}

void add_entity(level *lev, struct entity *ent)
{
    list_add_front(lev->entities, ent);
}
void remove_entity(level *lev, struct entity *ent)
{
    list_remove(lev->entities, ent);
}

void add_player(level *lev, struct entity *p)
{
    list_add_back(lev->entities, p);
}

void set_base_tile(level *lev, int tile)
{
    for (int i = 0; i < (lev->width) * (lev->height); i++) {
        lev->tiles[i] = tile;
    }
}

void set_base_light(level *lev, float l)
{
    for (int i = 0; i < (lev->width) * (lev->height); i++) {
        lev->light[CH_STATIC][i] = l;
    }
}

void update_level(level *lev)
{

    // evaluate fov (the player might have moved)
    // the player light is not updated
    reset_light(lev, CH_FOV);
    cast_light(lev, get_player_data()->player_fov);

    // proper entity update
    // the lights are that of the "previous turn"
    // but the fov is "new" (see above)
    // most entities don't care about light, some do care about fov
    list *iter = lev->entities->next;
    entity *e;
    while (iter) {
        e = iter->arg;
        update_entity(e, lev);
        iter = iter->next;
    }

    // light update
    reset_light(lev, CH_LIGHT);

    // level lights
    iter = lev->light_sources->next;
    while (iter) {
        cast_light(lev, iter->arg);
        iter = iter->next;
    }

    // entity lights
    iter = lev->entities->next;
    light_source *el;
    while (iter) {
        el = ((entity *)iter->arg)->light;
        if (el)
            cast_light(lev, el);
        iter = iter->next;
    }
}

void draw_level(level *lev, int offset_x, int offset_y)
{
    Color cmain;
    Color cback;
    char letter;
    int posx, posy;
    float ll = 0;
    int fov  = 0;

    opt = get_screen_options();

    // We only draw the tiles that are in the screen
    int min_x = -offset_x / opt.grid_width;
    if (min_x < 0)
        min_x = 0;
    int max_x = (opt.width - offset_x) / opt.grid_width;
    if (max_x >= lev->width)
        max_x = lev->width - 1;
    int min_y = -offset_y / opt.grid_height;
    if (min_y < 0)
        min_y = 0;
    int max_y = (opt.width - offset_y) / opt.grid_height;
    if (max_y >= lev->height)
        max_y = lev->height - 1;

    // drawing of the tiles
    for (int i = min_x; i <= max_x; i++) {
        for (int j = min_y; j <= max_y; j++) {

            tile tile_type = get_tile_type(get_tile(lev, i, j));
            posx           = i * opt.grid_width + offset_x;
            posy           = j * opt.grid_height + offset_y;

            // the tile is drawn from memory. The real tile will (possibly) be
            // drawn above
            if (option_memory && lev->memory[i + j * (lev->width)]) {
#define MEMORY_COLOR (Color){30, 30, 50, 255}
                if (tile_type.solid) {
                    draw_char((unsigned char)176, posx, posy, BLACK,
                              MEMORY_COLOR, 1);
                } else {
                    draw_char(0xFA, posx, posy, BLACK, MEMORY_COLOR, 1);
                }
            }

            ll  = get_total_light(lev, i, j);
            fov = get_light(lev, i, j, CH_FOV) > 0;
            if (fov == 0 || ll == 0)
                continue;

            // for walls light is seen from adiacent non-walls that are both
            // lighted and in fov This is done to avoid showing a lit wall if it
            // is lit from the "other side" Maybe it could be done better by
            // using the player position and only considering tiles adiacent in
            // the direction of the player
            if (!tile_type.transparent) {
                int dx[]  = {-1, +1, 0, 0, +1, -1, +1, -1};
                int dy[]  = {0, 0, +1, -1, +1, -1, -1, +1};
                int max_l = 0;

                for (int k = 0; k < 8; k++) {
                    if (get_transparent(lev, i + dx[k], j + dy[k]) &&
                        get_total_light(lev, i + dx[k], j + dy[k]) > max_l &&
                        get_light(lev, i + dx[k], j + dy[k], CH_FOV) > 0) {
                        max_l = get_total_light(lev, i + dx[k], j + dy[k]);
                    }
                }
                if (max_l == 0)
                    continue;
                ll = max_l;
            }

            // if a tile is seen, we must remember it
            lev->memory[i + j * (lev->width)] = true;

            // scale the color depending on the light
            if (ll > MAX_LIGHT)
                ll = MAX_LIGHT;
            float ll_f = ll / MAX_LIGHT;
            cmain      = tile_type.color_main;
            cback      = tile_type.color_bg;

            // We finally draw the charachter!
            draw_char(tile_type.letter, posx, posy, cback, cmain, ll_f);
        }
    }

    // drawing of the entities
    list *iter_e = lev->entities->next;
    while (iter_e) {
        entity *e      = (entity *)iter_e->arg;
        entity_type et = get_en_type(*e);
        posx           = e->x * opt.grid_width + offset_x;
        posy           = e->y * opt.grid_height + offset_y;

        // determining light
        ll  = get_total_light(lev, e->x, e->y);
        fov = get_light(lev, e->x, e->y, CH_FOV);
        if (fov == 0 || ll == 0) {
            ll = 0;
            // stairs and statues are drawn also from memory
            if ((e->type == ET_STAIRS_UP || e->type == ET_STAIRS_DOWN ||
                 e->type == ET_STATUE) &&
                get_memory(lev, e->x, e->y)) {
                draw_char(et.letter, posx, posy, BLACK, MEMORY_COLOR, 1);
                iter_e = iter_e->next;
                continue;
            }
        }

        // scale the color depending on the light
        if (ll > MAX_LIGHT)
            ll = MAX_LIGHT;
        float ll_f = (float)ll / MAX_LIGHT;
        cmain      = et.color_main;
        cback      = et.color_bg;
        letter     = et.letter;
        draw_char(letter, posx, posy, cback, cmain, ll_f);
        iter_e = iter_e->next;
    }
}

void print_level(level *lev, const char *path)
{
    Image level_img = GenImageColor(lev->width, lev->height, BLACK);
    for (int x = 0; x < lev->width; x++) {
        for (int y = 0; y < lev->height; y++) {
            tile t  = get_tile_type(get_tile(lev, x, y));
            Color c = t.color_main;
            if (ColorIsEqual(c, PL_DEF_BG)) {
                c = t.color_bg;
            }
            ImageDrawPixel(&level_img, x, y, c);
        }
    }
    ExportImage(level_img, path);
    UnloadImage(level_img);
}

Image print_level_map(level *lev)
{
    Image level_img = GenImageColor(lev->width, lev->height, BLACK);
    Color c;
    entity *e;
    for (int x = 0; x < lev->width; x++) {
        for (int y = 0; y < lev->height; y++) {
            c = BLANK;
            if (get_memory(lev, x, y)) {
                if (get_solid(lev, x, y))
                    c = PL_GRAY_WHITE;
                else
                    c = PL_GRAY_DARK;
                e = get_entity_at(lev, x, y);
                if (e && (e->type == ET_STAIRS_UP || e->type == ET_STAIRS_DOWN))
                    c = PL_SAND;
                else if (e && e->type == ET_STATUE)
                    c = PL_CYAN_LIGHT;
            }
            ImageDrawPixel(&level_img, x, y, c);
        }
    }
    entity *p = get_player_data()->player;
    ImageDrawPixel(&level_img, p->x, p->y, PL_ORANGE);
    return level_img;
}

void reset_light(level *lev, light_channel ch)
{
    for (int i = 0; i <= lev->width * lev->height; i++) {
        lev->light[ch][i] = 0;
    }
}

int get_tile(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return 0;
    return lev->tiles[x + y * lev->width];
}

bool get_transparent(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return false;
    return is_tile_transparent(lev->tiles[x + y * lev->width]);
}

bool get_solid(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return true;
    return is_tile_solid(lev->tiles[x + y * lev->width]);
}

bool get_memory(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return false;
    return lev->memory[x + y * lev->width];
}
void set_memory(level *lev, int x, int y, bool m)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return;
    lev->memory[x + y * lev->width] = m;
}

entity *get_entity_at(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return NULL;
    list *iter = lev->entities->next;
    entity *e;
    while (iter != NULL) {
        e = iter->arg;
        if (e->x == x && e->y == y) {
            return e;
        }
        iter = iter->next;
    }
    return NULL;
}

bool get_solid_or_occupied(level *lev, int x, int y)
{
    if (get_solid(lev, x, y)) {
        return true;
    }

    // we dont use get_entity_at because we may have more entities (ie stairs
    // and another)
    list *iter = lev->entities->next;
    entity *e  = NULL;
    while (iter) {
        e = iter->arg;
        if (e->x == x && e->y == y && get_en_type(*e).solid) {
            return true;
        }
        iter = iter->next;
    }

    return false;
}

void set_tile(level *lev, int x, int y, int t)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return;
    lev->tiles[x + y * lev->width] = t;
}

// ch: channel
float get_light(level *lev, int x, int y, light_channel ch)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return 0;
    return lev->light[ch][x + y * lev->width];
}

float get_total_light(level *lev, int x, int y)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return 0;
    float l = 0;
    // starts from 1 because channel 0 is player FOV
    for (int i = 1; i < N_CHANNELS; i++) {
        l += get_light(lev, x, y, i);
    }
    return l;
}

// sets light = max of current and given
// ch: channel
void add_light(level *lev, int x, int y, float l, light_channel ch)
{
    if (x < 0 || y < 0 || x >= lev->width || y >= lev->height)
        return;
    if (lev->light[ch][x + y * lev->width] >= l)
        return;
    lev->light[ch][x + y * lev->width] = l;
}

void free_level(level *lev)
{
    printf("level destruction...\n");
    free(lev->tiles);

    // Light: one grid for every channel
    for (int i = 0; i < N_CHANNELS; i++) {
        free(lev->light[i]);
    }
    if (lev->light)
        free(lev->light);

    free(lev->memory);

    list *iter = lev->light_sources->next;
    while (iter) {
        if (iter->arg)
            free((light_source *)iter->arg);
        iter = iter->next;
    }
    destroy_list(lev->light_sources);

    iter = lev->entities->next;
    while (iter) {
        if (iter->arg)
            free_entity(iter->arg);
        iter = iter->next;
    }
    destroy_list(lev->entities);

    free(lev);
    printf("    completed!\n");
}