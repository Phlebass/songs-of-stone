#include "menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

menu *new_menu(float x, float y, const char *str)
{
    menu *nm = malloc(sizeof(menu));

    nm->x = x;
    nm->y = y;

    // Compute based on text size
    nm->width = 0;
    nm->height = 0;

    strncpy(nm->text, str, MENU_MAX_TEXT_LEN);
    nm->text[MENU_MAX_TEXT_LEN - 1] = '\0'; // this might not be necessary

    nm->n_links = 0;
    nm->links_chars = malloc(MENU_MAX_LINKS * sizeof(char));
    nm->links_menus = malloc(MENU_MAX_LINKS * sizeof(menu *));
    for (int i = 0; i < MENU_MAX_LINKS; i++) {
        nm->links_chars[i] = 0;
        nm->links_menus[i] = NULL;
    }

    return nm;
}

bool link_menu(menu *parent, char c, menu *child)
{
    // c must be a number or a lowercase letter
    if (c < '0' || ('9' < c && c < 'a') || c > 'z') {
        return false;
    }

    if (parent->n_links >= MENU_MAX_LINKS || get_menu_at(parent, c) != NULL)
        return false;

    parent->links_chars[parent->n_links] = c;
    parent->links_menus[parent->n_links] = child;
    parent->n_links++;
    return true;
}

menu *get_menu_at(menu *m, char c)
{
    for (int i = 0; i < m->n_links; i++) {
        if (m->links_chars[i] == c) {
            return m->links_menus[i];
        }
    }

    return NULL;
}