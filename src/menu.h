#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

#define MENU_DEF_X 20
#define MENU_DEF_Y 20

#define MENU_MAX_TEXT_LEN 500
#define MENU_MAX_LINKS 10

#define MENU_NUMBER 11
typedef enum menu_index {
    MENU_PAUSE = 0,
    MENU_HELP  = 1,
    MENU_LOG   = 2,
    MENU_RIDE  = 3,
    MENU_STATS = 4,
    MENU_QUIT  = 5,
    MENU_SONG  = 6,
    MENU_MAP   = 7,
    MENU_WIN   = 8,
    MENU_DEAD  = 9,
    MENU_MAIN  = 10,
} menu_index;

typedef struct menu menu;
struct menu {
    float x, y;
    int rows, columns;

    // string
    char text[MENU_MAX_TEXT_LEN];

    // This is to be understood as a data map char -> *menu
    int n_links;
    char links_chars[MENU_MAX_LINKS];
    menu_index links_menus[MENU_MAX_LINKS];
};

void init_menus();
void update_menu_size(menu *m);
menu *new_menu(float x, float y, const char *txt);
void set_curr_menu(menu_index i);
// this is used for non-standard menus
void set_curr_menu_external(menu *m);
menu get_curr_menu();
menu *get_menu_at_index(menu_index i);
menu_index get_curr_menu_index();

void update_log_menu();

// to work properly, c must be a number or a lowercase letter
bool link_menu(menu_index parent, char c, menu_index child);
menu_index get_menu_at_link(menu *m, char c);
void switch_curr_menu_link(char c);

#endif