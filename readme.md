# TITLE

This repository contains the source code of ???, a game that was built with C and raylib for the 7 days roguelike 2026 game jam.

## Compile instructions

This game was built using version 5.5 of [raylib](https://github.com/raysan5/raylib).

On linux (where i have developed the game), the easyest way to build it is probably to download the raylib executables from [here](https://github.com/raysan5/raylib/releases/tag/5.5) and run something like

```
gcc src/*.c src/*/*.c -L path/to/ray/lib -l:libraylib.a -lm -o game
```

There is a makefile as well: you can edit the path there and use it.

On other platforms, you should follow the instructions [here](https://github.com/raysan5/raylib).

## The game

The monkey kingdom is in peril! The only way to save it is for the high priests to chant an ancient powerful song, that is (probably) written down somewhere in the ruins of this ancient temple.

This is an exploration game with no combat: you gain abiblities by finding clues about magic songs, and you can use them to navigate deeper and deeper in the temple.
