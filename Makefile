CC = gcc
FLAGS = -Wall
OBJ = build/main.o build/level.o build/light.o build/renderer.o build/tile.o build/level_gen.o build/utils.o build/entity.o build/input.o build/menu.o build/options.o build/logger.o
inc = -I ../raylib-5.5_linux_amd64/include/
lib = -L ../raylib-5.5_linux_amd64/lib -l:libraylib.a -lm
lib_win = -L ../raylib-5.5_win64_mingw-w64/lib -lraylib -lm -lgdi32 -lwinmm

ciao: $(OBJ)
	$(CC) $(FLAGS) $(OBJ) $(lib) -o ciao

# # Compile fom windows in linux
# ciao.exe:
# 	x86_64-w64-mingw32-gcc src/*.c $(lib_win) -o ciao.exe

build/%.o: src/%.c src/%.h
	$(CC) $(FLAGS) $< $(inc) -c -o $@

clean:
	rm build/*.o ciao