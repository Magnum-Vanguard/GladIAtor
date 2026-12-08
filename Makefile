# gladIAtor - Fase 1
#
# Linux:    make && ./gladiator
# Windows:  usar una consola MSYS2 / MinGW-w64 (gcc + make) y ejecutar:
#             make && ./gladiator.exe
#
#   make           compila
#   make run       compila y ejecuta
#   make debug     compila con AddressSanitizer + UBSan (solo Linux)
#   make clean     borra build/ y el ejecutable

CC      := gcc
CFLAGS  := -std=c17 -O2 -g -Wall -Wextra -Wpedantic -Wshadow
LDFLAGS :=
LDLIBS  :=
TARGET  := gladiator

ifeq ($(OS),Windows_NT)
  TARGET := $(TARGET).exe
  LDLIBS += -lwinmm
endif

SRC := src/main.c src/hex.c src/grid.c src/world.c src/rng.c src/metronome.c
OBJ := $(SRC:src/%.c=build/%.o)
DEP := $(OBJ:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

debug: CFLAGS  := -std=c17 -O0 -g -Wall -Wextra -Wpedantic -Wshadow -fsanitize=address,undefined
debug: LDFLAGS := -fsanitize=address,undefined
debug: clean $(TARGET)

clean:
	rm -rf build $(TARGET)

-include $(DEP)

.PHONY: all run debug clean
