/* SPDX-License-Identifier: GPL-3.0-only
 * Chord-derived pitches for FMini-1's native note sequencer. */
#ifndef OMNI_NOTES_H
#define OMNI_NOTES_H
#include "omni_sequence.h"
static uint8_t on_source, on_length=16, on_division=2, on_gate=64, on_order, on_octaves=1;
static uint8_t on_pool[24], on_count;
static uint32_t on_revision;
static void on_pool_update(void)
{
    uint8_t used[128]={0};
    on_count=0;
    for(uint32_t octave=0;octave<on_octaves;octave++)
        for(uint32_t i=0;i<os_note_count;i++) {
            uint32_t note=os_notes[i]+12*octave;
            if(note<128 && !used[note]) { used[note]=1; on_pool[on_count++]=(uint8_t)note; }
        }
    /* Ordered absolute pitches preserve the inversion's bass/register. */
    for(uint32_t i=1;i<on_count;i++) {
        uint8_t value=on_pool[i]; uint32_t j=i;
        while(j && on_pool[j-1]>value) { on_pool[j]=on_pool[j-1]; j--; }
        on_pool[j]=value;
    }
}
static uint8_t on_pitch(uint32_t event)
{
    if(!on_count) return 128;
    uint32_t index=event%on_count;
    if(on_order==1) index=on_count-1-index;
    if(on_order==2 && on_count>1) {
        index=event%(2*(on_count-1));
        if(index>=on_count) index=2*(on_count-1)-index;
    }
    return on_pool[index];
}
#endif
