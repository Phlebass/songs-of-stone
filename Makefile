CC = gcc
CFLAGS = -Wall
SRCS = $(wildcard src/*c src/*/*.c)
OBJS = $(patsubst src/%.c, build/%.o, $(SRCS))

# CHANGE THIS TO THE RAYLIB PATH
lib = -L ../raylib-5.5_linux_amd64/lib -l:libraylib.a -lm
lib_win = -L ../raylib-5.5_win64_mingw-w64/lib -lraylib -lm -lgdi32 -lwinmm

game: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(lib) -o game

# # Compile fom windows in linux
# ciao.exe:
# 	x86_64-w64-mingw32-gcc src/*.c src/*/*.c $(lib_win) -o ciao.exe

build/%.o: src/%.c 
	$(CC) $(CFLAGS) $< -c -o $@

clean:
	rm build/*.o build/*/*.o game