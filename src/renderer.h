
#ifndef RENDERER_H
#define RENDERER_H

// Palette
#define PL_GRAY_BLACK (Color){10, 11, 18, 255}
#define PL_GRAY_DARK (Color){32, 32, 46, 255}
#define PL_GRAY_MED (Color){69, 70, 84, 255}
#define PL_GRAY_LIGHT (Color){124, 125, 138, 255}
#define PL_GRAY_WHITE (Color){206, 207, 224, 255}

#define PL_BROWN_DARK (Color){36, 14, 4, 255}
#define PL_BROWN_LIGHT (Color){87, 51, 12, 255}
#define PL_SAND (Color){191, 144, 57, 255}
#define PL_ORANGE (Color){173, 85, 29, 255}
#define PL_RED (Color){128, 23, 14, 255}

#define PL_GREEN (Color){37, 138, 76, 255}
#define PL_CYAN_LIGHT (Color){28, 191, 153, 255}
#define PL_CYAN_DARK (Color){10, 69, 50, 255}
#define PL_BLUE_LIGHT (Color){18, 122, 150, 255}
#define PL_BLUE_DARK (Color){8, 28, 128, 255}

#define PL_DEF_BG PL_GRAY_BLACK

struct menu;
struct entity;

void init_renderer();
void draw_char(unsigned char c, float x, float y, struct Color background,
               struct Color main, float brightness);
void draw_text(float x, float y, const char *txt, Color c);
void draw_menu(struct menu m);
void draw_tile_description(int t);
void draw_entity_description(struct entity e);
void draw_unknown_description();

#endif