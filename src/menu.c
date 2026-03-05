#include "menu.h"
#include "options.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static menu_index curr_menu_index = 0;
static menu *curr_menu            = NULL;
static menu menus[MENU_NUMBER];

static void init_menu(menu *m, float x, float y, const char *str);

void init_menus()
{
    struct key_options key_opt = get_key_options();

    init_menu(&menus[MENU_PAUSE], 20, 20,
              "Game paused\nh - help\np - previous messages\nq - quit");

    char help_text[MENU_MAX_TEXT_LEN];
    snprintf(help_text, MENU_MAX_TEXT_LEN,
             "Move around with the VI keys or arrow keys\n"
             " %c - wait\n"
             " %c - examine\n"
             "%c%c - go up/down\n"
             " %c - jump (if you can)\n"
             " %c - dismount\n"
             " %c - cast a spell",
             key_opt.wait, key_opt.look, key_opt.up, key_opt.down, key_opt.jump,
             key_opt.unride, key_opt.cast);
    init_menu(&menus[MENU_HELP], 20, 20, help_text);

    init_menu(&menus[MENU_LOG], 20, 20, "");
    init_menu(&menus[MENU_QUIT], 20, 20,
              "Are you shure you want to quit?\n(y)es (n)o");

    link_menu(MENU_PAUSE, 'h', MENU_HELP);
    link_menu(MENU_PAUSE, 'p', MENU_LOG);
    link_menu(MENU_PAUSE, 'q', MENU_QUIT);
}

menu *new_menu(float x, float y, const char *txt)
{
    menu *m = malloc(sizeof(menu));
    m->x    = x;
    m->y    = y;

    // TODO: compute based on text size
    m->width  = 0;
    m->height = 0;

    strncpy(m->text, txt, MENU_MAX_TEXT_LEN);
    m->text[MENU_MAX_TEXT_LEN - 1] = '\0'; // this might not be necessary?

    m->n_links = 0;
    for (int i = 0; i < MENU_MAX_LINKS; i++) {
        m->links_chars[i] = 0;
        m->links_menus[i] = -1;
    }

    return m;
}

void init_menu(menu *m, float x, float y, const char *str)
{
    m->x = x;
    m->y = y;

    // TODO: compute based on text size
    m->width  = 0;
    m->height = 0;

    strncpy(m->text, str, MENU_MAX_TEXT_LEN);
    m->text[MENU_MAX_TEXT_LEN - 1] = '\0'; // this might not be necessary?

    m->n_links = 0;
    for (int i = 0; i < MENU_MAX_LINKS; i++) {
        m->links_chars[i] = 0;
        m->links_menus[i] = -1;
    }
}

void set_curr_menu(menu_index i)
{
    if (i < 0 || i >= MENU_NUMBER)
        return;
    curr_menu_index = i;
    curr_menu       = &menus[i];
}

void set_curr_menu_external(menu *m)
{
    curr_menu       = m;
    curr_menu_index = -1;
}

menu_index get_curr_menu_index() { return curr_menu_index; }
menu get_curr_menu() { return *curr_menu; }
menu *get_menu_at_index(menu_index i)
{
    if (i < 0 || i > MENU_NUMBER)
        return NULL;
    return &menus[i];
}

bool link_menu(menu_index p, char c, menu_index ch)
{

    menu *parent = get_menu_at_index(p);
    if (!parent)
        return false;

    // c must be a number or a lowercase letter
    if (c < '0' || ('9' < c && c < 'a') || c > 'z')
        return false;

    if (parent->n_links >= MENU_MAX_LINKS || get_menu_at_link(parent, c) < 0)
        return false;

    parent->links_chars[parent->n_links] = c;
    parent->links_menus[parent->n_links] = ch;
    parent->n_links++;
    return true;
}

menu_index get_menu_at_link(menu *m, char c)
{
    if (!m)
        return -1;

    for (int i = 0; i < m->n_links; i++) {
        if (m->links_chars[i] == c) {
            return m->links_menus[i];
        }
    }

    return -1;
}

void switch_curr_menu_link(char c)
{
    menu_index new_index = get_menu_at_link(curr_menu, c);
    set_curr_menu(new_index);
}