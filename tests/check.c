#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "core.h"
#include "lauxlib.h"
static void key(int k) {update(0,k);draw();}
int main(void) {
    assert(init());
    draw();
    assert(cells[19*80+24].ch=='S');
    key(' '); update(3001,0);draw();
    key('1');key('1');key('3');key('n');key('1');key(13);
    update(1000,0); draw();
    assert(screen()==1 && stage()==1 && cells[1].ch==25);
    key(DOWN);
    assert(screen()==2 && cells[81].attr==42);
    key(RIGHT);
    assert(cells[82].attr==42);
    key(27); assert(screen()==2);
    close_game();
    assert(init());
    FILE *routes=fopen("tests/routes.txt","r");
    assert(routes);
    lua_newtable(vm);
    char route[2048];
    int i=0;
    while(fgets(route,sizeof route,routes)) {
        route[strcspn(route,"\r\n")]=0;
        lua_pushstring(vm,route);
        lua_rawseti(vm,-2,++i);
    }
    fclose(routes);
    lua_setglobal(vm,"Routes");
    if(luaL_dofile(vm,"tests/check.lua")) {
        fprintf(stderr,"%s\n",lua_tostring(vm,-1));return 1;
    }
    close_game();
    puts("C/Lua and MDA integration OK");
}
