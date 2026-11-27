/* SPDX-License-Identifier: GPL-3.0-only
 * Fixed-size chord timeline. UI writes configuration; the audio clock owns runtime.
 * Desktop worklet runs both on one thread. Hardware synchronization is future work. */
#ifndef OMNI_SEQUENCE_H
#define OMNI_SEQUENCE_H
#include <stdint.h>
enum { OS_PLAY, OS_REST, OS_TIE };
typedef struct { uint8_t degree, beats, notes, mode, inversion, borrow; int16_t root_shift; } os_step_t;
static os_step_t os_steps[16];
static uint8_t os_ready, os_length_requested = 8, os_length = 8;
static uint8_t os_key, os_minor;
static int8_t os_transpose;
static uint16_t os_bpm = 120;
static uint8_t os_chord_level = 100;
static volatile uint8_t os_request; /* 1 start from top, 2 stop */
static uint8_t os_running, os_playhead, os_notes[6], os_note_count;
static uint8_t os_step_beats;
static uint16_t os_step_bpm;
static uint64_t os_phase;
static uint32_t os_revision;
typedef void (*os_emit_t)(uint8_t on, uint8_t note);

static inline void os_set_length(uint8_t length)
{
    os_length_requested=os_length=length<1 ? 1 : length>16 ? 16 : length;
    os_revision++;
}

static void os_init(void)
{
    static const uint8_t degrees[4] = {0, 5, 3, 4};
    uint32_t i;
    if (os_ready) return;
    for (i = 0; i < 16; i++) os_steps[i] = (os_step_t){degrees[i % 4], 4, 3, OS_PLAY,0,0,0};
    os_ready = 1;
}

static uint8_t os_resolve(const os_step_t *s, uint8_t *notes)
{
    static const uint8_t scales[2][7] = {{0,2,4,5,7,9,11}, {0,2,3,5,7,8,10}};
    uint32_t i, count = s->notes;
    if (s->degree > 6 || count < 3 || count > 6 || os_minor > 1 || os_key > 11) return 0;
    for (i = 0; i < count; i++) {
        uint32_t degree = s->degree + 2*i;
        int32_t note = 48 + os_key + os_transpose + s->root_shift + scales[os_minor][degree % 7] + 12*(degree / 7);
        if (note < 0 || note > 127) return 0;
        notes[i] = (uint8_t)note;
    }
    if(s->borrow) notes[1]=(uint8_t)(notes[1]+(notes[1]-notes[0]==4 ? -1 : 1));
    for(i=0;i<s->inversion && i<count-1;i++) {
        uint32_t raised=notes[0]+12;
        while(raised<=notes[count-1]) raised+=12;
        if(raised>127) return 0;
        for(uint32_t j=1;j<count;j++) notes[j-1]=notes[j];
        notes[count-1]=(uint8_t)raised;
    }
    return (uint8_t)count;
}

static void os_release(os_emit_t emit)
{
    uint32_t i;
    for (i = 0; i < os_note_count; i++) emit(0, os_notes[i]);
    os_note_count = 0;
}

static void os_enter(os_emit_t emit)
{
    const os_step_t *s = &os_steps[os_playhead];
    uint32_t i;
    os_step_beats = s->beats ? s->beats : 1;
    os_step_bpm = os_bpm < 30 ? 30 : os_bpm > 300 ? 300 : os_bpm;
    if (s->mode != OS_TIE) {
        os_release(emit);
        if (s->mode == OS_PLAY) {
            os_note_count = os_resolve(s, os_notes);
            for (i = 0; i < os_note_count; i++) emit(1, os_notes[i]);
        }
    }
    os_revision++;
}

/* Called BEFORE rendering n samples. Boundaries quantize to one 32-sample block,
 * retaining fractional beat phase so there is no cumulative tempo drift. */
static void os_tick(uint32_t n, uint32_t rate, os_emit_t emit)
{
    os_init();
    if (os_request == 2) {
        os_release(emit); os_running = 0; os_request = 0; os_revision++;
    } else if (os_request == 1) {
        os_release(emit); os_request = 0; os_running = 1; os_playhead = 0; os_phase = 0;
        os_length = os_length_requested;
        os_enter(emit);
    }
    if (!os_running) return;
    if(os_length!=os_length_requested) os_set_length(os_length_requested);
    if(os_playhead>=os_length) {
        os_release(emit); os_playhead=0; os_phase=0; os_enter(emit);
    }
    while (os_phase >= (uint64_t)rate*60*os_step_beats) {
        uint16_t previous_bpm = os_step_bpm;
        os_phase -= (uint64_t)rate*60*os_step_beats;
        if (++os_playhead >= os_length) {
            os_playhead = 0;
            os_length = os_length_requested;
        }
        os_enter(emit);
        os_phase = os_phase * os_step_bpm / previous_bpm;
    }
    os_phase += (uint64_t)n*os_step_bpm;
}
#endif
