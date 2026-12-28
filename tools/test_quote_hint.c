#include <assert.h>
#include <stdio.h>
#include "quote_preview.h"
int main(void){
    struct quote_hint h={0};
    assert(!quote_hint_tick(&h,257,64,1));
    assert(!quote_hint_tick(&h,257,0,2));
    assert(!quote_hint_tick(&h,257,32,3)); // Circle
    assert(!quote_hint_tick(&h,257,64,4));
    assert(!quote_hint_tick(&h,257,0,5));
    assert(quote_hint_tick(&h,257,64,6));
    assert(quote_hint_tick(&h,257,0,6.03));
    assert(quote_hint_tick(&h,257,0,6.13));
    assert(!quote_hint_tick(&h,257,0,6.22));
    assert(quote_hint_tick(&h,257,64,7));
    assert(quote_hint_tick(&h,257,64,7.15));
    assert(!quote_hint_tick(&h,257,64,7.76));
    assert(!quote_hint_tick(&h,257,64,8));
    assert(!quote_hint_tick(&h,257,0,9));
    assert(!quote_hint_tick(&h,3,64,10));
    assert(!quote_hint_tick(&h,3,0,11));
    assert(quote_hint_tick(&h,3,64,12));
    assert(!quote_hint_tick(&h,0,64,12.01));
    assert(!quote_hint_tick(&h,3,64,12.02));
    assert(!quote_hint_tick(&h,3,0,13));
    assert(quote_hint_tick(&h,3,64,13.01));
    assert(quote_hint_tick(&h,3,64,13.24));
    assert(quote_hint_tick(&h,3,0,13.25));
    assert(quote_hint_tick(&h,3,0,13.40));
    assert(!quote_hint_tick(&h,3,32,13.41));
    assert(!quote_hint_tick(&h,3,0,14));
    assert(quote_hint_tick(&h,3,64,14.01));
    assert(!quote_hint_tick(&h,257,64,14.02));
    puts("PASS quote visual hint, neutral, Circle, held Cross, timeout and change of owner");
}
