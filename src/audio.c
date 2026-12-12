#include "core.h"
#include "data.h"
int16_t samples[RATE*4];
static int length;
static void tone(int hz,int ms) {
    for(int i=0;i<ms*RATE/1000 && length<4*RATE;i++) {
        samples[length++]=hz?((i*hz*2/RATE)&1 ? 2300:-2300):0;
    }
}
int synth(int sound) {
    length=0;
    switch(sound) {
        case CLICK: tone(800,6);break;
        case BOUNCE: tone(800,90);break;
        case BEEP: tone(800,160);break;
        case TITLE:
            for(int i=1800;i<1880;i+=2) tone(titles[i]+titles[i+1]*256,25);
            for(int i=0;i<44;i++) tone(200+i*35,12);
            break;
        case FALL:
            for(int i=400;i>=250;i-=3) tone(i,11);
            tone(100,190);break;
        case SUCCESS:
            for(int i=0;i<3;i++) {
                for(int j=0;j<3;j++) tone(69<<i,78);
                tone(87<<i,110);
            }
            tone(698,380);break;
    }
    return length;
}
