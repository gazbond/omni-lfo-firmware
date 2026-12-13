/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "omni_notes.h"
int main(void)
{
    os_init(); os_steps[0]=(os_step_t){0,1,3,OS_PLAY,0,0,0,OS_ARP_ADAPT,0};
    os_request=1; os_tick(0,44100);
    on_low=48; on_high=55;
    on_length=5; on_pool_update();
    const uint8_t expected[]={48,52,55,48,52};
    for(int i=0;i<10;i++) assert(on_pitch(i%on_length)==expected[i%5]);
    on_high=60; on_low=52;
    os_steps[0].inversion=1; os_request=1; os_tick(0,44100); on_pool_update();
    assert(on_pitch(0)==52 && on_pitch(2)==60);
    on_low=51;
    os_steps[0].borrow=1; os_request=1; os_tick(0,44100); on_pool_update();
    assert(on_pitch(0)==51);
    on_high=84; on_pool_update();
    for(int i=1;i<on_count;i++) assert(on_pool[i]>on_pool[i-1]);
    on_high=60; on_pool_update(); on_order=1;
    assert(on_pitch(0)==60 && on_pitch(2)==51);
    on_order=2; assert(on_pitch(0)==51 && on_pitch(1)==55 && on_pitch(2)==60 && on_pitch(3)==55 && on_pitch(4)==51);
    on_low=on_high=60; on_pool_update(); assert(on_count==1 && on_pitch(0)==60);
    on_low=61; on_high=62; on_pool_update(); assert(!on_count && on_pitch(0)==128);
    on_low=0; on_high=127; on_pool_update();
    for(int i=0;i<on_count;i++) assert(on_pool[i]<128);
    os_steps[0].mode=OS_REST; os_request=1; os_tick(0,44100); on_pool_update();
    assert(!on_count && on_pitch(0)==128);
    puts("note pool: pattern length, inversion, borrow, ordering, note limits and REST OK");
}
