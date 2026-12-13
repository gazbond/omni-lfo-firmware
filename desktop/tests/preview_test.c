/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise real FMini-1 panel events, not a parallel model of the UI. */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>

static void fframe(void) { host_ticks += 16000u; fm1_ms += 16u; fa_input(); }
static void fpress(uint32_t label)
{
    fm1_in.buttons |= 1u << panel.btn[label];
    host_pressed |= 1u << panel.btn[label];
    fframe();
    fm1_in.buttons &= ~(1u << panel.btn[label]);
    fframe();
}
static void fhold(uint32_t label)
{
    uint32_t i;
    fm1_in.buttons |= 1u << panel.btn[label];
    host_pressed |= 1u << panel.btn[label];
    for (i = 0; i < 52; i++) fframe();
    fm1_in.buttons &= ~(1u << panel.btn[label]);
    fframe();
}
static void fturn(uint32_t role, int32_t d)
{
    host_enc[panel.enc[role]] += d * panel.dir[role];
    fframe();
    host_ticks += 200000u;
}
static uint32_t step_label_pixels(void)
{
    ui.force=1;fa_draw();uint32_t hash=2166136261u;
    for(uint32_t y=121;y<130;y++) for(uint32_t x=22;x<218;x++)
        hash=(hash^host_screen[y*240+x])*16777619u;
    return hash;
}
static void dump(const char *dir, int n)
{
    char path[1024];
    uint32_t i;
    FILE *f;
    snprintf(path, sizeof path, "%s/fa_%d.ppm", dir, n);
    f = fopen(path, "wb"); assert(f);
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = swap16(host_screen[i]);
        uint8_t b[3] = {(uint8_t)((c >> 11) * 255u / 31u), (uint8_t)(((c >> 5) & 63u) * 255u / 63u), (uint8_t)((c & 31u) * 255u / 31u)};
        fwrite(b, 1, 3, f);
    }
    fclose(f);
}

int main(int argc,char **argv)
{
    const char *out=argc>1 ? argv[1] : ".";
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init(); fb_names_init(); fa_init(); os_init();
    {
        const uint8_t straight[]={0,1,2,3,6,7,8,9},triplet[]={11,4,5,12,10,13,14,15};
        song.g[G_BPM]=120;
        for(int i=0;i<8;i++) {
            int32_t error=(int32_t)(div_samples(triplet[i])*3)-(int32_t)(div_samples(straight[i])*2);
            assert(error>=-3 && error<=3);
        }
    }
    fpress(B_REC); assert(!fa_sq_rec && omni_page==OMNI_OFF);
    fpress(B_SEQ); assert(omni_page==OMNI_SEQ && !omni_view);
    fturn(EN_SELECT,8); assert(omni_cursor==16);
    fturn(EN_SELECT,1); assert(omni_cursor==17);
    fturn(EN_ALGO,-6); assert(os_length==2 && omni_store_dirty);
    fturn(EN_SELECT,1); assert(omni_slot==0 && omni_cursor==0);
    fturn(EN_SELECT,1); assert(omni_slot==1);
    ui.force=1; fa_draw();
    assert(host_screen[84u*240u+74u]==swap16(FA_CR)); /* Selected slot has a solid cream fill. */
    uint8_t first_degree=os_steps[0].degree;
    fturn(EN_K1,1); assert(os_steps[1].degree==6 && os_steps[0].degree==first_degree);
    fturn(EN_K1,-1);
    fturn(EN_SELECT,1); assert(omni_cursor==16);
    fturn(EN_ALGO,4); assert(os_start==1 && os_length==1 && omni_slot==1);
    fturn(EN_ALGO,-4); assert(!os_start);
    fturn(EN_SELECT,2); assert(omni_slot==0 && !omni_cursor);
    fturn(EN_K2,4); assert(os_steps[0].notes==7);
    fturn(EN_K2,-5); assert(os_steps[0].notes==2);
    fturn(EN_K2,1); assert(os_steps[0].notes==3);
    for(int i=1;i<=3;i++) { fturn(EN_K3,1); assert(os_steps[0].omit==i); }
    fturn(EN_K3,-3); assert(!os_steps[0].omit);
    fturn(EN_K4,-3); assert(os_steps[0].beats==1);
    fpress(B_SEQ); assert(omni_view==1);
    fturn(EN_SELECT,1); assert(omni_slot==1 && omni_cursor==0);
    fturn(EN_K1,1); assert(os_steps[1].inversion==1 && !os_steps[0].inversion);
    fturn(EN_K1,-1);
    fturn(EN_SELECT,1); assert(omni_slot==0 && omni_cursor==0);
    fturn(EN_K1,1); fturn(EN_K2,1);
    assert(os_steps[0].inversion==1 && os_steps[0].borrow);
    fturn(EN_ALGO,1); assert(omni_root_armed);
    ui.force=1; fa_draw(); dump(out,109);
    omni_keyboard(1u<<7); assert(!omni_root_armed);
    fturn(EN_ALGO,-1); assert(!os_steps[0].root_shift);
    fpress(B_REC); assert(!fa_sq_rec && omni_page==OMNI_SEQ && omni_view==1);
    ui.force=1; fa_draw(); dump(out,101);
    fpress(B_SEQ); assert(omni_view==2);
    fturn(EN_SELECT,-1); assert(omni_slot==1 && omni_cursor==0);
    fturn(EN_SELECT,-3); assert(omni_slot==0 && omni_cursor==0);
    ui.force=1; fa_draw(); dump(out,102);
    fpress(B_SEQ); assert(!omni_view); ui.force=1; fa_draw(); dump(out,100);
    fpress(B_PLAY);
#ifdef OMNI_FIRMWARE
    assert(transport_busy()); /* A queued start must also block flash writes. */
#endif
    events_block(32);
    assert(os_running && os_note_count==3 && trk[2].seq_n==1);
#ifdef OMNI_FIRMWARE
    assert(transport_busy()); /* Hardware must defer flash writes during Omni playback. */
#endif
    for(uint32_t i=0;i<NVOICE;i++) assert(!trk[1].v[i].gate); /* Harmony is silent. */
    assert(trk[2].seq_notes[0]==51); /* Borrow then inversion. */
    uint32_t builds=on_pattern_builds;
    events_block(32);
    assert(on_pattern_builds==builds); /* Unchanged harmony must not rebuild 64 steps each block. */
    /* Generated notes light the keyboard, fold octaves when needed, and clear at gate off. */
    uint32_t arp_keys=omni_sound_keys(); assert(arp_keys);
    for(uint32_t k=0;k<27;k++) if(arp_keys&(1u<<k)) assert(kb_map(&trk[0],k)%12==51%12);
    seq_release(&trk[2]); trk_all_off(&trk[2]); assert(!omni_sound_keys());
    on_low=60; events_block(32); assert(!trk[2].seq_n); /* Tightening limits releases excluded notes. */
    on_low=48;
    fpress(B_PLAY); events_block(32); assert(!os_running && !trk[2].seq_n);
    fpress(B_ARP); assert(omni_page==OMNI_ARP && !omni_view);
    fpress(B_REC); assert(!fa_sq_rec);
    {
        const uint8_t rates[]={0,11,1,4,2,5,3,12,6,10,7,13,8,14,9,15};
        fturn(EN_K2,-128);
        for(int i=0;i<16;i++) {
            char value[16]; omni_value(1,value);
            assert(on_division==rates[i] && value[0]);
            fturn(EN_K2,1);
        }
        assert(on_division==15); fturn(EN_K2,-11); assert(on_division==2);
    }
    {
        on_length=5;
        fturn(EN_SELECT,4); assert(omni_cursor==4);
        fturn(EN_SELECT,1); assert(omni_cursor==0);
        uint32_t on_label=step_label_pixels();
        fturn(EN_ALGO,-1); assert(on_step_mode[0]==1); /* OFF */
        uint32_t off_label=step_label_pixels();assert(off_label!=on_label);
        fturn(EN_ALGO,2); assert(on_step_mode[0]==2); /* HOLD */
        assert(step_label_pixels()!=off_label);
        fturn(EN_K1,-4); assert(on_length==1 && omni_cursor==0);
        fturn(EN_ALGO,-1); assert(on_step_mode[0]==0); /* ON */
        on_length=16;
    }
    fpress(B_ARP); assert(omni_view==1);
    fturn(EN_K3,127); assert(on_low==on_high);
    fturn(EN_K4,-127); assert(on_high==on_low);
    fturn(EN_K3,-127); assert(on_low==0);
    fturn(EN_K4,127); assert(on_high==127);
    on_low=48; on_high=72;
    ui.force=1; fa_draw(); dump(out,104);
    fpress(B_ARP); assert(omni_view==2);
    fturn(EN_K3,1); assert(on_source);
    fpress(B_REC); assert(fa_sq_rec);
    input_on(&trk[0],60,100); input_off(&trk[0],60);
    input_on(&trk[0],67,100); input_off(&trk[0],67);
    assert(fa_sq_cur==2 && trk[0].step[0].note[0]==60 && trk[0].step[1].note[0]==67);
    fturn(EN_SELECT,1); assert(fa_sq_cur==3 && !trk[0].step[2].n);
    fturn(EN_SELECT,-1); assert(fa_sq_cur==2);
    fpress(B_REC); assert(!fa_sq_rec);
    on_low=on_high=1; /* ORIGINAL ignores note limits too. */
    os_steps[0].mode=OS_REST; os_key=11; os_minor=1; os_transpose=12;
    fpress(B_PLAY); events_block(32);
    assert(!os_note_count && trk[2].seq_n==1 && trk[2].seq_notes[0]==60);
    assert(!memcmp(fmini_patch[2],fmini_patch[0],FG_SIZE));
    input_on(&trk[0],60,100);
    fpress(B_PLAY); events_block(32); assert(!trk[2].seq_n && trk[0].v[0].gate);
    input_off(&trk[0],60);
    fpress(B_REC); assert(fa_sq_rec);
    fpress(B_PLAY); events_block(32);
    trk[2].seq_idx=1; trk[2].seq_pos=1000; on_length=1;
    fturn(EN_K3,-1); assert(!on_source && !fa_sq_rec);
    events_block(32); assert(trk[2].seq_pos>=1031 && trk[2].seq_pos<=1032 && !trk[2].seq_n); /* Fractional clock correction is at most one sample. */
    fpress(B_PLAY); events_block(32);
    fturn(EN_K3,1); fpress(B_REC); assert(fa_sq_rec);
    fpress(B_HOME); assert(!omni_page && !fa_sq_rec);
    fpress(B_REC); assert(!fa_sq_rec);
    fpress(B_ARP); fpress(B_ARP); fpress(B_ARP); fturn(EN_K3,1);
    fhold(B_REC); for(uint32_t i=0;i<NSTEP;i++) assert(!trk[0].step[i].n);
    ui.force=1; fa_draw(); dump(out,105);
    fpress(B_ARP); assert(!omni_view); ui.force=1; fa_draw(); dump(out,103);
    /* Loop reset/continue walks a three-tone pool across five-event patterns. */
    on_source=0; on_length=5; on_order=0; on_low=48; on_high=55;
    os_key=os_minor=0; os_transpose=0; os_set_length(1);
    os_steps[0]=(os_step_t){0,16,3,OS_PLAY,0,0,0,OS_ARP_ADAPT,0};
    for(int continuing=0;continuing<2;continuing++) {
        on_loop_continue=continuing; os_request=1; events_block(32);
        const uint8_t reset[]={48,52,55,48,52,48,52};
        const uint8_t carry[]={48,52,55,48,52,55,48};
        for(int j=0;j<7;j++) {
            assert(trk[2].seq_notes[0]==(continuing ? carry[j] : reset[j]));
            uint32_t before=on_triggers;
            while(on_triggers==before) events_block(32);
        }
    }
    /* A slot entry is distinct from an edit revision, even with one slot. */
    for(int mode=0;mode<3;mode++) {
        os_request=1; events_block(32);
        on_low=48; on_high=72;
        for(int j=0;j<2;j++) { uint32_t before=on_triggers; while(on_triggers==before) events_block(32); }
        os_steps[0].arp=mode;
        trk[2].seq_idx=3; trk[2].seq_pos=1000;
        os_steps[0].degree=4; os_enter(); events_block(32);
        if(mode==OS_ARP_RESET) assert(trk[2].seq_idx==0 && trk[2].seq_notes[0]==55);
        else {
            assert(trk[2].seq_idx==3 && trk[2].seq_pos==1032);
            uint32_t before=on_triggers;
            while(on_triggers==before) events_block(32);
            assert(trk[2].seq_notes[0]%12==(mode==OS_ARP_CONTINUE ? 0 : 7));
        }
        os_steps[0].degree=0;
    }
    /* HOLD retains CONTINUE's captured pitches; REST mutes without losing them. */
    os_steps[0].arp=OS_ARP_ADAPT; os_steps[0].degree=0;
    os_request=1; events_block(32);
    os_steps[0].arp=OS_ARP_CONTINUE; os_steps[0].degree=4; os_enter(); events_block(32);
    os_steps[0].mode=OS_TIE; os_enter(); events_block(32);
    assert(on_pool[0]==48);
    os_steps[0].mode=OS_REST; os_enter(); events_block(32); assert(!trk[2].seq_n);
    os_steps[0].mode=OS_PLAY; os_enter(); events_block(32); assert(on_pool[0]==48);
    /* Single-event patterns still advance the walk when LOOP is CONTINUE. */
    on_length=1; on_loop_continue=1; on_low=48; on_high=55;
    os_steps[0].degree=0; os_request=1; events_block(32);
    for(int j=0;j<4;j++) {
        assert((trk[2].seq_notes[0]==(uint8_t[]){48,52,55,48}[j]));
        uint32_t before=on_triggers; while(on_triggers==before) events_block(32);
    }
    on_source=1; os_steps[0].arp=OS_ARP_RESET;
    trk[2].seq_idx=1; trk[2].seq_pos=1000; os_enter(); events_block(32);
    assert(trk[2].seq_pos==1032); /* ORIGINAL ignores chord reset. */
    on_source=0;
    os_request=2; events_block(32);
    os_steps[0].arp=OS_ARP_ADAPT;
    omni_open(OMNI_SEQ);
    fpress(B_SEQ); assert(omni_view==1);
    fturn(EN_K4,1); assert(os_steps[omni_slot].arp==OS_ARP_RESET && os_steps[1].arp==OS_ARP_ADAPT);
    ui.force=1; fa_draw(); dump(out,108);
    fturn(EN_K4,1); assert(os_steps[omni_slot].arp==OS_ARP_CONTINUE);
    ui.force=1; fa_draw(); dump(out,106);
    fpress(B_SEQ); assert(omni_view==2); fpress(B_SEQ); assert(omni_view==0);
    omni_open(OMNI_ARP); fpress(B_ARP); fpress(B_ARP);
    fturn(EN_K4,-1); assert(!on_loop_continue);
    ui.force=1; fa_draw(); dump(out,110);
    fturn(EN_SELECT,3); assert(omni_cursor==3);
    fturn(EN_ALGO,1); assert(on_loop_continue);
    ui.force=1; fa_draw(); dump(out,107);
    omni_open(OMNI_ARP); fpress(B_ARP); assert(omni_view==1);
    fhold(B_HOME); assert(omni_page==OMNI_DRUMS && od_editing && !fa_sq_rec);
    fturn(EN_ALGO,1); fturn(EN_SELECT,8); assert(od_lane_selected==1 && od_slot_selected==8);
    fturn(EN_K1,1); assert(od_lanes[1].mask&(1u<<8));
    fturn(EN_K2,-20); uint8_t level=od_lanes[1].level;
    fturn(EN_PRESET,200);assert(od_balance==128 && od_lanes[1].level==level);
    fturn(EN_PRESET,-300);assert(od_balance==0);
    fturn(EN_PRESET,16);assert(od_balance==64);
    od_lanes[0].mask=0x1111;od_lanes[2].mask=0x4400;od_lanes[3].mask=0xAAAA;
    uint16_t other=od_lanes[0].mask;
    fpress(B_REC); assert(od_lanes[1].mask && od_lanes[0].mask==other && od_lanes[1].level==level && !fa_sq_rec);
    uint16_t random_mask=od_lanes[1].mask; fhold(B_REC); assert(!fa_sq_rec && od_lanes[1].mask!=random_mask);
    omni_keyboard(1u<<0); assert(od_slot_selected==0);
    ui.force=1; fa_draw(); dump(out,111);
    fhold(B_HOME); assert(omni_page==OMNI_ARP && omni_view==1 && !od_editing);
    fhold(B_HOME); assert(omni_page==OMNI_DRUMS);
    fpress(B_HOME); assert(omni_page==OMNI_OFF && !od_editing);
    fhold(B_HOME); fpress(B_SEQ); assert(omni_page==OMNI_SEQ && !omni_view && !od_editing);
    omni_open(OMNI_ARP);on_source=1;trk[0].p[P_SLEN]=3;
    trk[0].step[0]=(step_t){0};trk[0].step[0].time=ST_NOTE;
    trk[0].step[0].n=1;trk[0].step[0].note[0]=67;
    fturn(EN_ALGO,-1);assert(trk[0].step[0].time==ST_REST);
    fturn(EN_ALGO,1);assert(trk[0].step[0].time==ST_NOTE && trk[0].step[0].note[0]==67);
    fturn(EN_ALGO,1);assert(trk[0].step[0].time==ST_TIE);
    trk[0].p[P_SLEN]=16;omni_cursor=15;
    fpress(B_REC);assert(fa_sq_rec);
    input_on(&trk[0],64,100);input_off(&trk[0],64);
    fpress(B_REC);assert(!fa_sq_rec && trk[0].p[P_SLEN]==1 && omni_cursor==0);
    fturn(EN_ALGO,-1);assert(trk[0].step[0].time==ST_REST && !trk[0].step[15].n);
    /* Native scheduler keeps the preceding gate across HOLD, then OFF releases it. */
    on_source=0;on_length=3;on_step_mode[0]=0;on_step_mode[1]=2;on_step_mode[2]=1;
    os_steps[0].mode=OS_PLAY;os_steps[0].arp=OS_ARP_ADAPT;
    on_low=48;on_high=72;on_gate=16;on_division=3;
    os_request=1;events_block(32);
    assert(trk[2].seq_n==1 && trk[2].seq_hold);
    uint8_t pitch=trk[2].seq_notes[0];
    for(int i=0;i<1000 && trk[2].seq_idx==0;i++) events_block(32);
    assert(trk[2].seq_idx==1 && trk[2].seq_n==1 && trk[2].seq_notes[0]==pitch);
    for(int i=0;i<1000 && trk[2].seq_idx==1;i++) events_block(32);
    assert(trk[2].seq_idx==2 && !trk[2].seq_n);
    memset(on_step_mode,0,sizeof on_step_mode);
    os_request=2; events_block(32);
    omni_open(OMNI_SEQ); os_set_length(8); os_set_start(4); omni_slot=4; omni_cursor=16;
    os_steps[4].notes=7; os_steps[4].omit=3;
    ui.force=1; fa_draw(); dump(out,112);
    puts("panel: six views, arp loop/chord behavior, silent chords, native recording/rest/back/clear, source isolation and STOP OK");
    return 0;
}
