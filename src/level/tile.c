
#include "tile.h"
#include "../renderer.h"

tile tile_types[17] = {
    // {solid, transparent, letter, description, color_bg, color_main}
    {true,  false, ' ',  "",             BLACK,          BLACK        },
    {false, true,  '.',  "Dirt",         PL_DEF_BG,      PL_SAND      },
    {false, true,  '.',  "Floor",        PL_DEF_BG,      PL_GRAY_MED  },
    {false, true,  '.',  "Grass",        PL_DEF_BG,      PL_GREEN     },
    {true,  false, '=',  "Wooden wall",  PL_BROWN_LIGHT, PL_DEF_BG    },

    // 5-9
    {true,  false, '#',  "Rock wall",    PL_GRAY_MED,    PL_DEF_BG    },
    {false, true,  '+',  "Fake wall",    PL_GRAY_MED,    PL_DEF_BG    },
    {false, true,  0xF7, "Water",        PL_DEF_BG,      PL_BLUE_LIGHT},
    {true,  true,  0xF7, "Deep water",   PL_DEF_BG,      PL_BLUE_DARK },
    {true,  false, 0x05, "Tree",         PL_DEF_BG,      PL_CYAN_DARK },

    // 10-14
    {false, false, 0xF4, "Tall grass",   PL_DEF_BG,      PL_GREEN     },
    {true,  true,  0xCE, "Grate",        PL_DEF_BG,      PL_GRAY_DARK },
    {true,  true,  0xF0, "Window",       PL_DEF_BG,      PL_GRAY_LIGHT},
    {false, true,  '-',  "Marble Floor", PL_DEF_BG,      PL_GRAY_LIGHT},
    {true,  false, '=',  "Marble Wall",  PL_GRAY_LIGHT,  PL_DEF_BG    },

    // 15-19
    {true,  true,  ',',  "Chasm",        BLACK,          PL_GRAY_DARK },
    {true,  false, '=',  "Stone wall",   PL_GRAY_MED,    PL_DEF_BG    },
};

tile get_tile_type(int t) { return (tile_types[t]); }
bool is_tile_solid(int t) { return tile_types[t].solid; }
bool is_tile_transparent(int t) { return tile_types[t].transparent; }