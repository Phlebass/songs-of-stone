#include "menu.h"
#include "logger.h"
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

    init_menu(&menus[MENU_MAIN], MENU_DEF_X, MENU_DEF_Y,
              "S O N G S  of  S T O N E\n\n"
              "The monkey kingdom is in peril! many plagues are ravaging\n"
              "the land, and the only way to save the kingdom is for the\n"
              "high priests to chant an ancient powerful song, that\n"
              "is (probably) written down somewhere in the ruins of\n"
              "this ancient temple. Go and fetch it!\n\n"
              "n - new game\n"
              "q - quit\n");

    init_menu(&menus[MENU_PAUSE], MENU_DEF_X, MENU_DEF_Y,
              "Game paused\n"
              "h - help\n"
              "p - previous messages\n"
              "m - map\n"
              "q - quit");

    char help_text[MENU_MAX_TEXT_LEN];
    snprintf(help_text, MENU_MAX_TEXT_LEN,
             "Move around with the VI keys or arrow keys\n"
             " %c - wait\n"
             " %c - examine\n"
             " %c - open map\n"
             "%c%c - go up/down\n"
             " %c - jump (if you can)\n"
             " %c - dismount\n"
             " %c - sing\n\n"
             "If you want to change these keys, edit the OPTIONS file",
             key_opt.wait, key_opt.look, key_opt.map, key_opt.up, key_opt.down,
             key_opt.jump, key_opt.unride, key_opt.cast);
    init_menu(&menus[MENU_HELP], MENU_DEF_X, MENU_DEF_Y, help_text);

    init_menu(&menus[MENU_LOG], MENU_DEF_X, MENU_DEF_Y, "");
    init_menu(&menus[MENU_QUIT], MENU_DEF_X, MENU_DEF_Y,
              "Are you shure you want to quit?\n"
              "Progress will not be saved\n(y)es (n)o");

    init_menu(&menus[MENU_SONG], MENU_DEF_X, MENU_DEF_Y, "");
    init_menu(&menus[MENU_MAP], MENU_DEF_X, MENU_DEF_Y, "");

    init_menu(&menus[MENU_WIN], MENU_DEF_X, MENU_DEF_Y,
              "As you sing this song, you feel a great power, the same\n"
              "great power used in the past in times of great need.\n"
              "When you'll bring this song back to the kingdom and all\n"
              "will sing together the plagues will cease!\n\n"
              "C O N G R A T S !\n"
              "You have won!\n"
              "(you can still stick around if you want)");

    init_menu(&menus[MENU_DEAD], MENU_DEF_X, MENU_DEF_Y,
              "Y O U   D I E D !\n"
              "Press (q) to quit");

    link_menu(MENU_PAUSE, 'h', MENU_HELP);
    link_menu(MENU_PAUSE, 'p', MENU_LOG);
    link_menu(MENU_PAUSE, 'm', MENU_MAP);
    link_menu(MENU_PAUSE, 'q', MENU_QUIT);
    link_menu(MENU_QUIT, 'y', MENU_MAIN);
}

menu *new_menu(float x, float y, const char *txt)
{
    menu *m = malloc(sizeof(menu));
    init_menu(m, x, y, txt);
    return m;
}
void update_menu_size(menu *m)
{
    // row, colum, general iterators
    int ri = 0, ci = 0, i = 0;
    int max_r_len = 0;
    while (m->text[i] != '\0') {
        ri = 0;
        while (m->text[i] != '\n' && m->text[i] != '\0') {
            ri++;
            i++;
        }
        // a row is finished
        if (max_r_len < ri)
            max_r_len = ri;
        ci++;
        i++;
    }
    m->rows    = ci;
    m->columns = max_r_len;
}

void init_menu(menu *m, float x, float y, const char *str)
{
    m->x = x;
    m->y = y;

    strncpy(m->text, str, MENU_MAX_TEXT_LEN);
    m->text[MENU_MAX_TEXT_LEN - 1] = '\0'; // this might not be necessary?

    update_menu_size(m);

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

void update_log_menu()
{
    get_messages(menus[MENU_LOG].text);
    update_menu_size(&menus[MENU_LOG]);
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