/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "omni_harp.h"
static uint8_t active=128;
static int starts, ends;
static void emit(uint8_t on,uint8_t note)
{
    if(on) {
        assert(active==128 && note>=oh_low && note<=oh_high);
        assert(oh_mask&(1u<<(note%12)));
        active=note; starts++;
    } else { assert(active==note); active=128; ends++; }
}
int main(void)
{
    // Run the real timeline stop path before testing harp-only source snapshots.
    os_request=2; os_tick(0,44100,emit);
    oh_mode=0;
    os_running=1; os_note_count=3;
    os_notes[0]=48; os_notes[1]=52; os_notes[2]=55;
    oh_tick(32,44100,emit);
    assert(starts==1 && active==48 && oh_count==7);
    for(int shape=0;shape<4;shape++) {
        oh_controls[3]=shape;
        for(int i=0;i<6000;i++) oh_tick(32,44100,emit);
    }
    assert(starts>30);
    // A new harmony releases the old pitch and rebuilds its note pool.
    os_notes[0]=50; os_notes[1]=53; os_notes[2]=57;
    oh_tick(32,44100,emit);
    assert(oh_mask==((1<<2)|(1<<5)|(1<<9)));
    os_note_count=0; oh_tick(32,44100,emit);
    assert(active==128 && oh_count==0);
    os_notes[0]=60; os_note_count=1; oh_low=oh_high=60;
    oh_tick(32,44100,emit); int before=starts;
    for(int i=0;i<3000;i++) oh_tick(32,44100,emit);
    assert(starts==before && active==128); // no repeated CROSS at one pitch
    os_running=0; oh_tick(32,44100,emit); assert(starts==ends);
    // Full-depth triangle reaches both ends; zero depth holds the center.
    oh_controls[3]=0; assert(oh_lfo(0)==-32768 && oh_lfo(32768)>32760);
    // Timed glissando visits every pitch; bisbigliando alternates boundaries.
    oh_low=48; oh_high=72; os_note_count=3;
    os_notes[0]=48; os_notes[1]=52; os_notes[2]=55;
    os_running=1; oh_mode=1; oh_fill=0; oh_rate_ms=20;
    oh_controls[3]=2;
    oh_tick(0,44100,emit); assert(active==48);
    for(int j=1;j<=6;j++) { oh_tick(882,44100,emit); assert(active==oh_pool[j]); }
    // Fill one four-beat traversal in two seconds at 120 BPM.
    os_running=0; oh_tick(0,44100,emit); os_running=1;
    oh_fill=1; oh_controls[2]=3;
    oh_velocity_low=30; oh_velocity_high=110;
    oh_tick(0,44100,emit); assert(active==48 && oh_velocity==30);
    for(int j=1;j<=6;j++) { oh_tick(14700,44100,emit); assert(active==oh_pool[j]); }
    assert(oh_velocity==110);
    oh_mode=2; oh_tick(0,44100,emit); assert(active==48);
    oh_tick(882,44100,emit); assert(active==72);
    oh_tick(882,44100,emit); assert(active==48);
    os_running=0; oh_tick(32,44100,emit); assert(starts==ends);
    puts("harp tests: automatic mono plucks, four shapes, chord membership, rests and stop cleanup OK");
}
