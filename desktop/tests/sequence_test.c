/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "omni_sequence.h"
static int gates[128], ons, offs;
static void emit(uint8_t on, uint8_t note) { gates[note] += on ? 1 : -1; assert(gates[note] >= 0); if (on) ons++; else offs++; }
static void advance(uint32_t samples) { while (samples) { uint32_t n = samples < 32 ? samples : 32; os_tick(n,44100,emit); samples -= n; } }
int main(void)
{
    uint8_t notes[6];
    const uint8_t major[6] = {48,52,55,59,62,65};
    const uint8_t minor[3] = {50,53,56};
    os_step_t chord = {0,1,6,OS_PLAY,0,0,0};
    assert(os_resolve(&chord,notes) == 6 && !memcmp(notes,major,6));
    chord.notes=3; chord.inversion=1;
    const uint8_t first[3]={52,55,60};
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,first,3));
    chord.inversion=2;
    const uint8_t second[3]={55,60,64};
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,second,3));
    chord.inversion=5; chord.notes=6;
    const uint8_t extended[6]={65,72,76,79,83,86};
    assert(os_resolve(&chord,notes)==6);
    for(int i=0;i<6;i++) assert(notes[i]==extended[i]);
    chord.inversion=0; chord.notes=3; chord.borrow=1;
    const uint8_t borrowed_c[3]={48,51,55};
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,borrowed_c,3));
    chord.degree=5;
    const uint8_t borrowed_a[3]={57,61,64};
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,borrowed_a,3));
    chord.root_shift=12;
    assert(os_resolve(&chord,notes)==3 && notes[0]==69 && notes[1]==73);
    chord.root_shift=0;
    chord.borrow=0;
    os_minor=1; chord.degree=1; chord.notes=3;
    assert(os_resolve(&chord,notes)==3 && !memcmp(notes,minor,3));
    os_minor=0; os_init();
    for (int i=0;i<16;i++) os_steps[i].beats=1;
    os_steps[0].inversion=1; os_steps[0].borrow=1;
    os_request=1; advance(32); assert(os_running && os_playhead==0 && ons==3);
    assert(gates[51] && gates[55] && gates[60] && !gates[48] && !gates[52]);
    advance(22016); assert(os_playhead==0);
    advance(32); assert(os_playhead==0); /* next block starts at 22080, within 32 samples */
    advance(32); assert(os_playhead==1 && ons==6 && offs==3);
    os_set_length(1); assert(os_length==1);
    advance(32); assert(os_playhead==0 && os_phase==32*os_step_bpm);
    assert(offs==ons-3); /* Old chord released; first chord replaces it. */
    os_set_length(4); assert(os_length==4);
    uint64_t phase=os_phase; advance(32);
    assert(os_playhead==0 && os_phase==phase+32*os_step_bpm);
    os_set_length(1); advance(44100*4); assert(os_length==1 && os_playhead==0);
    os_request=2; advance(32); assert(!os_running && ons==offs);
    for (int i=0;i<128;i++) assert(!gates[i]);
    os_length_requested=3;
    os_steps[0]=(os_step_t){0,1,6,OS_PLAY,0,0,0};
    os_steps[1]=(os_step_t){3,1,3,OS_TIE,0,0,0};
    os_steps[2]=(os_step_t){4,1,3,OS_REST,0,0,0};
    os_request=1; advance(32); int before=ons; assert(os_note_count==6);
    advance(22080); assert(os_playhead==1 && ons==before && os_note_count==6);
    advance(22080); assert(os_playhead==2 && os_note_count==0);
    os_request=2; advance(32); assert(ons==offs);
    os_steps[0].mode=OS_TIE; os_request=1; advance(32); assert(os_note_count==0);
    os_request=2; advance(32);
    /* A prime BPM and irregular block size must keep long-run beat phase. */
    os_bpm=137; os_length_requested=16;
    for(int i=0;i<16;i++) os_steps[i]=(os_step_t){0,1,3,OS_PLAY,0,0,0};
    os_request=1; advance(44100*60); os_tick(0,44100,emit);
    assert(os_playhead==137%16 && os_phase==0);
    os_request=2; advance(32); assert(ons==offs);
    puts("sequence tests: chords, six-note cap, timing, length, rest/tie and cleanup OK");
}
