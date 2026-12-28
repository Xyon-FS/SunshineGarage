#pragma once
// Visual hint only. The game event is still the sole delivery authority.
struct quote_hint { int neutral, choice; double started, until; };
static int quote_hint_tick(struct quote_hint *h, int choice, unsigned raw, double now){
    unsigned key=raw & 0xffffu;
    if(!choice || (key && key!=0x40u)){
        *h=(struct quote_hint){0};
        return 0;
    }
    if(choice!=h->choice)*h=(struct quote_hint){.choice=choice};
    if(h->until && (now>=h->until || now<h->started))h->until=0;
    if(!key){
        // Start grace on the first release sample only. Never extend on idle.
        if(!h->neutral && h->until && now+0.180<h->until)h->until=now+0.180;
        h->neutral=1;
    }else if(h->neutral){
        h->neutral=0;
        h->started=now;
        h->until=now+0.750; // Bound a stuck Cross or missing game event.
    }
    return h->until!=0;
}
