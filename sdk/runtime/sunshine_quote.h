#pragma once
#include <stdint.h>

enum { MANUAL_GARAGE=32, MANUAL_ACTIVE=529, MANUAL_IMPOUND=545 };
static inline int sunshine_quote_loading(int slot,int routePreview){
    return slot==159 || (slot==0 && routePreview);
}
// Only the presentation copy is reduced to these two visible UI states.
static inline unsigned sunshine_badge(unsigned route){
    if(route==1 || route==3 || route==MANUAL_ACTIVE)return 1;
    if(route==2 || (route>=530 && route<=MANUAL_IMPOUND))return 2;
    return 0;
}
static inline int manual_quote(int choice){
    return choice==MANUAL_GARAGE || choice==MANUAL_ACTIVE || choice==MANUAL_IMPOUND;
}

// Use the same comparison key as native focus events, including ASCII case folding.
static inline uint32_t sunshine_name_key(const char *s){
    uint32_t h=0;
    for(;*s;s++){
        uint8_t c=(uint8_t)*s;
        if(c>='A' && c<='Z')c+=32;
        h+=c; h+=h<<10; h^=h>>6;
    }
    h+=h<<3; h^=h>>11; h+=h<<15;
    return h;
}
