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

int main(int argc, char **argv)
{
    uint32_t i;
    const char *out = argc > 1 ? argv[1] : ".";
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    panel_init();
    fb_names_init();
    fa_init();
    {
        char name[32]; os_init();
        os_steps[0].degree=6; os_steps[0].notes=4;
        omni_chord_name(0,name); assert(!strcmp(name,"Bm7b5"));
        os_steps[0].degree=0; os_steps[0].notes=3;
        omni_open(OMNI_BUILD);
        omni_turn(0,1); omni_turn(1,1);
        omni_chord_name(2,name); assert(!strcmp(name,"G7"));
        omni_turn(7,1); assert(omni_root_armed);
        omni_keyboard(1u<<7); assert(!omni_root_armed && os_steps[2].root_shift);
        omni_turn(8,1); assert(!os_steps[2].root_shift);
        omni_turn(6,1); omni_chord_name(2,name); assert(!strcmp(name,"Gm7"));
        omni_turn(6,-1); omni_chord_name(2,name); assert(!strcmp(name,"G7"));
        omni_turn(5,2); assert(os_steps[2].inversion==2);
        omni_chord_name(2,name); assert(!strcmp(name,"G7"));
        omni_turn(1,-1); assert(os_steps[2].inversion==2);
        omni_turn(5,100); assert(os_steps[2].inversion==2);
        omni_turn(5,-100); assert(os_steps[2].inversion==0);
        omni_turn(1,1);
        omni_open(OMNI_HARMONY); omni_turn(0,2);
        omni_chord_name(2,name); assert(!strcmp(name,"A7"));
        omni_turn(1,1); omni_chord_name(2,name); assert(!strcmp(name,"Am7"));
        omni_turn(2,2); omni_chord_name(2,name); assert(!strcmp(name,"Bm7"));
        for(int key=0;key<12;key++) for(int minor=0;minor<2;minor++)
            for(int degree=0;degree<7;degree++) for(int size=3;size<=6;size++) {
                os_key=(uint8_t)key; os_minor=(uint8_t)minor; os_transpose=0;
                os_steps[0].degree=(uint8_t)degree; os_steps[0].notes=(uint8_t)size;
                omni_chord_name(0,name);
                char top[32],bottom[32],combined[64];
                omni_slot_wrap(name,top,bottom);
                assert(text_w(&AF_X,top)<=43 && text_w(&AF_X,bottom)<=43);
                strcpy(combined,top); strcat(combined,bottom);
                assert(!strcmp(name,combined)); /* No part of a long symbol is lost. */
            }
        os_key=os_minor=0; os_transpose=0;
        omni_harmony[0]=omni_harmony[1]=omni_harmony[2]=0;
        os_steps[0]=(os_step_t){0,4,3,OS_PLAY,0,0,0};
        os_steps[2]=(os_step_t){3,4,3,OS_PLAY,0,0,0};
        omni_open(OMNI_OFF);
    }
    TSEL->p[P_AMODE] = 0;
    fpress(B_ARP);
    /* The new ARP destination must never enable the old arpeggiator. */
    assert(!TSEL->p[P_AMODE] && !fa_ar);
    fpress(B_SEQ);
    assert(!fa_sq && !fa_sc && !song.playing && !transport_req);
    assert(omni_cursor==2);
    fturn(EN_SELECT,1); assert(omni_seq[0]==4);
    {
        int degree=os_steps[3].degree;
        fturn(EN_ALGO,1); assert(os_steps[3].degree==degree+1);
        assert(omni_seq[0]==4 && omni_cursor==3);
    }
    fturn(EN_SELECT,-1); assert(omni_seq[0]==3);
    fturn(EN_SELECT,5); assert(omni_cursor==7 && omni_seq[0]==8);
    fturn(EN_SELECT,1); assert(omni_cursor==0 && omni_seq[0]==1);
    fturn(EN_SELECT,2); assert(omni_cursor==2 && omni_seq[0]==3);
    fpress(B_SEQ); assert(omni_seq_view==1 && omni_cursor==17);
    fturn(EN_SELECT,2); assert(omni_cursor==20 && omni_seq[0]==3);
    {
        int notes=os_steps[2].notes;
        fturn(EN_ALGO,1); assert(os_steps[2].notes==notes+1);
        fturn(EN_ALGO,-1);
    }
    fpress(B_SEQ); assert(omni_seq_view==2 && omni_cursor==16);
    fturn(EN_SELECT,3); assert(omni_cursor==22 && omni_seq[0]==3);
    fpress(B_SEQ); assert(!omni_seq_view && omni_cursor==2);
    fturn(EN_K1,-128);
    assert(os_chord_level==0 && omni_seq[0]==3);
    fturn(EN_K1,128);
    assert(os_chord_level==100);
    fpress(B_PLAY);
    events_block(32); /* PLAY now schedules a poly chord, not only a screen. */
    {
        uint32_t gates = 0;
        for (i = 0; i < NVOICE; i++) gates += trk[1].v[i].gate != 0;
        assert(gates == 3);
        fturn(EN_K1,-128); events_block(32);
        assert(trk[1].p[P_LEVEL]==0 && trk[2].p[P_LEVEL]>0 && os_note_count==3);
        fturn(EN_K1,128); events_block(32);
        assert(trk[1].p[P_LEVEL]>0);
        assert(trk[2].v[0].gate); /* Mono harp starts automatically with PLAY. */
        assert(!memcmp(fmini_patch[2],fmini_patch[0],FG_SIZE));
    }
    fpress(B_PLAY);
    events_block(32);
    fpress(B_PLAY); events_block(32);
    assert(os_running);
    {
        uint8_t patch[FG_SIZE]; memcpy(patch,fmini_patch[0],FG_SIZE);
        fmini_set_patch(0,FMINI_FACTORY[1]);
        TSEL->p[P_E0]=57; TSEL->p[P_ATK]=9;
        panic_req |= 1u; events_block(32);
        assert(os_running);
        for(int part=1;part<=2;part++) {
            assert(!memcmp(fmini_patch[part],fmini_patch[0],FG_SIZE));
            assert(trk[part].p[P_E0]==57 && trk[part].p[P_ATK]==9);
        }
        assert(trk[1].p[P_VOICE]==V_POLY && trk[2].p[P_VOICE]==V_MONO);
        fmini_set_patch(0,patch);
    }
    panic_req |= 2u; events_block(32);
    assert(!os_running && !os_note_count);
    fpress(B_REC);
    assert(!fa_sq_rec && !song.playing && !transport_req);
#ifdef OMNI_PREVIEW_H
    assert(omni_page == OMNI_BUILD);
    {
        int old=omni_seq[0];
        fturn(EN_K3,1); assert(omni_seq[0]==old+1);
        fturn(EN_K4,1); assert(os_steps[omni_seq[0]-1].mode==OS_REST);
        fturn(EN_K4,-1); assert(os_steps[omni_seq[0]-1].mode==OS_PLAY);
        fturn(EN_K3,-1); assert(omni_seq[0]==old);
    }
    fpress(B_SEQ);
    assert(omni_page == OMNI_SEQ);
    fturn(EN_K4, -100);
    assert(omni_seq[3] == 1 && omni_seq[0] == 1);
    fturn(EN_K4, 100);
    assert(omni_seq[3] == 16);
    {
        int16_t params[P_COUNT];
        uint8_t patch[FG_SIZE];
        memcpy(params, TSEL->p, sizeof params);
        memcpy(patch, fmini_patch[0], sizeof patch);
        for (i = 0; i < 4; i++) fturn(EN_K1 + i, 1);
        assert(!memcmp(params, TSEL->p, sizeof params));
        assert(!memcmp(patch, fmini_patch[0], sizeof patch));
    }
    ui.force = 1; fa_draw(); dump(out, 100);
    fpress(B_SEQ); fturn(EN_SELECT,2);
    for(int option=0;option<12;option++) {
        char label[32]; omni_seq_option(option,label);
        assert(label[0] && text_w(&AF_X,label)<=94);
    }
    ui.force=1; fa_draw(); dump(out,104);
    fpress(B_SEQ); fpress(B_SEQ);
    fpress(B_ARP);
    assert(omni_page == OMNI_HARP);
    fturn(EN_K1, 1000); assert(omni_harp[0] == 100);
    fturn(EN_K1, -1000); assert(omni_harp[0] == 0);
    ui.force = 1; fa_draw(); dump(out, 101);
    fpress(B_REC); assert(omni_page == OMNI_BUILD);
    {
        int slot=omni_seq[0];
        fpress(B_REC); assert(omni_page==OMNI_SEQ && omni_seq_view==1 && omni_seq[0]==slot);
        fpress(B_REC); assert(omni_page==OMNI_BUILD && omni_seq[0]==slot);
    }
    assert(omni_return == OMNI_SEQ); /* REC returned through slot options. */
    ui.force = 1; fa_draw(); dump(out, 102);
    fpress(B_SEQ);
    fpress(B_SEQ); fpress(B_SEQ); fturn(EN_SELECT,4); fturn(EN_ALGO,1);
    assert(omni_page == OMNI_HARMONY);
    ui.force = 1; fa_draw(); dump(out, 103);
    fpress(B_HOME); assert(omni_page == OMNI_OFF);
    fpress(B_ARP); fhold(B_ARP);
    assert(!TSEL->p[P_AHOLD] && !fa_ar && !fa_sq);
    fpress(B_HOME);
    fturn(EN_K1, 1); /* Normal FMini-1 sound controls remain reachable. */
#endif
    puts("desktop preview panel tests: ok");
    return 0;
}
