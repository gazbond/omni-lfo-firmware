/* SPDX-License-Identifier: GPL-3.0-only
 * Chord-derived pitches for FMini-1's native note sequencer. */
#ifndef OMNI_NOTES_H
#define OMNI_NOTES_H
#include "omni_sequence.h"
static uint8_t on_source, on_length=16, on_division=2, on_gate=64, on_order, on_low=48, on_high=72;
/* CHORD steps: 0 ON (legacy default), 1 OFF, 2 HOLD. */
static uint8_t on_step_mode[64];
static uint8_t on_pool[128], on_count, on_first;
static uint32_t on_revision;
static uint8_t on_loop_continue;
static void on_pool_from(const uint8_t *notes, uint8_t count)
{
    uint16_t mask=0;
    on_count=0; on_first=0;
    for(uint32_t i=0;i<count;i++) mask|=(uint16_t)(1u<<(notes[i]%12));
    for(uint32_t note=on_low;note<=on_high && note<128;note++)
        if(mask&(1u<<(note%12))) on_pool[on_count++]=(uint8_t)note;
    /* Preserve the inversion's bass as the starting position when it fits. */
    if(count) {
        for(uint32_t i=0;i<on_count;i++) if(on_pool[i]%12==notes[0]%12) { on_first=(uint8_t)i; break; }
        for(uint32_t i=0;i<on_count;i++) if(on_pool[i]==notes[0]) { on_first=(uint8_t)i; break; }
    }
}
static void on_pool_update(void) { on_pool_from(os_notes,os_note_count); }
static uint8_t on_pitch(uint32_t event)
{
    if(!on_count) return 128;
    uint32_t index=event%on_count;
    if(on_order==1) index=on_count-1-index;
    if(on_order==2 && on_count>1) {
        index=event%(2*(on_count-1));
        if(index>=on_count) index=2*(on_count-1)-index;
    }
    return on_pool[(index+on_first)%on_count];
}
#endif
