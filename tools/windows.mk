# Native Windows CMD. All paths are relative to the repository root.
SHELL := cmd.exe
.SHELLFLAGS := /d /c
.DEFAULT_GOAL := windows
.DELETE_ON_ERROR:
WIN_GCC := mingw64/w64devkit/bin/gcc.exe
WIN_SDL := vendor/SDL2-win64
WIN_BUILD := build/cmd
WIN_FLAGS := -std=c99 -O2 -Isrc -Ivendor/lua -I$(WIN_BUILD) -I$(WIN_SDL)/SDL2
WIN_CORE := src/core.c src/dialogue.c $(wildcard vendor/lua/*.c)
WIN_DATA := assets/original/tome assets/original/offsets assets/original/titles assets/original/logo assets/MDA9.F14 game/rules.lua game/session.lua
WIN_DEPS := src/core.h $(wildcard vendor/lua/*.h) $(WIN_BUILD)/data.h tools/windows.mk

.PHONY: windows run all test clean
all: windows
windows: program.exe SDL2.dll
run: windows
	.\program.exe

WIN_URL := https://github.com/skeeto/w64devkit/releases/download/v1.23.0/w64devkit-1.23.0.zip
WIN_SHA := 5c7dce6762be3e0dba648a9317790444c0e2f1ef3e677315c115727d7a549539

$(WIN_GCC):
	@if not exist build\cmd mkdir build\cmd
	curl.exe -fL --retry 2 -o build\cmd\gcc.zip $(WIN_URL)
	powershell.exe -NoProfile -NonInteractive -Command "if ((Get-FileHash -Algorithm SHA256 -LiteralPath 'build/cmd/gcc.zip' -ErrorAction Stop).Hash -ne '$(WIN_SHA)') { throw 'Invalid compiler archive' }"
	tar.exe -xf build\cmd\gcc.zip -C mingw64
	@if not exist mingw64\w64devkit\bin\gcc.exe exit /b 1
	del build\cmd\gcc.zip

$(WIN_BUILD)/embed.exe: tools/embed.c | $(WIN_GCC)
	@if not exist build\cmd mkdir build\cmd
	$(subst /,\,$(WIN_GCC)) -std=c99 -O2 tools/embed.c -o $@

$(WIN_BUILD)/data.h: $(WIN_DATA) $(WIN_BUILD)/embed.exe
	build\cmd\embed.exe $(WIN_DATA) > $@

program.exe: $(WIN_CORE) src/audio.c src/desktop.c $(WIN_DEPS) $(WIN_SDL)/libSDL2.dll.a $(wildcard $(WIN_SDL)/SDL2/*.h) | $(WIN_GCC)
	$(subst /,\,$(WIN_GCC)) $(WIN_FLAGS) $(WIN_CORE) src/audio.c src/desktop.c $(WIN_SDL)/libSDL2.dll.a -lm -o $@

SDL2.dll: $(WIN_SDL)/SDL2.dll
	copy /Y vendor\SDL2-win64\SDL2.dll SDL2.dll

maze-tests.exe: $(WIN_CORE) tests/check.c $(WIN_DEPS) | $(WIN_GCC)
	$(subst /,\,$(WIN_GCC)) $(WIN_FLAGS) -DTESTS $(WIN_CORE) tests/check.c -lm -o $@

test: maze-tests.exe
	.\maze-tests.exe

clean:
	@if exist build\cmd rmdir /s /q build\cmd
	@if exist program.exe del program.exe
	@if exist SDL2.dll del SDL2.dll
	@if exist maze-tests.exe del maze-tests.exe
