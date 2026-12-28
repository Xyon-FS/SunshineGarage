#pragma once
struct order64 {unsigned pitch; const char *bits;};
// Candidate order of low address bits. Rank by continuity across block edges.
static const struct order64 orders[]={
    {134,NULL},{136,NULL},{144,NULL},{160,NULL},
    {160,"xxyyxxyyx"},{160,"xyyxxyxyx"},{160,"xyxyxyxyx"},
    {144,"yyxxyxyx"},{144,"xxyyxyxy"},{144,"xyxyxyxy"},
    {136,"xxyyxy"},{136,"xyyxxy"},{136,"xyxyxy"},
    {160,"xxyyyxxyx"},{160,"xyyxyxxyx"},{160,"xxyyxyxyx"},
    {160,"yyxxyxyxx"},{160,"xyyxxyyxx"},{160,"xyyxyxyxx"}
};
static unsigned offset64(unsigned x,unsigned y,unsigned mode){
    const struct order64 *o=orders+mode;
    if(!o->bits)return y*o->pitch+x;
    unsigned nx=0,ny=0,v=0;
    for(int i=0;o->bits[i];i++){
        unsigned bit=o->bits[i]=='x'?x>>nx++:y>>ny++;
        v|=(bit&1)<<i;
    }
    return ((y>>ny)*o->pitch<<ny)+((x>>nx)<<(nx+ny))+v;
}
