#ifndef MAZE_CORE_H
#define MAZE_CORE_H
#include <stdint.h>
#include "lua.h"
enum { W=720,H=350, RATE=22050, SAVE_CAP=1024 };
enum { UP=128, DOWN, LEFT, RIGHT };
enum { QUIET, CLICK, BOUNCE, BEEP, TITLE, FALL, SUCCESS };
typedef struct { uint8_t ch, attr; } Cell;
extern Cell cells[2000];
extern uint32_t pixels[W*H];
extern int16_t samples[RATE*4];
extern char scores[SAVE_CAP];
extern lua_State *vm;
extern int dirty;
int init(void);
void close_game(void);
int update(int ms,int key);
void draw(void);
int synth(int tone);
int direction(int dx,int dy);
int screen(void);
int stage(void);
#endif
