#include "main.h"
#include "logger.h"
#include "menu.h"
#include "options.h"

entity *player;
int offset_x = 0;
int offset_y = 0;

#define NUM_LEVELS 4
level *levels[NUM_LEVELS];

#define MAP_W 30
#define MAP_H 20

int main()
{
    read_options();
    struct screen_options opt  = get_screen_options();
    struct key_options key_opt = get_key_options();
    srand(time(NULL));
    InitWindow(opt.width, opt.height, "Hello!");
    init_renderer();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    printf("Done with basic init!\n");

    // ENGINE STUFF
    game_state gs = GS_PLAY;
    // x and y of the look mode
    int look_x = 0, look_y = 0;
    // turns until the log fades away
    char curr_log[LOG_MAX_CHARS] = {};
    new_message("Hello and welcome!");
    get_last_message(curr_log);

    // MENU
    menu *curr_menu  = NULL;
    menu *pause_menu = new_menu(
        20, 20, "Game paused\nh - help\np - previous messages\nq - quit");
    menu *inventory = new_menu(20, 20, "Empty Inventory");
    char help_text[MENU_MAX_TEXT_LEN];
    snprintf(help_text, MENU_MAX_TEXT_LEN,
             "Move around with the VI keys\n %c - wait\n %c - examine\n%c%c - "
             "go up/down",
             key_opt.wait, key_opt.look, key_opt.up, key_opt.down);
    menu *help = new_menu(20, 20, help_text);
    // The text here is taken from the logger
    menu *log_menu = new_menu(20, 20, "");

    if (!link_menu(pause_menu, 'i', inventory) ||
        !link_menu(pause_menu, 'h', help) ||
        !link_menu(pause_menu, 'p', log_menu))
        printf("problems linking menus\n");
    printf("Done with menus!\n");

#define ACTION_DATA_SIZE 10
    // stuff for the input processing
    int action_data[ACTION_DATA_SIZE];

    // PLAYER
    player        = new_entity(0, 0, ET_PLAYER);
    player->light = new_light_source(0, 0, 4.5, CH_LIGHT);

    // The FOV is the "targer" of the player
    // this is a bit of a hack, there probably is a better way...
    entity *player_fov = new_entity(0, 0, ET_SHADOW);
    player_fov->light  = new_light_source(0, 0, 50.0, CH_FOV);
    player->target     = player_fov;

    // LEVELS: generation and linking

    levels[0] = generate_plains(MAP_W * 2, MAP_H * 2, TILE_GRASS, TILE_TREE);
    //        generate_village(MAP_W, MAP_H, TILE_WALL_WOOD, TILE_GRASS,
    //        TILE_FLOOR);
    levels[1] = generate_cave_pont(MAP_W * 2, MAP_H * 2, TILE_WALL_STONE,
                                   TILE_GRASS, TILE_WATER);
    levels[2] = generate_caves(MAP_W, MAP_H, TILE_WALL_STONE, TILE_DIRT);
    levels[3] = generate_dungeon(MAP_W, MAP_H, TILE_FLOOR, TILE_WALL_STONE);

    // printing the levels to images
    // char buffer[30];
    // for (int i = 0; i < NUM_LEVELS; i++) {
    //     if (levels[i] == NULL)
    //         break;
    //     sprintf(buffer, "exports/lev%d.png", i);
    //     print_level(levels[i], buffer);
    // }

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
    stairs_down[3]->t_target = (teleport_target){-1, 0, 0};

    printf("levels are linked together!\n");

    level *lev = levels[0];

    add_player(lev, player);
    player->x        = lev->spawn_x;
    player->y        = lev->spawn_y;
    player->light->x = player->x;
    player->light->y = player->y;

    // at the beginning we update stuff once
    bool player_acted = true;

    int dpx, dpy;
    menu *nmen;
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
                } else if (e) {
                    player_interact(e, player);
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
                    player->x    = e->t_target.x;
                    player->y    = e->t_target.y;
                    player_acted = true;
                }
                break;
            case PLAY_WAIT:
                player_acted = true;
                break;
            case PLAY_OPEN_MENU:
                gs        = GS_MENU;
                curr_menu = pause_menu;
                break;
            case PLAY_LOOK:
                gs     = GS_LOOK;
                look_x = player->x;
                look_y = player->y;
                break;

                // ACTION IN LOOK STATE
            case LOOK_MOVE:
                look_x += action_data[1];
                look_y += action_data[2];
                break;

            case LOOK_EXIT:
                gs = GS_PLAY;
                break;

                // ACTION IN MENU STATE
            case MENU_LEAVE:
                gs = GS_PLAY;
                break;

            case MENU_CHANGE:
                // TODO find a less ugly way to deal with "actions"
                if (curr_menu == pause_menu && action_data[1] == 'q') {
                    exit_window = true;
                } else if (curr_menu == pause_menu && action_data[1] == 'p') {
                    // update the text of the log menu
                    get_messages(log_menu->text);
                }
                nmen = get_menu_at(curr_menu, action_data[1]);
                if (nmen) {
                    curr_menu = nmen;
                }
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
            draw_menu(*curr_menu);

            // LOOK MODE
        } else if (gs == GS_LOOK) {
#define CHAR_LOOK 'X'
            // draw_char(CHAR_LOOK, look_x * opt.grid_width + offset_x,
            //           look_y * opt.grid_height + offset_y, (Color){0, 0, 0,
            //           0}, (Color){255, 255, 255, 128}, 1);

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
            }
        }

        EndDrawing();

        player_acted = false;
        // printf("fps: %d\n", GetFPS());
    }

    CloseWindow();

    printf("Goodbye!\n");

    return 0;
}

entity *get_player() { return player; }