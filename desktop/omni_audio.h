/* SPDX-License-Identifier: GPL-3.0-only
 * Dedicated chord part: never release the live keyboard's same-pitch voice. */
#include "omni_sequence.h"
#include "omni_harp.h"
static void omni_harp_emit(uint8_t on, uint8_t note)
{
    if(on) trk_note_on(&trk[2],note,oh_velocity);
    else trk_note_off(&trk[2],note);
}
static void omni_audio_emit(uint8_t on, uint8_t note)
{
    if (on) trk_note_on(&trk[1], note, 96);
    else trk_note_off(&trk[1], note);
}
static void omni_follow_main_sound(void)
{
    uint32_t part,i;
    for(part=1;part<=2;part++) {
        track_t *t=&trk[part];
        for(i=0;i<P_COUNT;i++) t->p[i]=trk[0].p[i];
        t->p[P_MUTE]=0; t->p[P_VOICE]=part==1 ? V_POLY : V_MONO;
        t->p[P_AMODE]=t->p[P_AHOLD]=0;
        t->p[P_LEVEL]=(int16_t)clamp(trk[0].p[P_LEVEL]-(part==1 ? 16 : 8),0,127);
        if(part==1) t->p[P_LEVEL]=(int16_t)(t->p[P_LEVEL]*os_chord_level/100);
        t->frel=trk[0].frel; t->mw=trk[0].mw;
        if(memcmp(fmini_patch[part],fmini_patch[0],FG_SIZE))
            fmini_set_patch(part,fmini_patch[0]);
    }
}
static void omni_audio_block(uint32_t n, uint32_t panic)
{
    uint32_t i;
    if ((panic&6u) && os_running) os_request = 2;
    if(os_running || os_request==1) omni_follow_main_sound();
    if((panic&1u) && os_running && os_request!=2) {
        /* Main preset/global tuning changed: refresh voices without losing time. */
        trk_all_off(&trk[1]); trk_all_off(&trk[2]);
        oh_release(omni_harp_emit); oh_index=128;
        for(i=0;i<os_note_count;i++) omni_audio_emit(1,os_notes[i]);
    }
    if (os_request == 1) {
        trk_all_off(&trk[1]); trk_all_off(&trk[2]);
        oh_release(omni_harp_emit); oh_on=0;
    }
    os_tick(n, FS, omni_audio_emit);
    oh_tick(n,FS,omni_harp_emit);
    if (!os_running && !os_note_count) trk_all_off(&trk[1]);
    if (!os_running) trk_all_off(&trk[2]);
}
