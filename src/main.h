#ifndef MAIN_H
#define MAIN_H

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/raylib.h"

#include "entity.h"
#include "input.h"
#include "level/level.h"
#include "level/level_gen.h"
#include "level/light.h"
#include "level/tile.h"
#include "renderer.h"
#include "utils.h"

struct entity;
struct entity *get_player();

#endif