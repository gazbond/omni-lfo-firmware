/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>

static int32_t render_peak(uint32_t blocks)
{
    int32_t peak=0;
    for(uint32_t b=0;b<blocks;b++) {
        int32_t out[CTL*2];mix_block(out,CTL);
        for(uint32_t i=0;i<CTL*2;i++) if(abs(out[i])>peak) peak=abs(out[i]);
    }
    return peak;
}
int main(void)
{
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();song.master_q12=4096;
    fa_preset(2);render_peak(100); /* Finish initial engine/keyboard setup. */
    for(uint32_t k=0;k<4;k++) fmg_turn(6,k,-128,EN_K1+k);
    assert(!trk[0].p[P_REV] && !trk[0].p[P_DLY] && !trk[0].p[P_CHOR] && !trk[0].p[P_DIST]);
    trk[0].p[P_AMODE]=0;input_on(&trk[0],60,100);
    assert(render_peak(400)>100); /* All FX at zero must retain LIVE dry audio. */
    input_off(&trk[0],60);render_peak(1500);
    os_request=1;assert(render_peak(400)>100); /* And generated dry audio. */
    os_request=2;render_peak(1500);
    song.g[G_DTIME]=7;song.g[G_DRREV]=2;song.g[G_BPM]=120;
    fa_tap_t=100;fm1_ms=600;fa_tap();
    assert(song.g[G_DRREV]==0 && delay_samples()==FS/2); /* 500 ms = quarter note. */
    /* A tempo drop must select a fitting synced time, not disable the delay. */
    os_bpm=80;song.g[G_DRREV]=6;song.g[G_BPM]=120;
    events_block(CTL);omni_preview_input(0);
    assert(dly_fits() && song.g[G_DRREV]==10); /* 1/2T at 80 BPM fits: 1 second. */
    memset(&fx,0,sizeof fx);memset(dly_buf,0,sizeof dly_buf);
    song.g[G_DMIX]=127;song.g[G_DFDBK]=0;trk[0].p[P_DLY]=100;
    uint32_t first=UINT32_MAX;int32_t echo_peak=0;
    for(uint32_t b=0;b<4000;b++) {
        int32_t zero[CTL]={0},input[CTL]={0},echo[CTL];
        if(!b) input[0]=12000;
        fx_buses(zero,input,zero,echo,CTL);
        for(uint32_t i=0;i<CTL;i++) if(echo[i]) {
            if(first==UINT32_MAX) first=b*CTL+i;
            if(abs(echo[i])>echo_peak) echo_peak=abs(echo[i]);
        }
    }
    assert(echo_peak>100 && first>=FS-CTL && first<=FS+CTL);
    printf("FX routing: live and arp dry audio with all four FX down; synced TAP and slow-tempo delay recovery OK\n");
}
