#pragma once
#include <stdio.h>
#include <string.h>
#include <ctype.h>

struct capture { unsigned events, launches, actions, exited, moved, step, mismatch, prompt, cancel, confirmed;  char rows[7][48]; };

static int token(const char *s){
    if(!strcmp(s,"0") || !strcmp(s,"L1") || !strcmp(s,"R1") ||
       !strcmp(s,"SELECT_WIDGET") || !strcmp(s,"LaunchFocusedApp"))return 1;
    return strlen(s)==8 && strspn(s,"0123456789abcdefABCDEF")==8;
}
static void consume(struct capture *c,const char *line){
    const char *ev=strstr(line," ev .");
    char kind[24],a[24],b[24],tail[8];
    if(!ev || sscanf(ev," ev .%*3[0-9] [%23s %23s %23[^]]] %6s",kind,a,b,tail)!=4 ||
       strcmp(tail,"focus=") || !token(a) || !token(b))return;
    c->events++;
    if(!strcmp(kind,"select") && (!strcmp(a,"LaunchFocusedApp") || !strcmp(b,"LaunchFocusedApp"))){
        c->launches++;
        return;
    }
    if(!c->launches){
        if(!strcmp(kind,"focus"))snprintf(c->rows[0],48,"%.16s / %.16s",a,b);
        return;
    }
    if(c->launches!=1 || strncmp(c->rows[0],"1a7e17bc /",10))return;
    if(strcmp(kind,"focus") && strcmp(kind,"select"))return;
    if(c->exited)return;
    unsigned id,index;
    if(sscanf(a,"%x",&id)!=1 || sscanf(b,"%x",&index)!=1){c->mismatch=1;return;}
    if(!strcmp(kind,"focus")){
        if(c->step<2 && ((id==0xe3a2a35fu && index) ||
           (id>=1000 && id<1032 && (id!=1000 || index)) ||
           (id==0x5d4f4139u && index)))c->moved=1;
        if(c->step==4 && id==0x0fadbbe9u && !index)c->prompt=1;
        if(c->step==4 && c->prompt && id==0xdc1c69ddu && index==1)c->cancel=1;
        return;
    }
    // Passive recognition only. Never dispatch any menu command.
    static const unsigned expected[][2]={
        {0x5d4f4139u,0},{0xe3a2a35fu,0},{0xa12ff3a2u,3},
        {0x3526ed1cu,2},{0xdc1c69ddu,1},{0x728e4b44u,1}
    };
    if(c->step==4 && c->prompt && id==0x0fadbbe9u && index==0){
        c->confirmed=1;c->step++;return;
    }
    if(id==0x728e4b44u)c->exited=1;
    if(c->step>=sizeof expected/sizeof expected[0] ||
       expected[c->step][0]!=id || expected[c->step][1]!=index ||
       (c->step==4 && !c->cancel))c->mismatch=1;
    else c->step++;
}
