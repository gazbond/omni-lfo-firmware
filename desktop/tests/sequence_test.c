/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "omni_sequence.h"
static void advance(uint32_t samples) { while(samples) { uint32_t n=samples<32 ? samples : 32; os_tick(n,44100); samples-=n; } }
int main(void)
{
    uint8_t notes[6];
    os_step_t chord={0,1,3,OS_PLAY,0,0,0,OS_ARP_ADAPT};
    const uint8_t major[]={48,52,55},minor[]={48,51,55},inverted[]={51,55,60};
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,major,3));
    chord.borrow=1; assert(os_resolve(&chord,notes)==3 && !memcmp(notes,minor,3));
    chord.inversion=1; assert(os_resolve(&chord,notes)==3 && !memcmp(notes,inverted,3));
    chord.root_shift=12; assert(os_resolve(&chord,notes)==3 && notes[0]==63);
    chord.notes=6; chord.inversion=5; assert(os_resolve(&chord,notes)==6);
    for(int i=1;i<6;i++) assert(notes[i]>notes[i-1]);
    os_init(); for(int i=0;i<16;i++) os_steps[i].beats=1;
    os_request=1; advance(22112); assert(os_running && os_playhead==1 && os_note_count==3);
    os_set_length(1); assert(os_length==1); os_tick(0,44100);
    assert(os_playhead==0 && os_phase==0);
    os_set_length(4); advance(32); uint64_t phase=os_phase;
    os_set_length(2); os_tick(0,44100); assert(os_phase==phase && os_playhead==0);
    os_request=2; os_tick(0,44100); assert(!os_note_count && !os_running);
    os_set_length(3); os_steps[0]=chord; os_steps[0].inversion=0;
    os_steps[1].mode=OS_TIE; os_steps[2].mode=OS_REST;
    os_request=1; advance(32); assert(os_note_count==6);
    advance(22080); assert(os_playhead==1 && os_note_count==6);
    advance(22080); assert(os_playhead==2 && !os_note_count);
    os_steps[0].mode=OS_TIE; os_request=1; os_tick(0,44100); assert(!os_note_count);
    os_bpm=137; os_set_length(16);
    for(int i=0;i<16;i++) os_steps[i]=(os_step_t){0,1,3,OS_PLAY,0,0,0,OS_ARP_ADAPT};
    os_request=1; advance(44100*60); os_tick(0,44100);
    assert(os_playhead==137%16 && !os_phase);
    puts("silent harmony: resolver, borrow/inversion, length, HOLD/REST and sample clock OK");
}
