/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>
static int64_t kick_energy(uint8_t mix) {
    od_stop();od_balance=od_balance_current=mix;od_trigger(0);int64_t energy=0;
    for(int j=0;j<200;j++) {int32_t l[CTL]={0},r[CTL]={0},w[CTL]={0};od_mix(l,r,w,CTL);
        for(int i=0;i<CTL;i++) energy+=(int64_t)l[i]*l[i];}
    return energy;
}
int main(void) {
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();
    assert(kick_energy(0)==0);
    int64_t centre=kick_energy(64),drums=kick_energy(128);
    assert(centre>100000 && drums>centre*3 && drums<centre*5);
    od_stop();
    for(int mix=0;mix<=128;mix+=64) {
        od_balance=od_balance_current=(uint8_t)mix;
        int32_t l[CTL],r[CTL],w[CTL];
        for(int i=0;i<CTL;i++) {l[i]=r[i]=10000;w[i]=2000;}
        od_mix(l,r,w,CTL);
        for(int i=0;i<CTL;i++) {assert(l[i]==12000*(128-mix)/128 && r[i]==l[i]);assert(!w[i]);}
    }
    od_balance_current=0;od_balance=128;
    for(int block=0;block<4;block++) {
        int32_t l[CTL],r[CTL],w[CTL]={0};for(int i=0;i<CTL;i++) l[i]=r[i]=10000;
        od_mix(l,r,w,CTL);assert(od_balance_current==(block+1)*32);
        for(int i=1;i<CTL;i++) assert(l[i]<=l[i-1]);
        if(block==3) assert(l[CTL-1]==0);
    }
    od_balance=od_balance_current=64;
    for(int lane=0;lane<4;lane++) {
        od_trigger(lane);int64_t energy=0;
        for(int j=0;j<200;j++) {int32_t l[CTL]={0},r[CTL]={0};od_mix(l,r,wet,CTL);for(int i=0;i<CTL;i++) energy+=(int64_t)l[i]*l[i];}
        assert(energy>100000);
        od_stop(); assert(!od_busy());
    }
    memset(od_hits,0,sizeof od_hits);
    for(int i=0;i<4;i++) od_lanes[i].mask=0xFFFF;
    os_request=1;events_block(32);assert(od_step==0);
    uint32_t hits=od_hits[0];
    for(int i=0;i<10000;i++) events_block(32);
    assert(od_hits[0]-hits==((10000u*32u*120u*4u)/(FS*60u)) && od_hits[1]==od_hits[0]);
    uint8_t step=od_step;uint64_t phase=od_phase;
    od_rng=123;uint16_t old[4];for(int i=0;i<4;i++) old[i]=od_lanes[i].mask;
    od_randomise(2);assert(od_lanes[2].mask && od_lanes[2].mask!=old[2]);
    assert(od_lanes[0].mask==old[0] && od_lanes[1].mask==old[1] && od_lanes[3].mask==old[3]);
    assert(od_step==step && od_phase==phase);
    os_request=2;events_block(32);assert(!od_busy());
    printf("drums: four source voices, shared clock, stop and isolated randomisation OK; state %zu B\n",sizeof od_voices);
}
