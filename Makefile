CFLAGS=-std=c17 -Wall -Wextra -Werror
INCLUDES=-IC:/Users/Lucas/Downloads/sdldev/SDL3-devel-3.2.22-mingw/SDL3-3.2.22/x86_64-w64-mingw32/include
LDFLAGS=-LC:/Users/Lucas/Downloads/sdldev/SDL3-devel-3.2.22-mingw/SDL3-3.2.22/x86_64-w64-mingw32/lib
LIBS=-lmingw32 -lSDL3

all:
	gcc chip8.c -o chip8 $(CFLAGS) $(INCLUDES) $(LDFLAGS) $(LIBS)
