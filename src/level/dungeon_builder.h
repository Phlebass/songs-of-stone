#ifndef DUNGEON_BUILDER_H
#define DUNGEON_BUILDER_H

struct level;

// Builds the levels, links them together, etc
void build_dungeon(struct level **levels, int);

#endif