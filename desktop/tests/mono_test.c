/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>
_Static_assert(NVOICE==1,"combined instrument allocates one voice per native track");
static uint32_t sounding(void) {
    uint32_t n=0;for(uint32_t t=0;t<NTRK;t++) for(uint32_t v=0;v<NVOICE;v++) n+=trk[t].v[v].active!=0;
    return n;
}
int main(void) {
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();
    os_request=1;events_block(32);assert(sounding()==1 && trk[2].v[0].active);
    input_on(&trk[0],60,100);events_block(32);
    assert(sounding()==1 && trk[0].v[0].note==60 && !trk[2].v[0].active);
    input_on(&trk[0],64,100);input_on(&trk[0],67,100);events_block(32);
    assert(sounding()==1 && trk[0].v[0].note==67);
    uint32_t step=trk[2].seq_idx;
    trk[2].seq_pos=div_samples(on_division);events_block(32);
    assert(trk[2].seq_idx!=step && sounding()==1 && trk[0].v[0].note==67);
    input_off(&trk[0],67);assert(trk[0].v[0].note==64);
    input_off(&trk[0],64);assert(trk[0].v[0].note==60);
    input_off(&trk[0],60);trk[2].seq_pos=div_samples(on_division);events_block(32);
    assert(sounding()==1 && trk[2].v[0].active && !trk[0].v[0].active);
    input_on(&trk[0],trk[2].v[0].note,100);events_block(32);
    os_request=2;events_block(32);assert(sounding()==1 && trk[0].v[0].gate);
    input_off(&trk[0],trk[0].v[0].note);
    trk[0].p[P_VOICE]=V_UNISON;input_on(&trk[0],72,100);
    assert(trk[0].p[P_VOICE]==V_MONO && trk[0].v[0].vel==127);
    om_last_l=1000;om_last_r=-1000;om_switch=1;
    int32_t l[32]={0},r[32]={0};omni_mono_mix(l,r,32);
    assert(l[0]==1000 && r[0]==-1000 && l[31]==31 && r[31]==-31 && !om_ramp);
    puts("mono: real allocation, live priority, arp phase, same-pitch STOP and mono amplitude OK");
}
