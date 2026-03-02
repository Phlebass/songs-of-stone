#ifndef MENU_H
#define MENU_H

#include <stdbool.h>

#define MENU_DEF_X 20
#define MENU_DEF_Y 20

#define MENU_MAX_TEXT_LEN 500
#define MENU_MAX_LINKS 10

typedef struct menu menu;
struct menu {
    float x, y, width, height;

    // string
    char text[MENU_MAX_TEXT_LEN];

    // This is to be understood as a data map char -> *menu
    int n_links;
    char *links_chars;
    menu **links_menus;
};

menu *new_menu(float x, float y, const char *str);
// to work properly, c must be a number or a lowercase letter
bool link_menu(menu *parent, char c, menu *child);
menu *get_menu_at(menu *m, char c);

#endif