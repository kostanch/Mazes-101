#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "core.h"

static int keyboard(SDL_Scancode code) {
    if(code>=SDL_SCANCODE_A && code<=SDL_SCANCODE_Z) return 'a'+code-SDL_SCANCODE_A;
    if(code>=SDL_SCANCODE_1 && code<=SDL_SCANCODE_9) return '1'+code-SDL_SCANCODE_1;
    if(code>=SDL_SCANCODE_KP_1 && code<=SDL_SCANCODE_KP_9 && !screen())
        return '1'+code-SDL_SCANCODE_KP_1;
    switch(code) {
        case SDL_SCANCODE_LEFT:case SDL_SCANCODE_KP_4:return LEFT;
        case SDL_SCANCODE_RIGHT:case SDL_SCANCODE_KP_6:return RIGHT;
        case SDL_SCANCODE_UP:case SDL_SCANCODE_KP_8:return UP;
        case SDL_SCANCODE_DOWN:case SDL_SCANCODE_KP_2:return DOWN;
        case SDL_SCANCODE_0:case SDL_SCANCODE_KP_0:return '0';
        case SDL_SCANCODE_SPACE:return ' ';
        case SDL_SCANCODE_RETURN:case SDL_SCANCODE_KP_ENTER:return 13;
        case SDL_SCANCODE_ESCAPE:return 27;
        case SDL_SCANCODE_BACKSPACE:return 8;
        default:return 0;
    }
}
static SDL_AudioDeviceID device;
static char path[2048];
static void pump(int dt,int key) {
    int effect=update(dt,key);
    if(device && effect) {
        SDL_ClearQueuedAudio(device);
        int n=synth(effect);
        SDL_QueueAudio(device,samples,n*sizeof *samples);
    }
    if(dirty && path[0]) {
        FILE *out=fopen(path,"wb");
        if(out) {
            int ok=fputs(scores,out)>=0;
            if(fclose(out)==0 && ok) dirty=0;
        }
    }
}

int main(int argc,char **argv) {
    int smoke=argc>1 && !strcmp(argv[1],"--smoke");
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"1");
    if(SDL_Init(SDL_INIT_VIDEO)!=0) {fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    char *dir=smoke?NULL:SDL_GetPrefPath("Monochrome","Mazes101");
    if(dir) {
        snprintf(path,sizeof path,"%sdossier.txt",dir);
        SDL_free(dir);
        FILE *in=fopen(path,"rb");
        if(in) {scores[fread(scores,1,SAVE_CAP-1,in)]=0;fclose(in);}
    }
    if(!init()) return 1;
    SDL_Window *window=SDL_CreateWindow("One Hundred and One Monochrome Mazes",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1080,788,SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer=window?SDL_CreateRenderer(window,-1,0):NULL;
    SDL_Texture *texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,W,H):NULL;
    if(!texture || SDL_RenderSetLogicalSize(renderer,W,525)!=0) {
        fprintf(stderr,"%s\n",SDL_GetError());return 1;
    }
    SDL_AudioSpec want={0};
    want.freq=RATE;want.channels=1;want.format=AUDIO_S16SYS;want.samples=512;
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)==0)
        device=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
    if(device) SDL_PauseAudioDevice(device,0);
    int running=1,pressed=0,x=0,y=0,frames=0,error=0,bye=0;
    Uint32 last=SDL_GetTicks();
    while(running) {
        Uint32 now=SDL_GetTicks(),dt=now-last;last=now;
        pump(dt>500?500:(int)dt,0);
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            int key=0;
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_KEYDOWN && !e.key.repeat) key=keyboard(e.key.keysym.scancode);
            if(e.type==SDL_MOUSEBUTTONDOWN && e.button.button==SDL_BUTTON_LEFT) {
                pressed=1;x=e.button.x;y=e.button.y;
            }
            if(e.type==SDL_MOUSEBUTTONUP && pressed) {
                pressed=0;key=direction(e.button.x-x,e.button.y-y);
                if(!key) key=screen()==1?DOWN:' ';
            }
            if(key) pump(0,key);
        }
        draw();
        if(SDL_UpdateTexture(texture,NULL,pixels,W*4) || SDL_RenderClear(renderer)
            || SDL_RenderCopy(renderer,texture,NULL,NULL)) {
            fprintf(stderr,"%s\n",SDL_GetError());error=1;break;
        }
        SDL_RenderPresent(renderer);
        if(screen()==3 && (bye+=(int)dt)>1200) running=0;
        if(smoke && ++frames==4) running=0;
        SDL_Delay(16);
    }
    if(device) SDL_CloseAudioDevice(device);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
    SDL_Quit();close_game();
    return error;
}
