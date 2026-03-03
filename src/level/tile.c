
#include "tile.h"
#include "../renderer.h"

// {solid, transparent, letter, description, color_bg, color_main}
tile tile_types[10] = {
    // 0-4
    {true, false, ' ', "", BLACK, BLACK},
    {false, true, '.', "Dirt", PL_DEF_BG, PL_BROWN_LIGHT},
    {false, true, '.', "Floor", PL_DEF_BG, PL_GRAY_MED},
    {false, true, '.', "Grass", PL_DEF_BG, PL_GREEN},
    {true, false, '=', "Wooden wall", PL_BROWN_LIGHT, PL_DEF_BG},

    // 5-9
    {true, false, '#', "Stone wall", PL_GRAY_MED, PL_DEF_BG},
    {false, true, '+', "Fake wall", PL_GRAY_MED, PL_DEF_BG},
    {false, true, 0xF7, "Water", PL_DEF_BG, PL_BLUE_LIGHT},
    {true, true, 0xF7, "Deep water", PL_DEF_BG, PL_BLUE_DARK},
    {true, false, 0x05, "Tree", PL_DEF_BG, PL_CYAN_DARK},
};

tile get_tile_type(int t) { return (tile_types[t]); }
bool is_tile_solid(int t) { return tile_types[t].solid; }
bool is_tile_transparent(int t) { return tile_types[t].transparent; }