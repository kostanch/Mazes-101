ifeq ($(OS),Windows_NT)
include tools/windows.mk
else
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

GRAPHICS = $(CORE) src/audio.c
DESKTOP = $(GRAPHICS) src/desktop.c
SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS ?= $(shell $(SDL_CONFIG) --libs)
$(BUILD)/mazes: $(DESKTOP) $(DEPS)
	$(CC) $(FLAGS) -Wall -Wextra $(SDL_CFLAGS) $(DESKTOP) $(BUILD)/lua.a $(SDL_LIBS) -lm -o $@
run: $(BUILD)/mazes
	./$(BUILD)/mazes

windows:
	$(MAKE) BUILD=build/win CC="$(WINCC)" AR="$(ZIG) ar" build/win/mazes.exe build/win/test.exe
$(BUILD)/mazes.exe: $(DESKTOP) $(DEPS)
	$(CC) $(FLAGS) -I"$(SDL_WIN)/include/SDL2" $(DESKTOP) $(BUILD)/lua.a "$(SDL_WIN)/lib/libSDL2.dll.a" -s -o $@
	cp "$(SDL_WIN)/bin/SDL2.dll" $(@D)/
$(BUILD)/test.exe: $(CHECK) $(CORE) $(DEPS)
	$(CC) $(FLAGS) $(CORE) $(CHECK) $(BUILD)/lua.a -s -o $@

terminal: $(BUILD)/terminal
$(BUILD)/terminal: src/terminal.c $(CORE) $(DEPS)
	$(CC) $(FLAGS) -Wall -Wextra $(CORE) $< $(BUILD)/lua.a -lm -o $@

web:
	$(MAKE) BUILD=build/web CC="$(WEBCC)" CONFIG=web/config.h AR="$(ZIG) ar" build/web/Mazes.html
EXPORTS = init update frame synth pcm stage screen marker storage needs_save direction
$(BUILD)/game.wasm: web/api.c $(GRAPHICS) $(DEPS) web/config.h
	$(CC) $(FLAGS) -s -mexec-model=reactor $(foreach fn,$(EXPORTS),-Wl,--export=$(fn)) $(GRAPHICS) $< $(BUILD)/lua.a -o $@
$(BUILD)/Mazes.html: $(BUILD)/game.wasm web/index.html tools/pack.py vendor/lua/lua.h
	$(PYTHON) tools/pack.py $@ $< web/index.html vendor/lua/lua.h

.PHONY: unix macos
unix macos: all
endif
