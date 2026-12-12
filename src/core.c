#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
#include "lauxlib.h"
#include "lualib.h"
#include "data.h"

lua_State *vm;
char scores[SAVE_CAP];
int dirty;
Cell cells[2000];
uint32_t pixels[W*H];
extern void dialogue(lua_State *L,const char *name,int age);

static int failed(void) {
    fprintf(stderr,"Lua: %s\n",lua_tostring(vm,-1));
    lua_settop(vm,0);
    return 0;
}
int init(void) {
    vm=luaL_newstate();
    if(!vm) return 0;
    luaL_requiref(vm,"_G",luaopen_base,1);
    luaL_requiref(vm,"string",luaopen_string,1);
    luaL_requiref(vm,"table",luaopen_table,1);
    lua_settop(vm,0);
    if(luaL_loadbuffer(vm,(const char*)rules,sizeof rules,"rules")) return failed();
    lua_pushlstring(vm,(const char*)tome,sizeof tome);
    lua_pushlstring(vm,(const char*)offsets,sizeof offsets);
    if(lua_pcall(vm,2,1,0)) return failed();
    lua_setglobal(vm,"Rules");
    if(luaL_loadbuffer(vm,(const char*)session,sizeof session,"session")) return failed();
    lua_getglobal(vm,"Rules");
    if(lua_pcall(vm,1,1,0)) return failed();
    lua_setglobal(vm,"Session");
    lua_getglobal(vm,"load_scores");
    scores[SAVE_CAP-1]=0;
    lua_pushstring(vm,scores);
    if(lua_pcall(vm,1,0,0)) return failed();
    dirty=0;
    return 1;
}
void close_game(void) {
    if(vm) lua_close(vm);
    vm=NULL;
}
static const char *key_name(int k,char s[2]) {
    switch(k) {
        case UP:return "up"; case DOWN:return "down";
        case LEFT:return "left"; case RIGHT:return "right";
        case 27:return "esc"; case 8:return "back";
        case 13:return "enter"; case ' ':return "space";
        default: s[0]=(k>=33 && k<=126)?(char)k:0; return s;
    }
}
int update(int ms,int key) {
    static const char *sounds[]={"","step","bounce","error","title","lost","won"};
    char buf[2]={0};
    lua_getglobal(vm,"update");
    lua_pushinteger(vm,ms);
    lua_pushstring(vm,key_name(key,buf));
    if(lua_pcall(vm,2,2,0)) return failed();
    const char *name=lua_tostring(vm,-2);
    int tone=0;
    for(int i=1;i<=SUCCESS;i++) if(!strcmp(name,sounds[i])) tone=i;
    int changed=lua_toboolean(vm,-1);
    lua_pop(vm,2);
    if(changed) {
        lua_getglobal(vm,"save_scores");
        if(lua_pcall(vm,0,1,0)) return failed();
        snprintf(scores,sizeof scores,"%s",lua_tostring(vm,-1));
        lua_pop(vm,1);
        dirty=1;
    }
    return tone;
}
int direction(int x,int y) {
    if(abs(x)<6 && abs(y)<6) return 0;
    if(abs(x)>abs(y)) return x<0?LEFT:RIGHT;
    return y<0?UP:DOWN;
}
static int number(int table,const char *key) {
    lua_getfield(vm,table,key);
    int n=(int)lua_tointeger(vm,-1);
    lua_pop(vm,1);
    return n;
}
int stage(void) {
    lua_getglobal(vm,"Session");
    int n=number(-1,"n");
    lua_pop(vm,1);
    return n;
}
int screen(void) {
    lua_getglobal(vm,"Session");
    lua_getfield(vm,-1,"screen");
    const char *s=lua_tostring(vm,-1);
    int mode=!strcmp(s,"running")?2:!strcmp(s,"ready")?1:!strcmp(s,"bye")?3:0;
    lua_pop(vm,2);
    return mode;
}
static void maze(int age,const char *page) {
    lua_getfield(vm,1,"run");
    int pos=number(-1,"pos")-1;
    lua_getfield(vm,-1,"map");
    for(int i=0;i<2000;i++) {
        lua_rawgeti(vm,-1,i+1);
        cells[i]=(Cell){178,(uint8_t)lua_tointeger(vm,-1)};
        lua_pop(vm,1);
    }
    if(!strcmp(page,"ready")) cells[1]=(Cell){25,240};
    else if(!strcmp(page,"won")) cells[1998]=(Cell){15,138};
    else if(!strcmp(page,"lost")) {
        if(age<620) cells[pos]=(Cell){age<210?178:age<420?254:249,24};
    } else if(!strcmp(page,"running")) cells[pos].attr=42;
    lua_pop(vm,2);
}
static void compose(void) {
    lua_getglobal(vm,"Session");
    lua_getfield(vm,1,"screen");
    const char *name=lua_tostring(vm,2);
    int age=number(1,"age");
    for(int i=0;i<2000;i++) cells[i]=(Cell){32,7};
    if(!strcmp(name,"logo")) {
        for(int i=0;i<2000;i++) cells[i]=(Cell){logo[i*2],logo[i*2+1]};
        const char *line="Serial Number 0646556432";
        for(int i=0;line[i];i++) cells[19*80+24+i]=(Cell){line[i],7};
    } else if(!strcmp(name,"title")) {
        int count=age<1560?age*446/1560:446;
        for(int i=0;i<count*2;i++) {
            int offset=titles[i*2]+256*titles[i*2+1];
            if(offset&1) cells[offset/2].attr=42;
            else cells[offset/2].ch=178;
        }
    } else if(!strcmp(name,"ready") || !strcmp(name,"running") ||
              !strcmp(name,"lost") || !strcmp(name,"won")) maze(age,name);
    else {
        if(!strcmp(name,"result")) maze(age,"result");
        dialogue(vm,name,age);
    }
    lua_settop(vm,0);
}
static unsigned blink;
void draw(void) {
    compose();
    lua_getglobal(vm,"Session");
    blink=(number(1,"age")/320)%2;
    lua_pop(vm,1);
    for(int i=0;i<2000;i++) {
        int attr=cells[i].attr,ch=cells[i].ch;
        int reverse=(attr&112)==112;
        uint32_t fg=(attr&8)?0xff64ff83:0xff19ae48, bg=0xff000000;
        if(attr==64) fg=0xff64ff83;
        if(attr==42) { fg=0xff94ffae; bg=0xff4ce970; }
        if(reverse) {bg=0xff38e962;fg=0xff000000;}
        if((attr&128) && blink) fg=bg;
        if(!(attr&127)) fg=bg;
        for(int j=0;j<14;j++) {
            uint8_t row=MDA9[ch*14+j];
            uint32_t *p=pixels+((i/80)*14+j)*W+(i%80)*9;
            for(int x=0;x<8;x++) p[x]=(row&(128>>x))?fg:bg;
            p[8]=(ch>=192 && ch<=223 && (row&1))?fg:bg;
        }
    }
}
