/* SPDX-License-Identifier: GPL-3.0-only
 * Dedicated chord part: never release the live keyboard's same-pitch voice. */
#include "omni_sequence.h"
static void omni_audio_emit(uint8_t on, uint8_t note)
{
    if (on) trk_note_on(&trk[1], note, 96);
    else trk_note_off(&trk[1], note);
}
static void omni_audio_block(uint32_t n, uint32_t panic)
{
    uint32_t i;
    if (panic && os_running) os_request = 2;
    if (os_request == 1) {
        track_t *t = &trk[1];
        trk_all_off(t);
        for (i = 0; i < P_COUNT; i++) t->p[i] = trk[0].p[i];
        t->p[P_MUTE] = 0; t->p[P_VOICE] = V_POLY;
        t->p[P_AMODE] = t->p[P_AHOLD] = 0;
        t->frel = trk[0].frel;
        t->p[P_LEVEL] = (int16_t)clamp(t->p[P_LEVEL] - 16, 0, 127);
        fmini_set_patch(1, fmini_patch[0]);
        fmini_block(t);
    }
    os_tick(n, FS, omni_audio_emit);
    if (!os_running && !os_note_count) trk_all_off(&trk[1]);
}
