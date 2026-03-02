
#include "tile.h"
#include "renderer.h"

tile tile_types[7] = {
    {true, false, ' ', "", BLACK, BLACK},
    {false, true, '.', "dirt", PL_DEF_BG, PL_SAND},
    {false, true, '.', "floor", PL_DEF_BG, PL_GRAY_MED},
    {false, true, '.', "grass", PL_DEF_BG, GREEN},
    {true, false, '=', "wooden wall", PL_BROWN_LIGHT, PL_DEF_BG},
    {true, false, '#', "stone wall", PL_GRAY_MED, PL_DEF_BG},
    {false, true, '+', "fake wall", PL_GRAY_MED, PL_DEF_BG},
};

tile get_tile_type(int t) { return (tile_types[t]); }
bool is_tile_solid(int t) { return tile_types[t].solid; }
bool is_tile_transparent(int t) { return tile_types[t].transparent; }