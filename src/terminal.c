/* POSIX host. ANSI output, noncanonical input, no dependence on SDL. */
#define _POSIX_C_SOURCE 200809L
#include <termios.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <poll.h>
#include <ctype.h>
#include "core.h"

static struct termios original;
static volatile sig_atomic_t stopped;
static void quit(int sig) {(void)sig;stopped=1;}
static long long millis(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (long long)t.tv_sec*1000+t.tv_nsec/1000000;
}
static const char *glyph(int c) {
    switch(c) {
        case 178:return "▓";case 220:return "▄";case 25:return "↓";
        case 201:return "╔";case 187:return "╗";case 200:return "╚";
        case 188:return "╝";case 205:return "═";case 186:return "║";
        case 254:return "■";case 249:return "·";case 179:return "│";case 196:return "─";case 15:return "☼";
        default:return " ";
    }
}
static void display(void) {
    draw();
    int last=0;
    for(int i=0;i<2000;i++) {
        if(i%80==0) printf("\033[%d;1H",i/80+1);
        int a=cells[i].attr,c=cells[i].ch;
        int color=(!(a&127))?30:a==240?7:a==42?47:((a&8)||a==64)?92:32;
        if(color!=last) {printf("\033[0;%dm",color);last=color;}
        if(c>=32 && c<127) putchar(c);else fputs(glyph(c),stdout);
    }
    fflush(stdout);
}
static int readkey(void) {
    unsigned char c;
    if(read(0,&c,1)!=1) return 0;
    if(c==27) {
        struct pollfd fd={0,POLLIN,0};
        if(poll(&fd,1,20)>0 && read(0,&c,1)==1 && (c=='[' || c=='O') &&
           poll(&fd,1,20)>0 && read(0,&c,1)==1) {
            switch(c) {
                case 'A':return UP;case 'B':return DOWN;
                case 'C':return RIGHT;case 'D':return LEFT;
            }
        }
        return 27;
    }
    return c==127?8:c==10?13:tolower(c);
}
int main(void) {
    if(tcgetattr(0,&original)) return 1;
    FILE *f=fopen("dossier.txt","rb");
    if(f) {scores[fread(scores,1,SAVE_CAP-1,f)]=0;fclose(f);}
    if(!init()) return 1;
    struct termios raw=original;
    raw.c_lflag&=~(ECHO|ICANON);raw.c_cc[VMIN]=0;raw.c_cc[VTIME]=0;
    signal(SIGINT,quit);signal(SIGTERM,quit);signal(SIGHUP,quit);
    if(tcsetattr(0,TCSANOW,&raw)) return 1;
    printf("\033[?1049h\033[?25l\033[?7l\033[2J");
    struct pollfd fd={0,POLLIN,0};
    long long last=millis();
    while(!stopped) {
        int key=poll(&fd,1,40)>0?readkey():0;
        if(fd.revents&(POLLHUP|POLLERR)) break;
        long long now=millis();
        int effect=update((int)(now-last),key);last=now;
        if(effect>=BOUNCE) putchar(7);
        if(dirty) {
            f=fopen("dossier.txt","wb");
            if(f) { fputs(scores,f);fclose(f);dirty=0; }
        }
        display();
        if(screen()==3) {sleep(1);break;}
    }
    printf("\033[0m\033[?25h\033[?7h\033[?1049l");
    tcsetattr(0,TCSANOW,&original);
    close_game();return 0;
}
