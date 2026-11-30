/* SPDX-License-Identifier: GPL-3.0-only
 * Silent harmony + native sequence scheduling, with live-key ownership isolated. */
#include "omni_notes.h"
static uint8_t on_active, on_previous_source, on_last_step=255;
static uint32_t on_triggers;
static uint32_t on_pattern_revision, on_pattern_builds;
static uint8_t on_pattern_valid, on_pattern_low, on_pattern_high, on_pattern_order, on_pattern_length;
/* Chord/range edits are rare. Keep their 64-step rebuild out of the hot block path. */
static __attribute__((noinline)) void omni_pattern_update(track_t *t)
{
    if(on_pattern_valid && on_pattern_revision==os_revision && on_pattern_low==on_low &&
       on_pattern_high==on_high && on_pattern_order==on_order && on_pattern_length==on_length) return;
    on_pool_update();
    for(uint32_t i=0;i<NSTEP;i++) {
        step_t *s=&t->step[i]; memset(s,0,sizeof *s);
        uint8_t note=on_pitch(i);
        s->time=note<128 ? ST_NOTE : ST_REST;
        if(note<128) { s->note[0]=note; s->n=1; s->vel=100; }
    }
    on_pattern_revision=os_revision; on_pattern_low=on_low; on_pattern_high=on_high;
    on_pattern_order=on_order; on_pattern_length=on_length; on_pattern_valid=1; on_pattern_builds++;
}
static void omni_follow_main_sound(void)
{
    track_t *t=&trk[2];
    for(uint32_t i=0;i<P_COUNT;i++) t->p[i]=trk[0].p[i];
    t->p[P_MUTE]=0; t->p[P_AMODE]=t->p[P_AHOLD]=0;
    t->p[P_QUANT]=0; /* ORIGINAL plays literal recorded pitches. */
    t->p[P_SMODE]=0; t->p[P_SDIV]=on_division; t->p[P_SGATE]=on_gate;
    t->p[P_SLEN]=on_source ? clamp(trk[0].p[P_SLEN],1,NSTEP) : on_length;
    t->p[P_SQNT]=1;
    t->frel=trk[0].frel; t->mw=trk[0].mw;
    if(memcmp(fmini_patch[2],fmini_patch[0],FG_SIZE)) fmini_set_patch(2,fmini_patch[0]);
}
static void omni_note_start(track_t *t)
{
    seq_release(t); trk_all_off(t);
    t->seq_idx=(uint16_t)seq_before_first(0,t->p[P_SLEN],&t->seq_dir);
    t->seq_pos=0x7FFFFFFF; t->rskip_n=t->rh_n=t->rat_left=0;
    t->nd_late=t->nd_early=ND_NONE; t->nd_fired=0; on_last_step=255;
}
static void omni_audio_block(uint32_t n, uint32_t panic)
{
    track_t *t=&trk[2];
    if((panic&4u) && os_running) os_request=2;
    uint8_t starting=os_request==1;
    os_tick(n,FS); /* Resolve harmony before notes on a coincident boundary. */
    song.g[G_BPM]=os_bpm;
    if(!os_running) {
        seq_release(t); trk_all_off(t); on_active=0; return;
    }
    omni_follow_main_sound();
    if(starting || !on_active) omni_note_start(t);
    if(on_previous_source!=on_source || (panic&1u)) {
        seq_release(t); trk_all_off(t); /* Preserve the note clock on source/preset changes. */
    }
    on_previous_source=on_source; on_active=1;
    if(on_source) { memcpy(t->step,trk[0].step,sizeof t->step); on_pattern_valid=0; }
    else {
        omni_pattern_update(t);
        if(!on_count) seq_release(t);
        else for(uint32_t i=0;i<t->seq_n;i++)
            if(t->seq_notes[i]<on_low || t->seq_notes[i]>on_high) { seq_release(t); break; }
    }
    if(t->seq_idx>=t->p[P_SLEN] && t->seq_pos<0x7FFFFFFF) {
        /* A shorter pattern/source wraps at the next note boundary, without a new clock origin. */
        t->seq_idx=(uint16_t)(t->p[P_SLEN]-1); seq_release(t);
    }
    /* Reuse native scheduling and gate semantics. Other native tracks stay stopped. */
    uint8_t playing=song.playing; song.playing=1;
    seq_tick(t,n); song.playing=playing;
    if(on_last_step!=t->seq_idx) { on_last_step=(uint8_t)t->seq_idx; on_triggers++; on_revision++; }
}
