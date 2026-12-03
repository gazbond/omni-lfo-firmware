/* SPDX-License-Identifier: GPL-3.0-only
 * Four compact voices beside FMini-1, not extra native synth tracks. */
#ifndef OMNI_DRUMS_H
#define OMNI_DRUMS_H
#include "omni_sequence.h"
#include "omni_drum_state.h"
typedef struct { int32_t a1,a2,a3,k; } dsvf_t;
typedef struct {
    uint8_t active,vel;
    uint32_t ph[3],inc[3];int32_t env[3];uint32_t k[3];
    dsvf_t c[2];int32_t f[4],x[4],rng,last;
} dvoice_t;
typedef struct { int16_t p[8]; int8_t nt; } od_track_t;
/* Selected source functions see only this eight-parameter adapter. */
#define track_t od_track_t
#define P_E0 0
#include "vendor/hortator/dsp.h"
#include "vendor/hortator/kick.h"
#include "vendor/hortator/snare.h"
#include "vendor/hortator/tom.h"
#undef P_E0
#undef track_t
#include "vendor/hortator/shaker.h"
static dvoice_t od_voices[4];
static uint32_t od_shaker_pos,od_shaker_inc;
static int32_t od_cut[4]; /* One short declick ramp per retrigger; no extra voice. */
static uint8_t od_ramp[4],od_running,od_step;
static uint64_t od_phase;
static uint32_t od_hits[4],od_revision;
static uint8_t od_balance_current=64;
static int od_busy(void) {
    for(uint32_t i=0;i<4;i++) if(od_voices[i].active || od_ramp[i]) return 1;
    return 0;
}
static void od_stop(void) {
    memset(od_voices,0,sizeof od_voices);memset(od_ramp,0,sizeof od_ramp);od_running=0;
}
static void od_trigger(uint32_t lane) {
    dvoice_t *v=&od_voices[lane];od_lane_t *s=&od_lanes[lane];
    od_cut[lane]=v->last;od_ramp[lane]=32;memset(v,0,sizeof *v);
    v->active=1;v->vel=110;v->rng=(int32_t)(0x36A9145u+lane*0x1B357u);
    od_track_t t={{s->tune,s->decay,0,0,0,0,0,0},0};
    if(lane==0) {t.p[2]=70;t.p[3]=50;t.p[4]=40;t.p[5]=20;k909_trigger(&t,v);}
    else if(lane==1) {t.p[2]=64;t.p[3]=80;t.p[4]=64;s808_trigger(&t,v);}
    else if(lane==2) {t.p[2]=30;t.p[3]=50;tom_trigger(&t,v);}
    else {
        od_shaker_pos=0;od_shaker_inc=inc_tune(32768u,s->tune); /* 22.05 -> 44.1 kHz, Q16. */
        v->env[0]=ENV1;v->k[0]=dk(40+s->decay*50/127);
    }
    od_hits[lane]++;
}
static __attribute__((noinline)) void od_clock(uint32_t n,uint8_t fresh) {
    if(!os_running) {if(od_running || od_busy()) od_stop();return;}
    uint64_t period=(uint64_t)FS*60u;
    if(fresh || !od_running) {od_stop();od_running=1;od_step=15;od_phase=period;}
    /* CTL <= 32 and BPM <= 300: at most one sixteenth boundary per block. */
    if(od_phase>=period) {
        od_revision++;od_phase-=period;od_step=(uint8_t)((od_step+1)&15u);
        for(uint32_t lane=0;lane<4;lane++) if(od_lanes[lane].mask&(1u<<od_step)) od_trigger(lane);
    }
    od_phase+=(uint64_t)n*os_bpm*4u;
}
static __attribute__((noinline)) void od_mix(int32_t *l,int32_t *r,int32_t *w,uint32_t n) {
    omni_mono_mix(l,r,n);
    uint16_t drum_gain[CTL];
    /* Balance the complete synth bus, including wet tails. Slew over at most
     * 128 samples so encoder changes cannot make an abrupt gain jump. */
    for(uint32_t i=0;i<n;i++) {
        if(od_balance_current<od_balance) od_balance_current++;
        else if(od_balance_current>od_balance) od_balance_current--;
        uint32_t synth_gain=128u-od_balance_current;
        l[i]=(l[i]+w[i])*(int32_t)synth_gain/128;
        r[i]=(r[i]+w[i])*(int32_t)synth_gain/128;w[i]=0;
        drum_gain[i]=od_balance_current*6u;
    }
    for(uint32_t lane=0;lane<4;lane++) {
        dvoice_t *v=&od_voices[lane];if(!v->active && !od_ramp[lane]) continue;
        int32_t b[CTL]={0};
        if(v->active) {
            if(lane==0 || lane==2) body_render(0,v,b,n);
            else if(lane==1) snare_render(0,v,b,n);
            else for(uint32_t i=0;i<n;i++) {
                uint32_t pos=od_shaker_pos>>16;
                if(pos+1>=NELEM(OD_SHAKER) || v->env[0]<ENV_END) {dm_end(v);break;}
                int32_t x=OD_SHAKER[pos]+(int32_t)(((int64_t)(OD_SHAKER[pos+1]-OD_SHAKER[pos])*(od_shaker_pos&65535u))>>16);
                dm_put(v,b,i,mulq15(x,env_q15(v->env[0])));env_step(v,0);od_shaker_pos+=od_shaker_inc;
            }
        }
        for(uint32_t i=0;i<n;i++) {
            int32_t x=b[i];
            if(od_ramp[lane]) {uint32_t a=od_ramp[lane]--;x=(x*(int32_t)(32-a)+od_cut[lane]*(int32_t)a)/32;}
            x=(x*(int32_t)od_lanes[lane].level)/127;
            x=(int32_t)((int64_t)x*drum_gain[i]/128);
            l[i]+=x;r[i]+=x;
        }
    }
}
#endif
