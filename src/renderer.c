#include "entity/entity.h"
#include "level/tile.h"
#include "menu.h"
#include "options.h"
#include <stdio.h>

#define FONT_PATH_R "res/fonts/SourceCodePro-Medium.ttf"
#define FONT_PATH_B "res/fonts/SourceCodePro-Bold.ttf"

Texture letters_spsh;
Font font_regular;
Font font_bold;
struct screen_options opt_rend;

void init_renderer()
{
    opt_rend = get_screen_options();

    char path[30];
    sprintf(path, "res/spritesheets/%d%d.png", opt_rend.grid_width,
            opt_rend.grid_height);
    letters_spsh = LoadTexture(path);
    if (!IsTextureValid(letters_spsh)) {
        printf("The texture has not been loaded!\n");
    }

#define DEF_FONT_SIZE 20
#define DEF_FONT_FILTER TEXTURE_FILTER_BILINEAR
    font_regular = LoadFontEx(FONT_PATH_R, DEF_FONT_SIZE, NULL, 0);
    if (!IsFontValid(font_regular)) {
        printf("The regular font has not been loaded!\n");
    } else {
        SetTextureFilter(font_regular.texture, DEF_FONT_FILTER);
    }

    font_bold = LoadFontEx(FONT_PATH_R, DEF_FONT_SIZE, NULL, 0);
    if (!IsFontValid(font_bold)) {
        printf("The bold font has not been loaded!\n");
    } else {
        SetTextureFilter(font_bold.texture, DEF_FONT_FILTER);
    }
}

void draw_char(unsigned char c, float x, float y, Color cback, Color cmain,
               float brightness)
{

    int cx = c % 16;
    int cy = c / 16;
    cmain.r *= brightness;
    cmain.g *= brightness;
    cmain.b *= brightness;
    cback.r *= brightness;
    cback.g *= brightness;
    cback.b *= brightness;
    // rectangle of the letter in the spritesheet
    Rectangle r =
        (Rectangle){cx * opt_rend.grid_width, cy * opt_rend.grid_height,
                    opt_rend.grid_width, opt_rend.grid_height};
    DrawRectangle(x, y, opt_rend.grid_width, opt_rend.grid_height, cback);
    DrawTextureRec(letters_spsh, r, (Vector2){x, y}, cmain);
}

void draw_text(float x, float y, const char *txt, Color c)
{
    DrawTextEx(font_regular, txt, (Vector2){x, y}, DEF_FONT_SIZE, 0, c);
}

void draw_menu(menu m)
{
    DrawTextEx(font_regular, m.text, (Vector2){m.x, m.y}, DEF_FONT_SIZE, 0,
               WHITE);
}

#define DESCRIPTION_MAX_LEN 40

void draw_tile_description(int t)
{
    tile tt = get_tile_type(t);
    draw_char(tt.letter, MENU_DEF_X, MENU_DEF_Y, tt.color_bg, tt.color_main, 1);
    DrawTextEx(font_regular, tt.description,
               (Vector2){MENU_DEF_X + opt_rend.grid_width * 2, MENU_DEF_Y},
               DEF_FONT_SIZE, 0, WHITE);
}
void draw_entity_description(entity e)
{
    entity_type et = get_en_type(e);
    draw_char(et.letter, MENU_DEF_X, MENU_DEF_Y, et.color_bg, et.color_main, 1);

    char string[DESCRIPTION_MAX_LEN];

    char *status = "";
    if (e.en_behav == AGGRESSIVE)
        status = " (aggressive)";
    else if (e.en_behav == AFRAID)
        status = " (afraid)";

    char *more = "";
    if (e.info_menu)
        more = " (more...)";

    snprintf(string, DESCRIPTION_MAX_LEN - 1, "%s%s%s",
             get_en_type(e).description, status, more);

    DrawTextEx(font_regular, string,
               (Vector2){MENU_DEF_X + opt_rend.grid_width * 2, MENU_DEF_Y},
               DEF_FONT_SIZE, 0, WHITE);
}

void draw_unknown_description()
{
    DrawTextEx(font_regular, "???",
               (Vector2){MENU_DEF_X + opt_rend.grid_width * 2, MENU_DEF_Y},
               DEF_FONT_SIZE, 0, WHITE);
}