/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>
static unsigned arp,drums,chords,off;
static uint8_t held[3][128];
static void drain(void) {
    while(mo_r!=mo_w) {
        unsigned p=midi_out_q[mo_r++%MQ],st=(p>>8)&255,note=(p>>16)&127;
        assert(st==0x90 || st==0x99 || st==0x80 || st==0x89 || st==0x91 || st==0x81);
        unsigned channel=(st&15)==9 ? 1 : (st&15)==1 ? 2 : 0;
        if((st&0xf0)==0x90) {
            assert(!held[channel][note]);held[channel][note]=1;
            if(channel==2) chords++;
            else if(channel==1) {assert(note==36||note==38||note==45||note==82);drums++;}
            else arp++;
        } else {assert(held[channel][note]);held[channel][note]=0;off++;}
    }
}
static void released(void) {
    drain();
    for(unsigned c=0;c<3;c++) for(unsigned n=0;n<128;n++) assert(!held[c][n]);
}
static void wire(unsigned status,unsigned cin) {
    const uint8_t packet[4]={(uint8_t)cin,(uint8_t)status,0,0};
    assert(ep1_take(packet,sizeof packet));
}
static void message(unsigned status) {
    wire(status,5);
    events_block(32);
}
int main(void) {
    for(unsigned i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();
    usb.config=1; mo_r=mo_w;
    on_length=4;on_division=2;
    for(unsigned i=0;i<4;i++) od_lanes[i].mask=0xffff;
    message(0xFA);
    fa_input();
    assert(song.g[G_CLOCK]==1 && fa_clk==1 && os_running);
    midi_enqueue(0xFu|0xFCu<<8,2u);events_block(32);assert(os_running);
    uint64_t pulse_phase=(uint64_t)FS*60;
    unsigned arp_block=0,drum_block=0;
    for(unsigned block=0;block<FS*90/32;block++) {
        unsigned before_arp=on_triggers,before_drum=od_hits[0];
        unsigned bpm=block<FS*3/32 ? 120 : block<FS*6/32 ? 90 : 173;
        fm1_ms=(uint64_t)block*32*1000/FS;
        if(pulse_phase>=(uint64_t)FS*60) {
            wire(0xF8u,block&1 ? 0xFu : 5u);pulse_phase-=(uint64_t)FS*60;
        }
        pulse_phase+=(uint64_t)32*bpm*24;
        events_block(32);
        if(!(block%22)) fa_input(); /* Hardware runs the panel loop between audio blocks. */
        drain();
        if(on_triggers!=before_arp) arp_block=block;
        if(od_hits[0]!=before_drum) drum_block=block;
        assert(abs((int)on_triggers-(int)od_hits[0])<=1);
        if(on_triggers==od_hits[0]) assert(abs((int)arp_block-(int)drum_block)<=2);
        assert(!trk[0].seq_n && !trk[1].seq_n && !trk[3].seq_n);
    }
    assert(arp>10 && drums>80 && off>80);
    assert(os_bpm>=172 && os_bpm<=174);
    message(0xFC);assert(!os_running);released();
    unsigned step=od_step,trigger=on_triggers;
    for(unsigned i=0;i<100;i++) {fm1_ms++;events_block(32);}
    assert(od_step==step && on_triggers==trigger);
    message(0xFB);assert(os_running && os_playhead==0 && od_step==0);drain();
    fm1_ms+=501;events_block(32);assert(!os_running);released();
    /* Lost clock never silently falls back to the internal tempo. */
    trigger=on_triggers;
    for(unsigned i=0;i<100;i++) {fm1_ms++;events_block(32);}
    assert(on_triggers==trigger);
    /* A full USB queue must retry offs before admitting another arp note. */
    omni_seq_on(&trk[2],60,100);drain();assert(held[0][60]);
    mo_w=mo_r+MQ;
    omni_seq_off(&trk[2],60);
    omni_seq_on(&trk[2],62,100);
    assert(omni_midi_note==60 && omni_midi_release);
    mo_r=mo_w; /* host drains the unrelated queued traffic */
    omni_midi_poll(32,1);released();assert(omni_midi_note==128);
    omni_midi_drum(0);drain();assert(held[1][36]);
    mo_w=mo_r+MQ;omni_midi_poll(FS,0);
    assert(omni_drum_active[0] && !omni_drum_gate[0]);
    mo_r=mo_w;omni_midi_poll(32,0);released();
    /* ORIGINAL takes also use channel 1, without waking the hidden native track. */
    on_source=1;trk[0].p[P_SLEN]=1;
    memset(&trk[0].step[0],0,sizeof trk[0].step[0]);
    trk[0].step[0].time=ST_NOTE;trk[0].step[0].n=1;
    trk[0].step[0].note[0]=69;trk[0].step[0].vel=73;
    message(0xFA);drain();assert(held[0][69] && !trk[0].seq_n);
    message(0xFC);released();
    /* Block harmony uses channel 2 only, independently of arp source. */
    song.g[G_CLOCK]=0;fa_clk=0; on_source=0;os_bpm=120;
    os_set_start(0);os_set_length(3);
    for(unsigned i=0;i<3;i++) os_steps[i]=(os_step_t){0,1,3,OS_PLAY,0,0,0,OS_ARP_ADAPT,0};
    os_request=1;events_block(32);drain();
    assert(held[2][48] && held[2][52] && held[2][55]);
    for(unsigned i=0;i<NVOICE;i++) assert(!trk[1].v[i].gate);
    mo_w=mo_r+MQ;os_steps[0].borrow=1;os_enter();events_block(32);
    assert(held[2][52]); /* Queue congestion cannot lose ownership of old notes. */
    mo_r=mo_w;events_block(32);drain();
    assert(!held[2][52] && held[2][51] && held[2][48]);
    unsigned before=chords;
    os_steps[1].mode=OS_TIE;os_playhead=1;os_enter();events_block(32);drain();
    assert(chords==before && held[2][48]);
    os_steps[2].mode=OS_REST;os_playhead=2;os_enter();events_block(32);drain();
    for(unsigned i=0;i<128;i++) assert(!held[2][i]);
    os_steps[0].notes=7;os_steps[0].omit=3;
    os_request=1;events_block(32);drain();assert(held[2][48] && !held[2][52] && !held[2][55] && held[2][69]);
    mo_w=mo_r+MQ;os_request=2;events_block(32);
    mo_r=mo_w;events_block(32);released();
    assert(chords>10);
    puts("midi: USB transport, clock, channel 1 arp, channel 2 block chords, channel 10 drums, HOLD/REST, queue recovery and stop OK");
}
