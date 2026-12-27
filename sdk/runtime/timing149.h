#pragma once
/* Only classify received events. Do not send input or call the service. */
struct timing149 {
    unsigned local, before, focused, detail, returned, cards;
    int launched, saw_row, in_detail, came_back;
};
static struct timing149 trial149;
static void observe149(const uint32_t *event) {
    unsigned type=event[1], key=event[2], arg=event[3];
    if(type==0x984750e7u && trial149.launched && !trial149.in_detail && key<256 && arg<256)
        trial149.saw_row=1;
    if(type!=0xb841988cu) return;
    switch(key) {
        case 0x68446196u: trial149=(struct timing149){0}; break;
        case 0x2de38b54u: trial149.local++; break;
        case 0xe15de0a1u: trial149.launched=1; break;
        case 0xc8d5fc53u:
            if(trial149.in_detail) trial149.detail++;
            else if(trial149.came_back) trial149.returned++;
            else if(trial149.saw_row) trial149.focused++;
            else trial149.before++;
            break;
        case 0x2550b557u: trial149.cards++; trial149.in_detail=1; break;
        case 0x728e4b44u:
            if(arg==3 && trial149.in_detail) {
                trial149.in_detail=0;
                trial149.came_back=1;
            }
            break;
    }
}
