/* SPDX-License-Identifier: GPL-3.0-only
 * Admission, not post-render muting: live input and arp share one sounding synth voice. */
#ifndef OMNI_MONO_H
#define OMNI_MONO_H
static uint8_t om_live[128], om_live_count,om_switch,om_ramp;
static int32_t om_last_l,om_last_r,om_from_l,om_from_r;
/* Scalar output ramp, not an additional synth voice or release tail. */
static void omni_mono_mix(int32_t *l,int32_t *r,uint32_t n)
{
    if(om_switch) {om_from_l=om_last_l;om_from_r=om_last_r;om_ramp=32;om_switch=0;}
    for(uint32_t i=0;i<n;i++) {
        if(om_ramp) {
            uint32_t a=om_ramp--;
            l[i]=(int32_t)(((int64_t)l[i]*(32-a)+(int64_t)om_from_l*a)/32);
            r[i]=(int32_t)(((int64_t)r[i]*(32-a)+(int64_t)om_from_r*a)/32);
        }
        om_last_l=l[i];om_last_r=r[i];
    }
}
static void om_silence(track_t *t)
{
    for(uint32_t i=0;i<NVOICE;i++) { if(t->v[i].active) om_switch=1;t->v[i].active=t->v[i].gate=t->v[i].stage=0; }
    t->nmono=t->mono_note=t->xp_n=t->tail=0;
}
static void omni_live_on(track_t *t,uint32_t note)
{
    if(t!=&trk[0] || note>127) return;
    if(!om_live[note]) { om_live[note]=1; om_live_count++; }
    glo_note_prio=0; /* Last played live key wins. */
    om_silence(&trk[2]);
}
static void omni_live_off(track_t *t,uint32_t note)
{
    if(t==&trk[0] && note<128 && om_live[note]) { om_live[note]=0; om_live_count--; }
}
static int omni_note_admit(track_t *t)
{
    if(t!=&trk[0] && t!=&trk[2]) return 0;
    t->p[P_VOICE]=V_MONO;
    if(t==&trk[2]) {
        if(om_live_count) return 0;
        om_silence(&trk[0]);
    }
    return 1;
}
#endif
