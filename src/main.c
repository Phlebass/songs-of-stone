#include "main.h"
#include "entity/statue.h"
#include "logger.h"
#include "menu.h"
#include "options.h"
#include "song.h"

#define NUM_LEVELS 5
level *levels[NUM_LEVELS];

#define MAP_W 40
#define MAP_H 30

int main()
{
    read_options();
    struct screen_options opt = get_screen_options();
    // struct key_options key_opt = get_key_options();
    srand(time(NULL));
    InitWindow(opt.width, opt.height, "Hello!");
    init_renderer();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    printf("Done with basic init!\n");

    // ENGINE STUFF
    game_state gs     = GS_PLAY;
    substate_look ssl = EXAMINE;
    // display scroll
    int offset_x = 0;
    int offset_y = 0;
    // x and y of the look mode
    int look_x = 0, look_y = 0;
    // log stuff
    char curr_log[LOG_MAX_CHARS] = {};
    new_message("Hello and welcome!");

    // stuff for the input processing
#define ACTION_DATA_SIZE 10
    int action_data[ACTION_DATA_SIZE];

    init_menus();

    // PLAYER
    init_player_data();
    init_songs();
    // this is for convenient access
    entity *player = get_player_data()->player;

    // LEVELS: generation and linking
    generate_statues();

    levels[0] = generate_plains(MAP_W, MAP_H, TILE_GRASS, TILE_TREE);
    levels[1] =
        generate_village(MAP_W, MAP_H, TILE_WALL_WOOD, TILE_GRASS, TILE_FLOOR);
    levels[2] = generate_cave_pond(MAP_W, MAP_H, TILE_WALL_STONE, TILE_GRASS,
                                   TILE_WATER);
    levels[3] = generate_caves(MAP_W, MAP_H, TILE_WALL_STONE, TILE_DIRT);
    levels[4] =
        generate_dungeon_loops(MAP_W, MAP_H, TILE_FLOOR, TILE_WALL_STONE);

    // level *test = generate_caves(150, 100, TILE_WALL_STONE, TILE_DIRT);
    // print_level(test, "exports/test.png");

    printf("levels are generated!\n");

    entity *stairs_up[NUM_LEVELS];
    entity *stairs_down[NUM_LEVELS];
    for (int i = 0; i < NUM_LEVELS; i++) {
        stairs_up[i]   = get_stairs_up(levels[i]);
        stairs_down[i] = get_stairs_down(levels[i]);
    }

#define LINK_UP(i)                                                             \
    stairs_up[i]->t_target = (teleport_target)                                 \
    {                                                                          \
        i - 1, stairs_down[i - 1]->x, stairs_down[i - 1]->y                    \
    }
#define LINK_DOWN(i)                                                           \
    stairs_down[i]->t_target = (teleport_target)                               \
    {                                                                          \
        i + 1, stairs_up[i + 1]->x, stairs_up[i + 1]->y                        \
    }

    stairs_up[0]->t_target = (teleport_target){-1, 0, 0};
    LINK_DOWN(0);
    LINK_UP(1);
    LINK_DOWN(1);
    LINK_UP(2);
    LINK_DOWN(2);
    LINK_UP(3);
    LINK_DOWN(3);
    LINK_UP(4);
    stairs_down[4]->t_target = (teleport_target){-1, 0, 0};

    printf("levels are linked together!\n");

    // current level
    level *lev = levels[0];

    add_player(lev, player);
    player->x = lev->spawn_x;
    player->y = lev->spawn_y;
    update_player(lev);
    bool player_acted = true;

    int dpx, dpy;
    entity *e = NULL;

    bool exit_window = false;
    while (!WindowShouldClose() && !exit_window) {

        if (process_input(gs, action_data)) {

            // ACTION IN PLAY STATE
            switch (action_data[0]) {
            case PLAY_MOVE:
                dpx = action_data[1];
                dpy = action_data[2];
                e   = get_entity_at(lev, player->x + dpx, player->y + dpy);
                if (move_entity(player, lev, dpx, dpy)) {
                    player_acted = true;
                    // also updates player lights
                    teleport_player(player->x, player->y);
                } else if (e) {
                    player_interact(e, player, lev);
                    player_acted = true;
                }
                break;
            case PLAY_STAIRS:
                e = get_entity_at(lev, player->x, player->y);
                if ((e && action_data[1] == 0 && e->type == ET_STAIRS_UP) ||
                    (e && action_data[1] == 1 && e->type == ET_STAIRS_DOWN)) {
                    int tl = e->t_target.level;
                    if (tl < 0 || tl >= NUM_LEVELS) {
                        new_message("These stairs don't lead anywhere.");
                        break;
                    }
                    remove_entity(lev, player);
                    lev = levels[tl];
                    add_player(lev, player);
                    teleport_player(e->t_target.x, e->t_target.y);
                    player_acted = true;
                }
                break;
            case PLAY_WAIT:
                player_acted = true;
                break;
            case PLAY_UNRIDE:
                if (get_player_data()->is_riding) {
                    get_player_data()->is_riding = false;
                    // spawn a dear
                    e         = new_entity(player->x, player->y, ET_DEER);
                    e->target = player;
                    add_entity(lev, e);
                    // update to let it go to an adiacent tile
                    update_entity(e, lev);
                }
                break;
            case PLAY_OPEN_MENU:
                gs = GS_MENU;
                set_curr_menu(action_data[1]);
                break;
            case PLAY_LOOK:
                if (action_data[1] == JUMP && !get_player_data()->is_riding) {
                    new_message("You can't jump");
                    break;
                }
                gs     = GS_LOOK;
                ssl    = action_data[1];
                look_x = player->x;
                look_y = player->y;
                break;
            case PLAY_SONG:
                gs = GS_SONG;
                reset_song_buffer();
                break;

                // ACTION IN LOOK STATE
            case LOOK_MOVE:
                look_x += action_data[1];
                look_y += action_data[2];
                break;

            case LOOK_EXIT:
                gs = GS_PLAY;
                break;

            case LOOK_SELECT:
                if (ssl == EXAMINE) {
                    e = get_entity_at(lev, look_x, look_y);
                    if (e && e->info_menu &&
                        get_total_light(lev, look_x, look_y) > 0 &&
                        get_light(lev, look_x, look_y, CH_FOV)) {
                        gs = GS_MENU;
                        set_curr_menu_external(e->info_menu);
                    }
                } else if (ssl == JUMP && player_jump(lev, look_x, look_y)) {
                    gs           = GS_PLAY;
                    player_acted = true;
                }
                break;

                // ACTION IN MENU STATE
            case MENU_LEAVE:
                gs = GS_PLAY;
                break;

            case MENU_CHANGE:
                // TODO find a less ugly way to deal with "actions"
                if (get_curr_menu_index() == MENU_QUIT &&
                    action_data[1] == 'y') {
                    exit_window = true;
                } else if (get_curr_menu_index() == MENU_QUIT &&
                           action_data[1] == 'n') {
                    set_curr_menu(MENU_PAUSE);
                    break;
                } else if (get_curr_menu_index() == MENU_PAUSE &&
                           action_data[1] == 'p') {
                    // update the text of the log menu
                    get_messages(get_menu_at_index(MENU_LOG)->text);
                }
                switch_curr_menu_link((char)action_data[1]);
                break;

            case SONG_LEAVE:
                gs = GS_PLAY;
                break;
            case SONG_NOTE:
                add_note(action_data[1]);
                break;
            case SONG_CONFIRM:
                confirm_notes(lev);
                gs           = GS_PLAY;
                player_acted = true;
                break;
            case SONG_REMOVE:
                remove_note();
                break;

            default:
                break;
            }
        }

        if (player_acted) {
            update_level(lev);
            decrement_show_log_counter();
        }

        //
        // DRAW
        //
        offset_x = opt.width / 2 - player->x * opt.grid_width;
        offset_y = opt.height / 2 - player->y * opt.grid_height;

        BeginDrawing();
        ClearBackground(BLACK);

        draw_level(lev, offset_x, offset_y);

        if (get_show_log_counter() >= 4) {
            get_last_message(curr_log);
            draw_text(20, opt.height - 40, curr_log, WHITE);
        } else if (get_show_log_counter() > 0) {
            draw_text(20, opt.height - 40, curr_log,
                      (Color){255, 255, 255, get_show_log_counter() * 65});
        }

        // MENU MODE
        if (gs == GS_MENU) {
            draw_menu(get_curr_menu());

            // LOOK MODE
        } else if (gs == GS_LOOK) {

            entity *e  = get_entity_at(lev, look_x, look_y);
            int rend_x = look_x * opt.grid_width + offset_x;
            int rend_y = look_y * opt.grid_height + offset_y;
            if (e && get_light(lev, look_x, look_y, CH_FOV) &&
                get_total_light(lev, look_x, look_y) > 0) {
                draw_entity_description(*e);
                draw_char(get_en_type(*e).letter, rend_x, rend_y,
                          get_en_type(*e).color_main, get_en_type(*e).color_bg,
                          1);
            } else if (get_memory(lev, look_x, look_y)) {
                tile t = get_tile_type(get_tile(lev, look_x, look_y));
                draw_tile_description(get_tile(lev, look_x, look_y));
                draw_char(t.letter, rend_x, rend_y, t.color_main, t.color_bg,
                          1);
            } else {
                draw_unknown_description();
                draw_char(' ', rend_x, rend_y, PL_GRAY_WHITE, BLACK, 1);
            }

            if (ssl == JUMP) {
                // this is very wasteful and dumb!!!
                for (int i = -2; i <= 2; i++) {
                    for (int j = -2; j <= 2; j++) {
                        if (i * i + j * j != 5)
                            continue;
                        rend_x = (player->x + i) * opt.grid_width + offset_x;
                        rend_y = (player->y + j) * opt.grid_height + offset_y;
                        if (get_solid_or_occupied(lev, player->x + i,
                                                  player->y + j))
                            draw_char('X', rend_x, rend_y, BLANK, RED, 1);
                        else
                            draw_char('X', rend_x, rend_y, BLANK, WHITE, 1);
                    }
                }
            }

            // SONG MODE
        } else if (gs == GS_SONG) {
            char song_info[SONG_INFO_LEN];
            print_songs_info(song_info);
            draw_text(20, 20, song_info, WHITE);
        }

        EndDrawing();

        player_acted = false;
        // printf("fps: %d\n", GetFPS());
    }

    CloseWindow();

    printf("Goodbye!\n");

    return 0;
}