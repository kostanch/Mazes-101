BUILD ?= build
CC ?= cc
ZIG ?= zig
PYTHON ?= python3
SDL_CONFIG ?= sdl2-config
CFLAGS ?= -O2
FLAGS = -std=c99 -Ivendor/lua -Isrc -I$(BUILD) $(CFLAGS)
LUA = $(wildcard vendor/lua/*.c)
LIB = $(patsubst vendor/lua/%.c,$(BUILD)/lua/%.o,$(LUA))
WINCC = $(ZIG) cc -target x86-windows-gnu
WEBCC = $(ZIG) cc -target wasm32-wasi -mexception-handling -include web/config.h

.PHONY: all clean run test windows web terminal
all: $(BUILD)/mazes
$(BUILD)/lua/%.o: vendor/lua/%.c $(wildcard vendor/lua/*.h) $(CONFIG)
	@mkdir -p $(@D)
	@$(CC) $(FLAGS) -c $< -o $@
$(BUILD)/lua.a: $(LIB)
	@$(AR) rcs $@ $^
clean:
	rm -rf $(BUILD)

DATA = assets/original/tome assets/original/offsets assets/original/titles assets/original/logo assets/MDA9.F14
$(BUILD)/data.h: tools/embed.py $(DATA) game/rules.lua game/session.lua
	@mkdir -p $(@D)
	$(PYTHON) $< $@ $(DATA) game/rules.lua game/session.lua

CORE = src/core.c src/dialogue.c
DEPS = $(BUILD)/data.h src/core.h $(BUILD)/lua.a
CHECK = tests/check.c
$(BUILD)/test: $(CHECK) $(CORE) $(DEPS)
	$(CC) $(FLAGS) -Wall -Wextra -DTESTS $(CORE) $(CHECK) $(BUILD)/lua.a -lm -o $@
test: $(BUILD)/test
	./$(BUILD)/test
