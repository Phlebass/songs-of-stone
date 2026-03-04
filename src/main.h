#ifndef MAIN_H
#define MAIN_H

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/raylib.h"

#include "entity/entity.h"
#include "entity/player.h"
#include "input.h"
#include "level/level.h"
#include "level/level_gen.h"
#include "level/light.h"
#include "level/tile.h"
#include "menu.h"
#include "renderer.h"
#include "utils.h"

void open_menu(menu_index);

#endif