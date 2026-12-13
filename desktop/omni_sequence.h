/* SPDX-License-Identifier: GPL-3.0-only
 * Fixed-size chord timeline. UI writes configuration; the audio clock owns runtime.
 * Desktop runs both on one thread; hardware panel edits mask the audio interrupt. */
#ifndef OMNI_SEQUENCE_H
#define OMNI_SEQUENCE_H
#include <stdint.h>
enum { OS_PLAY, OS_REST, OS_TIE };
enum { OS_ARP_ADAPT, OS_ARP_RESET, OS_ARP_CONTINUE };
typedef struct { uint8_t degree, beats, notes, mode, inversion, borrow; int16_t root_shift; uint8_t arp, omit; } os_step_t;
static os_step_t os_steps[16];
static uint8_t os_ready, os_length_requested = 8, os_length = 8, os_start;
static uint8_t os_key, os_minor;
static int8_t os_transpose;
static uint16_t os_bpm = 120;
static volatile uint8_t os_request; /* 1 start from top, 2 stop */
static uint8_t os_running, os_playhead, os_notes[7], os_note_count;
static uint8_t os_step_beats;
static uint16_t os_step_bpm;
static uint64_t os_phase;
static uint32_t os_revision, os_entry;

static inline void os_set_length(uint8_t length)
{
    os_length_requested=os_length=length<1 ? 1 : length>16-os_start ? 16-os_start : length;
    os_revision++;
}

static inline void os_set_start(uint8_t start)
{
    uint8_t end=os_start+os_length;
    os_start=start>=end ? end-1 : start;
    os_set_length(end-os_start);
}

static void os_init(void)
{
    static const uint8_t degrees[4] = {0, 5, 3, 4};
    uint32_t i;
    if (os_ready) return;
    for (i = 0; i < 16; i++) os_steps[i] = (os_step_t){degrees[i % 4], 4, 3, OS_PLAY,0,0,0,OS_ARP_ADAPT,0};
    os_ready = 1;
}

static uint8_t os_resolve(const os_step_t *s, uint8_t *notes)
{
    static const uint8_t scales[2][7] = {{0,2,4,5,7,9,11}, {0,2,3,5,7,8,10}};
    uint32_t i, count = s->notes;
    if (s->degree > 6 || count < 2 || count > 7 || os_minor > 1 || os_key > 11) return 0;
    for (i = 0; i < count; i++) {
        uint32_t degree = s->degree + 2*i;
        int32_t note = 48 + os_key + os_transpose + s->root_shift + scales[os_minor][degree % 7] + 12*(degree / 7);
        if (note < 0 || note > 127) return 0;
        notes[i] = (uint8_t)note;
    }
    if(s->borrow) notes[1]=(uint8_t)(notes[1]+(notes[1]-notes[0]==4 ? -1 : 1));
    /* Omit chord degrees before inversion; the root always remains. */
    uint32_t kept=0;
    for(i=0;i<count;i++) {
        if((i==1 && (s->omit&1)) || (i==2 && (s->omit&2))) continue;
        notes[kept++]=notes[i];
    }
    count=kept;
    for(i=0;i<s->inversion%(count ? count : 1) && i<count-1;i++) {
        uint32_t raised=notes[0]+12;
        while(raised<=notes[count-1]) raised+=12;
        if(raised>127) return 0;
        for(uint32_t j=1;j<count;j++) notes[j-1]=notes[j];
        notes[count-1]=(uint8_t)raised;
    }
    return (uint8_t)count;
}

/* Harmony is data only: this module never emits synth note events. */
static void os_enter(void)
{
    const os_step_t *s=&os_steps[os_playhead];
    os_step_beats=s->beats ? s->beats : 1;
    os_step_bpm=os_bpm<30 ? 30 : os_bpm>300 ? 300 : os_bpm;
    if(s->mode!=OS_TIE) os_note_count=s->mode==OS_PLAY ? os_resolve(s,os_notes) : 0;
    os_revision++; os_entry++;
}

/* Called before rendering a block. FS*60 units are one quarter note. Boundaries
 * quantize to one 32-sample block while retaining fractional beat phase. */
static __attribute__((noinline)) void os_tick_units(uint64_t units, uint32_t rate)
{
    os_init();
    if (os_request == 2) {
        os_note_count=0; os_running = 0; os_request = 0; os_revision++;
    } else if (os_request == 1) {
        os_note_count=0; os_request = 0; os_running = 1; os_playhead = os_start; os_phase = 0;
        os_length = os_length_requested;
        os_enter();
    }
    if (!os_running) return;
    os_step_bpm=os_bpm<30 ? 30 : os_bpm>300 ? 300 : os_bpm;
    if(os_length!=os_length_requested) os_set_length(os_length_requested);
    if(os_playhead<os_start || os_playhead>=os_start+os_length) {
        os_note_count=0; os_playhead=os_start; os_phase=0; os_enter();
    }
    while (os_phase >= (uint64_t)rate*60*os_step_beats) {
        os_phase -= (uint64_t)rate*60*os_step_beats;
        if (++os_playhead >= os_start+os_length) {
            os_playhead = os_start;
            os_length = os_length_requested;
        }
        os_enter();
    }
    os_phase += units;
}
static void os_tick(uint32_t n, uint32_t rate) {
    os_tick_units((uint64_t)n*(os_bpm<30 ? 30 : os_bpm>300 ? 300 : os_bpm),rate);
}
#endif
