/* SPDX-License-Identifier: GPL-3.0-only
 * USB note ownership: never emit an on unless its preceding off was queued.
 * A full USB queue defers offs; new notes are dropped until space is available.
 */
#ifndef OMNI_MIDI_H
#define OMNI_MIDI_H
#include "omni_sequence.h"
static const uint8_t omni_drum_note[4]={36,38,45,82};
static uint8_t omni_midi_note=128,omni_midi_release;
static uint16_t omni_drum_gate[4];
static uint8_t omni_drum_active[4];
static uint64_t omni_clock_remainder;
static uint8_t omni_chord_active[7],omni_chord_count,omni_chord_target[7],omni_chord_target_count,omni_chord_pending;
static uint32_t omni_chord_entry;
static int omni_midi_put(uint8_t status,uint8_t note,uint8_t velocity) {
    if(!usb.config || mo_w-mo_r>=MQ) return 0;
    midi_out_event((status>>4) | (uint32_t)status<<8 | (uint32_t)note<<16 | (uint32_t)velocity<<24);
    return 1;
}
/* Block chords have their own USB-only ownership, independent of the arp voice.
 * Release every old note before publishing the whole next chord. */
static __attribute__((noinline)) void omni_midi_chord(uint8_t starting) {
    if(!usb.config) {omni_chord_count=omni_chord_pending=0;omni_chord_entry=os_entry;return;}
    if(!os_running) {
        omni_chord_target_count=0;
        if(omni_chord_count) omni_chord_pending=1;
    } else if(starting || omni_chord_entry!=os_entry) {
        omni_chord_entry=os_entry;
        if(starting || os_steps[os_playhead].mode!=OS_TIE) {
            memcpy(omni_chord_target,os_notes,sizeof omni_chord_target);
            omni_chord_target_count=os_note_count;omni_chord_pending=1;
        }
    }
    if(!omni_chord_pending) return;
    while(omni_chord_count) {
        if(!omni_midi_put(0x81,omni_chord_active[omni_chord_count-1],0)) return;
        omni_chord_count--;
    }
    if(mo_w-mo_r+omni_chord_target_count>MQ) return;
    for(uint32_t i=0;i<omni_chord_target_count;i++) {
        omni_midi_put(0x91,omni_chord_target[i],100);
        omni_chord_active[omni_chord_count++]=omni_chord_target[i];
    }
    omni_chord_pending=0;
}
static void omni_midi_off(uint32_t note) {
    if(omni_midi_note==note) {
        if(omni_midi_put(0x80,note,0)) {omni_midi_note=128;omni_midi_release=0;}
        else omni_midi_release=1;
    }
}
static void omni_seq_off(track_t *t,uint32_t note) {
    if(t==&trk[2]) omni_midi_off(note);
    trk_note_off(t,note);
}
static void omni_seq_on(track_t *t,uint32_t note,uint32_t velocity) {
    if(t==&trk[2]) {
        if(omni_midi_note!=note && omni_midi_note<128) omni_midi_off(omni_midi_note);
        if(omni_midi_note==128 && omni_midi_put(0x90,note,velocity)) omni_midi_note=note;
    }
    trk_note_on(t,note,velocity);
}
static void omni_midi_drum(uint32_t lane) {
    if(omni_drum_active[lane]) {
        if(!omni_midi_put(0x89,omni_drum_note[lane],0)) {omni_drum_gate[lane]=0;return;}
        omni_drum_active[lane]=0;
    }
    if(omni_midi_put(0x99,omni_drum_note[lane],110)) {
        omni_drum_active[lane]=1;omni_drum_gate[lane]=FS/100u;
    }
}
static __attribute__((noinline)) void omni_midi_poll(uint32_t samples,int stop) {
    if(!usb.config) {omni_midi_note=128;omni_midi_release=0;}
    else if((stop || omni_midi_release) && omni_midi_note<128) omni_midi_off(omni_midi_note);
    for(uint32_t i=0;i<4;i++) {
        if(!usb.config) {omni_drum_active[i]=0;omni_drum_gate[i]=0;continue;}
        omni_drum_gate[i]=stop || samples>=omni_drum_gate[i] ? 0 : omni_drum_gate[i]-samples;
        if(omni_drum_active[i] && !omni_drum_gate[i] && omni_midi_put(0x89,omni_drum_note[i],0)) omni_drum_active[i]=0;
    }
}
#endif
