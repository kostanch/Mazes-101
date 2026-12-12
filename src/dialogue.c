#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "core.h"

static void put(int x,int y,int c) {
    if(x>=0 && x<80 && y>=0 && y<25) cells[80*y+x]=(Cell){(uint8_t)c,7};
}
static void line(int y,const char *fmt,...) {
    char text[100];
    va_list ap; va_start(ap,fmt);
    vsnprintf(text,sizeof text,fmt,ap);
    va_end(ap);
    int x=(80-(int)strlen(text))/2;
    for(int i=0;text[i];i++) put(x+i,y,text[i]);
}
static void frame(int left,int top,int right,int bottom) {
    for(int i=left+1;i<right;i++) {put(i,top,205);put(i,bottom,205);}
    for(int j=top+1;j<bottom;j++) {put(left,j,186);put(right,j,186);}
    put(left,top,201); put(right,top,187);
    put(left,bottom,200); put(right,bottom,188);
}
static int num(lua_State *L,int at,const char *s) {
    lua_getfield(L,at,s);
    int v=(int)lua_tointeger(L,-1);
    lua_pop(L,1); return v;
}
static const char *str(lua_State *L,int at,const char *s) {
    lua_getfield(L,at,s);
    const char *v=lua_tostring(L,-1);
    lua_pop(L,1); return v;
}
#define PAGE(k) (!strcmp(page,k))
void dialogue(lua_State *L,const char *page,int age) {
    int n=num(L,1,"n"),player=num(L,1,"player"),count=num(L,1,"count");
    int level=num(L,1,"level"),mode=num(L,1,"mode");
    const char *answer=str(L,1,"answer");
    if(PAGE("master")) {
        const int x[]={19,59,39,39,19,59},y[]={8,8,5,17,14,14};
        for(int i=0;i<6;i++) {
            int u=x[i],v=y[i];
            if(age<1700) {
                u=39+(u-39)*((age%850)/85)/9;
                v=11+(v-11)*((age%850)/85)/9;
            }
            put(u,v,'*'); put(u-1,v,196); put(u+1,v,196);
            put(u,v-1,179); put(u,v+1,179);
        }
        if(age>=1700) {
            line(9,"Few have unlocked the secrets");
            line(10,"of the One-Hundred and First");
            line(11,"Maze.  Now you are among them.");
            line(13,"Hail Maze Master!");
        }
        return;
    }
    if(PAGE("travel")) {
        line(11,"Hold tight!  You are being transported to Maze %d.",n);
        return;
    }
    if(PAGE("hall") || PAGE("hall_after")) {
        frame(23,6,56,17);
        if(n==101) line(8,"MAZE 101 HALL OF FAME");
        else line(8,"LEVEL %d HALL OF FAME",level);
        lua_getfield(L,1,"hall"); lua_rawgeti(L,-1,level);
        for(int i=1;i<=3;i++) {
            lua_rawgeti(L,-1,i);
            if(lua_istable(L,-1))
                line(10+i,"%3s  %9d Points",str(L,-1,"name"),num(L,-1,"score"));
            lua_pop(L,1);
        }
        line(19,"(Press Spacebar to continue play.)");
        return;
    }
    if(PAGE("summary") || PAGE("initials") || PAGE("result")) {
        lua_getfield(L,1,"results");
        if(PAGE("summary")) {
            int top=8-count/2;
            frame(25,top,52,top+count+6);
            line(top+1,"%s FOR MAZE %d",mode==1?"POINTS":"TIMES",n);
            for(int i=1;i<=count;i++) {
                lua_rawgeti(L,-1,i);
                int t=num(L,-1,"seconds");
                lua_getfield(L,-1,"won"); int won=lua_toboolean(L,-1);lua_pop(L,1);
                if(mode==1) line(top+2+i,"Player %d: %9d",i,num(L,-1,"score"));
                else if(won) line(top+2+i,"Player %d: %02d min %02d sec",i,t/60,t%60);
                else line(top+2+i,"Player %d: Did Not Finish",i);
                lua_pop(L,1);
            }
            line(top+4+count,"Press Spacebar when you");
            line(top+5+count,"want play to continue.");
            return;
        }
        lua_rawgeti(L,-1,player);
        int score=num(L,-1,"score"),t=num(L,-1,"seconds");
        lua_getfield(L,-1,"won");int won=lua_toboolean(L,-1);
        if(PAGE("result")) {
            for(int x=1;x<40;x++) put(x,23,32);
            frame(0,22,40,24);
            char s[44];
            if(mode==1) snprintf(s,sizeof s,"Player %d scores %d points.",player,score);
            else if(!won) snprintf(s,sizeof s,"Player %d did not finish.",player);
            else snprintf(s,sizeof s,"Time for Player %d is %02d min %02d sec.",player,t/60,t%60);
            for(int i=0;s[i];i++) put(i+2,23,s[i]);
            return;
        }
        int rank=num(L,1,"rank");
        frame(18,5,61,19);
        line(7,"You have just scored %d points.",score);
        line(9,"%s",rank==1?"This is the all-time high score":
             rank==2?"This is the second highest score":"This is the third highest score");
        if(level==11) line(10,"for Maze 101.");
        else line(10,"for Level %d.",level);
        line(13,"Please enter your initials");
        line(14,"for the Maze Archives.");
        line(16,"%s_",answer);
        return;
    }
    frame(19,6,60,16);
    int y=12;
    if(PAGE("players")) {
        line(9,"How many players this session?");
        line(10,"(Type a number from 1 to 8.)"); y=13;
    } else if(PAGE("speed")) {
        lua_getfield(L,1,"same"); int same=lua_toboolean(L,-1);
        if(count>1 && !same) {
            line(9,"Type a marker speed from 1 to 9");
            line(10,"for Player %d.",player);
        } else line(10,"Type a marker speed from 1 to 9.");
    } else if(PAGE("mode") || PAGE("options")) {
        int options=PAGE("options");
        line(7,"Do you want to:");
        line(9,options?"(1) Change Mazes?":"(1) Count points?");
        line(10,options?"(2) Change all game options?":"(2) Time runs?");
        line(11,options?"(3) Stop playing?":"(3) Keep no score?");
        line(13,"(Type 1, 2, or 3.)");y=15;
    } else if(PAGE("sound")) {
        line(9,"Do you want full sound effects?");line(10,"(Type y or n.)");
    } else if(PAGE("same")) {
        line(9,"Will %s players use the same",count==2?"both":"all");
        line(10,"marker speed?  (Type y or n.)");
    } else if(PAGE("change_players")) {
        line(9,"Do you want to change the number");line(10,"of players?  (Type y or n.)");
    } else if(PAGE("change_speed")) {
        line(9,"Do you want to change marker speed?");line(10,"(Type y or n.)");
    } else if(PAGE("change_mode")) {
        line(9,"Do you want to change the method of");line(10,"scoring?  (Type y or n.)");
    } else if(PAGE("change_maze")) {
        line(9,"The current Maze is %d.",n);line(10,"Do you want to change mazes?");
        line(11,"(Type y or n.)");y=13;
    } else if(PAGE("maze")) {
        lua_getfield(L,1,"run"); if(lua_istable(L,-1)) line(8,"The current maze is %d.",n);
        line(9,"What maze do you want to run?");
        line(11,"(Type a number from 1 to");
        line(12,"101, then press Enter.)");y=14;
    } else if(PAGE("bye")) {line(11,"Good-Bye");return;}
    int x=39;
    while(*answer) put(x++,y,*answer++);
    if(age%800<500) put(x,y,'_');
}
