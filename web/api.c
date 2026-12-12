#include "core.h"
uint32_t *frame(void) {
    draw();
    for(int i=0;i<W*H;i++) {
        uint32_t v=pixels[i];
        pixels[i]=(v&0xff00ff00u)|((v&255u)<<16)|((v>>16)&255u);
    }
    return pixels;
}
int16_t *pcm(void) {return samples;}
char *storage(void) {return scores;}
int needs_save(void) {int changed=dirty;dirty=0;return changed;}
int marker(void) {
    lua_getglobal(vm,"Session");
    lua_getfield(vm,-1,"run");
    int result=0;
    if(lua_istable(vm,-1)) {
        lua_getfield(vm,-1,"pos");
        result=(int)lua_tointeger(vm,-1);
        lua_pop(vm,1);
    }
    lua_pop(vm,2);
    return result;
}
