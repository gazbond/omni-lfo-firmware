/* SPDX-License-Identifier: GPL-3.0-only
 * Silent harmony + native sequence scheduling, with live-key ownership isolated. */
#include "omni_notes.h"
static uint8_t on_active, on_previous_source;
static uint32_t on_triggers, on_event, on_seen_entry;
static uint8_t on_harmony[7], on_harmony_count, on_muted;
static uint32_t on_clock_fraction, on_clock_period;
static uint8_t on_clock_division;
/* Called exactly once at each native step boundary, including one-note loops. */
static void omni_note_enter(track_t *t)
{
    if(t!=&trk[2]) return;
    if(!on_source) {
        if(!t->seq_idx && !on_loop_continue) on_event=0;
        step_t *s=&t->step[t->seq_idx]; memset(s,0,sizeof *s);
        uint8_t note=on_muted ? 128 : on_pitch(on_event);
        s->time=on_step_mode[t->seq_idx]==2 && !on_muted ? ST_TIE : on_step_mode[t->seq_idx]==1 || note>=128 ? ST_REST : ST_NOTE;
        if(note<128) { s->note[0]=note; s->n=1; s->vel=100; }
        uint32_t cycle=on_order==2 && on_count>1 ? 2*(on_count-1) : on_count;
        on_event=cycle ? (on_event+1)%cycle : 0;
    }
    on_triggers++; on_revision++;
}
static uint32_t on_pattern_revision, on_pattern_builds;
static uint8_t on_pattern_valid, on_pattern_low, on_pattern_high, on_pattern_order, on_pattern_length;
/* Chord/range edits are rare. Keep their 64-step rebuild out of the hot block path. */
static __attribute__((noinline)) void omni_pattern_update(track_t *t)
{
    if(on_pattern_valid && on_pattern_revision==os_revision && on_pattern_low==on_low &&
       on_pattern_high==on_high && on_pattern_order==on_order && on_pattern_length==on_length) return;
    on_pool_from(on_harmony,on_harmony_count);
    for(uint32_t i=0;i<NSTEP;i++) {
        step_t *s=&t->step[i]; memset(s,0,sizeof *s);
        uint8_t note=on_muted ? 128 : on_pitch(i);
        s->time=on_step_mode[i]==2 && !on_muted ? ST_TIE : on_step_mode[i]==1 || note>=128 ? ST_REST : ST_NOTE;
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
    t->nd_late=t->nd_early=ND_NONE; t->nd_fired=0; on_event=0;
    on_clock_fraction=on_clock_period=0;
}
/* Feed the native scheduler fractional, tempo-derived elapsed time. Its whole-
 * sample division otherwise loses a fraction of a sample on EVERY event, while
 * the drum clock retains it. Keep native notes, gates and ties unchanged. */
static uint32_t omni_note_elapsed(track_t *t,uint32_t n,uint64_t units,uint32_t external)
{
    static const uint8_t numerator[]={1,1,1,1,1,1,2,4,8,16,4,2,1,8,16,32};
    static const uint8_t denominator[]={1,2,4,8,3,6,1,1,1,1,3,3,12,3,3,3};
    uint32_t period=div_samples(on_division);
    if(on_clock_period && (on_clock_period!=period || on_clock_division!=on_division)) {
        /* Native MIDI's Q12 ratio truncates on every tempo estimate. Use the
         * exact period ratio here, preserving the fractional elapsed remainder. */
        uint32_t bias=external ? on_clock_period/2u : 0;
        if(t->seq_pos<0x7FFFFFFFu)
            t->seq_pos=(uint32_t)(((uint64_t)t->seq_pos*period+bias)/on_clock_period);
        t->seq_off=(uint32_t)(((uint64_t)t->seq_off*period+bias)/on_clock_period);
        on_clock_fraction=external && on_clock_division==on_division ?
            (uint32_t)((uint64_t)on_clock_fraction*period/on_clock_period) : 0;
    }
    on_clock_period=period;on_clock_division=on_division;
    if(t->seq_pos>=0x7FFFFFFFu) return n; /* First event establishes time zero. */
    uint32_t divisor=FS*60u*numerator[on_division];
    /* n <= CTL (32), BPM <= 300: this product plus the remainder fits uint32_t
     * even for the longest division (32/3 quarter notes). One divide per block. */
    uint32_t ticks;
    if(external) {
        /* Clock interpolation can catch up by more than one render block. */
        uint64_t elapsed=on_clock_fraction+units*denominator[on_division]*period;
        ticks=(uint32_t)(elapsed/divisor);
        on_clock_fraction=(uint32_t)(elapsed-(uint64_t)ticks*divisor);
    } else {
        uint32_t elapsed=on_clock_fraction+n*os_bpm*denominator[on_division]*period;
        ticks=elapsed/divisor;
        on_clock_fraction=elapsed-ticks*divisor;
    }
    return ticks;
}
static __attribute__((noinline)) void omni_audio_block(uint32_t n, uint32_t panic, uint32_t elapsed, uint32_t external)
{
    track_t *t=&trk[2];
    if((panic&4u) && os_running) os_request=2;
    if(external && !song.playing) os_request=2;
    uint8_t starting=os_request==1;
    if(starting) omni_clock_remainder=0;
    uint64_t units=(uint64_t)n*os_bpm;
    if(external) {
        os_bpm=(uint16_t)song.g[G_BPM];
        uint64_t scaled=(uint64_t)elapsed*FS*60u+omni_clock_remainder;
        units=scaled/beat_samples();omni_clock_remainder=scaled%beat_samples();
    }
    omni_midi_poll(n,os_request==2);
    os_tick_units(units,FS); /* Resolve harmony before notes on a coincident boundary. */
    omni_midi_chord(starting);
    song.g[G_BPM]=os_bpm;
    uint32_t hits[4];memcpy(hits,od_hits,sizeof hits);
    od_clock(units,starting);
    for(uint32_t lane=0;lane<4;lane++)
        if(hits[lane]!=od_hits[lane]) omni_midi_drum(lane);
    if(!os_running) {
        seq_release(t); trk_all_off(t); on_active=0; return;
    }
    omni_follow_main_sound();
    uint8_t fresh=starting || !on_active;
    if(os_entry!=on_seen_entry || fresh) {
        const os_step_t *slot=&os_steps[os_playhead];
        if(fresh || (slot->mode==OS_PLAY && slot->arp!=OS_ARP_CONTINUE)) {
            memcpy(on_harmony,os_notes,sizeof on_harmony); on_harmony_count=os_note_count;
        }
        on_muted=!os_note_count; on_pattern_valid=0;
        if(!on_source && slot->mode==OS_PLAY && slot->arp==OS_ARP_RESET) fresh=1;
        on_seen_entry=os_entry;
    }
    if(fresh) omni_note_start(t);
    if(on_previous_source!=on_source || (panic&1u)) {
        seq_release(t); trk_all_off(t); /* Preserve the note clock on source/preset changes. */
    }
    on_previous_source=on_source; on_active=1;
    if(on_source) {
        memcpy(t->step,trk[0].step,sizeof t->step); on_pattern_valid=0;
        /* Keep the stored take intact; older poly events play their highest pitch. */
        for(uint32_t i=0;i<NSTEP;i++) if(t->step[i].n>1) {
            uint8_t high=t->step[i].note[0];
            for(uint32_t k=1;k<t->step[i].n && k<4;k++) if(t->step[i].note[k]>high) high=t->step[i].note[k];
            t->step[i].note[0]=high; t->step[i].n=1;
        }
    }
    else {
        omni_pattern_update(t);
        if(!on_count || on_muted) seq_release(t);
        else for(uint32_t i=0;i<t->seq_n;i++)
            if(t->seq_notes[i]<on_low || t->seq_notes[i]>on_high) { seq_release(t); break; }
    }
    if(t->seq_idx>=t->p[P_SLEN] && t->seq_pos<0x7FFFFFFF) {
        /* A shorter pattern/source wraps at the next note boundary, without a new clock origin. */
        t->seq_idx=(uint16_t)(t->p[P_SLEN]-1); seq_release(t);
    }
    /* Reuse native scheduling and gate semantics. Other native tracks stay stopped. */
    uint8_t playing=song.playing; song.playing=1;
    seq_tick(t,omni_note_elapsed(t,external ? elapsed : n,units,external)); song.playing=playing;
}
