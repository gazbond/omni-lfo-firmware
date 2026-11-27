/* SPDX-License-Identifier: GPL-3.0-only
 * Desktop chord-sequence and automatic harp UI; manual note editing is pending.
 * Included inside FMini-1's app to reuse its actual fonts and drawing primitives. */
#ifndef OMNI_PREVIEW_H
#define OMNI_PREVIEW_H
#include "omni_sequence.h"
enum { OMNI_OFF, OMNI_SEQ, OMNI_HARP, OMNI_BUILD, OMNI_HARMONY };
static uint8_t omni_root_armed;
static uint8_t omni_seq_view; /* 0 grid, 1 slot options, 2 global options */
static const uint8_t OMNI_SLOT_FOCUS[]={17,18,20,23,26,27,25};
static const uint8_t OMNI_GLOBAL_FOCUS[]={16,19,21,22,24};
static uint8_t omni_page, omni_return = OMNI_SEQ, omni_cursor;
static int16_t omni_seq[4] = {3, 3, 4, 8};
#define omni_harp oh_controls
static int16_t omni_builder[4] = {0, 2, 67, 0};
static int16_t omni_harmony[4] = {0, 0, 0, 0};
static const char *const OMNI_DEG[] = {"I", "ii", "iii", "IV", "V", "vi", "vii"};
static const char *const OMNI_KEY[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const OMNI_SHAPE[] = {"TRI", "SINE", "UP", "DOWN"};
static const char *const OMNI_HARP_MODE[]={"LFO","GLISS","BISB"};
static const char *const OMNI_RATE[] = {"1/8", "1/4", "1/2", "1 BAR", "2 BAR", "4 BAR"};
static const char *const OMNI_SIZE[] = {"TRIAD", "7TH", "9TH", "11TH"};
static const char *const OMNI_MODE[] = {"PLAY", "REST", "TIE"};
static void omni_sync_step(void)
{
    os_init();
    omni_seq[1] = os_steps[omni_seq[0]-1].degree;
    omni_seq[2] = os_steps[omni_seq[0]-1].beats;
    omni_builder[0]=omni_seq[1];
    omni_builder[1]=os_steps[omni_seq[0]-1].notes-3;
    omni_builder[2]=omni_seq[0];
    omni_builder[3]=os_steps[omni_seq[0]-1].mode;
}
static void omni_chord_name(uint32_t index, char *b)
{
    uint8_t notes[6];
    os_step_t *s = &os_steps[index];
    if (s->mode != OS_PLAY) { str_cpy(b, OMNI_MODE[s->mode], 16); return; }
    os_step_t root=*s; root.inversion=0;
    if (!os_resolve(&root, notes)) { str_cpy(b,"-",2); return; }
    str_cpy(b, OMNI_KEY[notes[0]%12],16);
    if(s->notes==3) {
        if(notes[2]-notes[0]==6) str_cpy(b+str_len(b),notes[1]-notes[0]==3 ? "dim" : "b5",4);
        else if(notes[1]-notes[0]==3) str_cpy(b+str_len(b),"m",2);
        return;
    }
    if(notes[1]-notes[0]==3) str_cpy(b+str_len(b),"m",2);
    if(notes[3]-notes[0]==11) str_cpy(b+str_len(b),"maj",4);
    {
        uint32_t extension=7;
        if(s->notes>=5 && notes[4]-notes[0]==14) extension=9;
        if(s->notes==6 && notes[5]-notes[0]==17) extension=11;
        fmt_int(b+str_len(b),(int32_t)extension);
    }
    if(notes[2]-notes[0]==6) str_cpy(b+str_len(b),"b5",3);
    if(s->notes>=5 && notes[4]-notes[0]==13) str_cpy(b+str_len(b),"b9",3);
    if(s->notes>=5 && notes[4]-notes[0]==15) str_cpy(b+str_len(b),"#9",3);
    if(s->notes==6 && notes[5]-notes[0]==18) str_cpy(b+str_len(b),"#11",4);
}
/* Keep complete altered chord symbols visible within a 47-pixel slot. */
static void omni_slot_wrap(const char *name, char *top, char *bottom)
{
    uint32_t split=0, i;
    str_cpy(top,name,32); bottom[0]=0;
    if(text_w(&AF_X,name)<=43) return;
    for(i=2;name[i];i++) if(name[i]=='b' || name[i]=='#') { split=i; break; }
    if(!split) split=name[1]=='b' || name[1]=='#' ? 2 : 1;
    str_cpy(top,name,split+1); str_cpy(bottom,name+split,32);
}

static void omni_open(uint8_t page)
{
    if ((page == OMNI_BUILD || page == OMNI_HARMONY) &&
        (omni_page == OMNI_SEQ || omni_page == OMNI_HARP)) omni_return = omni_page;
    omni_page = page; omni_cursor = 0; omni_root_armed=0;
    fa_sv = fa_ar = fa_sq = fa_sc = fa_sq_rec = fa_tp = fmg_fx = 0;
    fa_arp_down = fa_seq_down = fa_rec_down = 0;
    fa_pp_until = fa_cpu_until = fa_msg_until = 0;
    fa_gl_close();
    omni_sync_step();
    if(page==OMNI_SEQ) { omni_seq_view=0; omni_cursor=(uint8_t)(omni_seq[0]-1); }
    ui.force = 1;
}

static void omni_turn(uint32_t row, int32_t s)
{
    s=clamp(s,-128,128);
    int16_t *v = omni_page == OMNI_SEQ ? omni_seq : omni_page == OMNI_HARP ? omni_harp :
                 omni_page == OMNI_BUILD ? omni_builder : omni_harmony;
    static const int16_t lo[4][4] = {{1,0,1,1}, {0,0,0,0}, {0,0,0,0}, {0,0,-12,0}};
    static const int16_t hi[4][4] = {{16,6,16,16}, {100,100,5,3}, {6,3,127,4}, {11,1,12,1}};
    if(omni_page==OMNI_SEQ && row==0) {
        os_chord_level=(uint8_t)clamp(os_chord_level+s,0,100);
        omni_cursor=0; ui.force=1; return;
    }
    if((omni_page==OMNI_SEQ && row==9) || (omni_page==OMNI_BUILD && row==2)) {
        omni_seq[0]=(int16_t)clamp(omni_seq[0]+s,1,omni_seq[3]);
        omni_sync_step(); omni_cursor=(uint8_t)row; ui.force=1; return;
    }
    if(omni_page==OMNI_BUILD && row==7) { omni_root_armed=s>0; ui.force=1; return; }
    if(omni_page==OMNI_BUILD && row==8) { os_steps[omni_seq[0]-1].root_shift=0; omni_root_armed=0; ui.force=1; return; }
    if((omni_page==OMNI_SEQ && row==12) || (omni_page==OMNI_BUILD && row==6)) {
        os_step_t *step=&os_steps[omni_seq[0]-1];
        step->borrow=(uint8_t)clamp(step->borrow+s,0,1); ui.force=1; return;
    }
    if((omni_page==OMNI_SEQ && row==11) || (omni_page==OMNI_BUILD && row==5)) {
        os_step_t *step=&os_steps[omni_seq[0]-1];
        step->inversion=(uint8_t)clamp(step->inversion+s,0,step->notes-1);
        ui.force=1; return;
    }
    if(omni_page==OMNI_BUILD && row==3) {
        os_step_t *step=&os_steps[omni_seq[0]-1];
        step->mode=(uint8_t)clamp(step->mode+s,0,2);
        omni_sync_step(); omni_cursor=3; ui.force=1; return;
    }
    if(omni_page==OMNI_HARP && row>=5) {
        if(row==5) oh_low=(uint8_t)clamp(oh_low+s,0,oh_high);
        if(row==6) oh_high=(uint8_t)clamp(oh_high+s,oh_low,127);
        if(row==8) oh_mode=(uint8_t)clamp(oh_mode+s,0,2);
        if(row==9) oh_fill=(uint8_t)clamp(oh_fill+s,0,1);
        if(row==10) oh_rate_ms=(uint16_t)clamp(oh_rate_ms+s*5,20,1000);
        if(row==11) oh_velocity_low=(uint8_t)clamp(oh_velocity_low+s,1,127);
        if(row==12) oh_velocity_high=(uint8_t)clamp(oh_velocity_high+s,1,127);
        if(row==7) oh_gate_ms=(uint16_t)clamp(oh_gate_ms+s*10,20,500);
        ui.force=1; return;
    }
    if (omni_page == OMNI_SEQ && row >= 6) {
        os_step_t *step = &os_steps[omni_seq[0]-1];
        if (row == 6) { step->notes = (uint8_t)clamp(step->notes+s,3,6); if(step->inversion>=step->notes) step->inversion=step->notes-1; }
        if (row == 7) step->mode = (uint8_t)clamp(step->mode+s,0,2);
        if (row == 8) os_bpm = (uint16_t)clamp(os_bpm+s,30,300);
        ui.force=1; return;
    }
    if (row >= 4) {
        omni_open(row == 4 ? OMNI_HARMONY : OMNI_BUILD);
        return;
    }
    v[row] = (int16_t)clamp((int32_t)v[row] + clamp(s, -128, 128), lo[omni_page-1][row], hi[omni_page-1][row]);
    if (omni_page==OMNI_SEQ && row==3 && omni_seq[0] > omni_seq[3]) omni_seq[0] = omni_seq[3];
    if (omni_page == OMNI_SEQ) {
        if (row == 1) os_steps[omni_seq[0]-1].degree = (uint8_t)omni_seq[1];
        if (row == 2) os_steps[omni_seq[0]-1].beats = (uint8_t)omni_seq[2];
        if(row==3) os_set_length((uint8_t)omni_seq[3]);
        omni_sync_step();
    } else if (omni_page == OMNI_HARMONY) {
        os_key=(uint8_t)omni_harmony[0]; os_minor=(uint8_t)omni_harmony[1]; os_transpose=(int8_t)omni_harmony[2];
        omni_harmony[3]=0; /* Chromatic chord entry is a later milestone. */
    } else if(omni_page==OMNI_BUILD && row<2) {
        os_steps[omni_seq[0]-1].degree=(uint8_t)omni_builder[0];
        os_steps[omni_seq[0]-1].notes=(uint8_t)(omni_builder[1]+3);
        if(os_steps[omni_seq[0]-1].inversion>=os_steps[omni_seq[0]-1].notes) os_steps[omni_seq[0]-1].inversion=os_steps[omni_seq[0]-1].notes-1;
        omni_sync_step();
    }
    omni_cursor = (uint8_t)row;
    ui.force = 1;
}

/* SEQ focus: 16 slots, then explicit editable options. Knobs never move focus. */
static const uint8_t OMNI_SEQ_ROW[]={0,1,2,3,6,10,8,7,4,5,11,12};
static void omni_seq_edit(uint32_t row, int32_t s)
{
    uint8_t focus=omni_cursor;
    if(row==10) { oh_mode=(uint8_t)clamp(oh_mode+s,0,2); ui.force=1; }
    else omni_turn(row,s);
    if(omni_page==OMNI_SEQ) omni_cursor=focus<16 ? (uint8_t)(omni_seq[0]-1) : focus;
}

static void omni_keyboard(uint32_t edges)
{
    if(omni_page!=OMNI_BUILD || !omni_root_armed) return;
    for(uint32_t k=0;k<27;k++) if(edges&(1u<<k)) {
        os_step_t *step=&os_steps[omni_seq[0]-1], root=*step;
        uint8_t notes[6]; root.inversion=0; root.root_shift=0;
        int32_t pitch=kb_map(&trk[0],k);
        if(pitch>=0 && pitch<=127 && os_resolve(&root,notes)) {
            root.root_shift=(int16_t)(pitch-notes[0]);
            if(os_resolve(&root,notes)) { step->root_shift=root.root_shift; omni_root_armed=0; ui.force=1; }
        }
        break;
    }
}

static int omni_preview_input(uint32_t pressed)
{
    uint32_t k;
    int32_t s;
    os_init();
    /* Legacy sequencer/ARP cannot run behind an unwired replacement screen. */
    TSEL->p[P_AMODE] = TSEL->p[P_AHOLD] = 0;
    if ((pressed >> panel.btn[B_ARP]) & 1u) {
        omni_open(omni_page == OMNI_HARP ? OMNI_OFF : OMNI_HARP);
        return 1;
    }
    if ((pressed >> panel.btn[B_SEQ]) & 1u) {
        if(omni_page!=OMNI_SEQ) omni_open(OMNI_SEQ);
        else {
            omni_seq_view=(omni_seq_view+1)%3;
            omni_cursor=omni_seq_view==1 ? OMNI_SLOT_FOCUS[0] : omni_seq_view==2 ? OMNI_GLOBAL_FOCUS[0] : omni_seq[0]-1;
            ui.force=1;
        }
        return 1;
    }
    if ((pressed >> panel.btn[B_REC]) & 1u) {
        if(omni_page==OMNI_BUILD) {
            omni_open(OMNI_SEQ);
            omni_seq_view=1; omni_cursor=OMNI_SLOT_FOCUS[0];
        } else omni_open(OMNI_BUILD);
        return 1;
    }
    if ((pressed >> panel.btn[B_PLAY]) & 1u) {
        if (!omni_page) omni_open(OMNI_SEQ);
        os_request = (os_running || os_request==1) ? 2 : 1;
        ui.force=1;
        return 1;
    }
    if (!omni_page) return 0;
    /* Normal sound pages and their controls remain reachable. */
    if (pressed & ((1u << panel.btn[B_HOME]) | (1u << panel.btn[B_LFO]) |
        (1u << panel.btn[B_EDIT]) | (1u << panel.btn[B_SCL]) | (1u << panel.btn[B_FX]) |
        (1u << panel.btn[B_ENV]) | (1u << panel.btn[B_GLO]) | (1u << panel.btn[B_SAVE]))) {
        omni_open(OMNI_OFF);
        return 0;
    }
    if ((s = panel_enc(EN_SELECT)) != 0) {
        uint32_t length=(uint32_t)omni_seq[3];
        uint32_t n=omni_page==OMNI_HARP ? 13u : omni_page==OMNI_BUILD ? 9u : 5u;
        int32_t position=omni_cursor;
        const uint8_t *items=0;
        if(omni_page==OMNI_SEQ) {
            items=omni_seq_view==1 ? OMNI_SLOT_FOCUS : omni_seq_view==2 ? OMNI_GLOBAL_FOCUS : 0;
            n=omni_seq_view==1 ? 7u : omni_seq_view==2 ? 5u : length;
            if(items) { for(position=0;position<(int32_t)n && items[position]!=omni_cursor;position++); if(position==(int32_t)n) position=0; }
            else if(position>=(int32_t)length) position=length-1;
        }
        int32_t cursor=(position+s%(int32_t)n+(int32_t)n)%(int32_t)n;
        omni_cursor=items ? items[cursor] : (uint8_t)cursor;
        if(omni_page==OMNI_SEQ && !omni_seq_view) { omni_seq[0]=omni_cursor+1; omni_sync_step(); }
        ui.force = 1;
    }
    if ((s = panel_enc(EN_ALGO)) != 0) {
        if (omni_cursor == 4 && (omni_page == OMNI_BUILD || omni_page == OMNI_HARMONY))
            omni_open(omni_return);
        else if(omni_page==OMNI_SEQ)
            omni_seq_edit(omni_cursor<16 ? 1 : OMNI_SEQ_ROW[omni_cursor-16],s);
        else omni_turn(omni_cursor, s);
    }
    for (k = 0; k < 4; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) {
            static const uint8_t slot_knobs[]={1,6,11,12}, global_knobs[]={0,3,10,8};
            if(omni_page==OMNI_SEQ) omni_seq_edit(omni_seq_view==1 ? slot_knobs[k] : omni_seq_view==2 ? global_knobs[k] : k,s);
            else omni_turn(k,s);
        }
    (void)panel_enc(EN_PRESET); /* Preview controls cannot load or save a sound. */
    return 1;
}

static void omni_value(uint32_t k, char *b)
{
    if (omni_page == OMNI_SEQ) {
        if(omni_seq_view==1) {
            os_step_t *step=&os_steps[omni_seq[0]-1];
            if(k==0) str_cpy(b,OMNI_DEG[step->degree],16);
            else if(k==1) str_cpy(b,OMNI_SIZE[step->notes-3],16);
            else if(k==2) { if(!step->inversion) str_cpy(b,"ROOT",5); else fmt_int(b,step->inversion); }
            else str_cpy(b,step->borrow ? "ON" : "OFF",4);
            return;
        }
        if(omni_seq_view==2 && k) {
            if(k==1) fmt_int(b,omni_seq[3]);
            else if(k==2) str_cpy(b,OMNI_HARP_MODE[oh_mode],16);
            else fmt_int(b,os_bpm);
            return;
        }
        if(k==0) { if(!os_chord_level) str_cpy(b,"OFF",4); else { fmt_int(b,os_chord_level); str_cpy(b+str_len(b),"%",2); } }
        else if (k == 1) str_cpy(b, OMNI_DEG[omni_seq[k]], 16);
        else fmt_int(b, omni_seq[k]);
    } else if (omni_page == OMNI_HARP) {
        if (k == 2) str_cpy(b, OMNI_RATE[omni_harp[k]], 16);
        else if (k == 3) str_cpy(b, OMNI_SHAPE[omni_harp[k]], 16);
        else { fmt_int(b, omni_harp[k]); str_cpy(b + str_len(b), "%", 2); }
    } else if (omni_page == OMNI_BUILD) {
        if (k == 0) str_cpy(b, OMNI_DEG[omni_builder[k]], 16);
        else if (k == 1) str_cpy(b, OMNI_SIZE[omni_builder[k]], 16);
        else if (k == 3) str_cpy(b, OMNI_MODE[omni_builder[k]], 16);
        else fmt_int(b,omni_seq[0]);
    } else {
        if (k == 0) str_cpy(b, OMNI_KEY[omni_harmony[k]], 16);
        else if (k == 1) str_cpy(b, omni_harmony[k] ? "MINOR" : "MAJOR", 16);
        else if (k == 3) str_cpy(b, omni_harmony[k] ? "CHROM" : "DIAT", 16);
        else fmt_int(b, omni_harmony[k]);
    }
}

static void omni_seq_option(uint32_t option, char *b)
{
    static const char *const labels[]={"LEVEL ","DEGREE ","BEATS ","LENGTH ","VOICE ","HARP ","TEMPO ","MODE ","KEY ","BUILD ","INVERT ","BORROW "};
    str_cpy(b,labels[option],12);
    char *v=b+str_len(b);
    os_step_t *step=&os_steps[omni_seq[0]-1];
    switch(option) {
    case 0: if(!os_chord_level) str_cpy(v,"OFF",4); else { fmt_int(v,os_chord_level); str_cpy(b+str_len(b),"%",2); } break;
    case 1: str_cpy(v,OMNI_DEG[step->degree],8); break;
    case 2: fmt_int(v,step->beats); break;
    case 3: fmt_int(v,omni_seq[3]); break;
    case 4: str_cpy(v,OMNI_SIZE[step->notes-3],8); break;
    case 5: str_cpy(v,OMNI_HARP_MODE[oh_mode],8); break;
    case 6: fmt_int(v,os_bpm); break;
    case 7: str_cpy(v,OMNI_MODE[step->mode],8); break;
    case 8: str_cpy(v,OMNI_KEY[os_key],4); str_cpy(b+str_len(b),os_minor ? " MIN" : " MAJ",5); break;
    case 9: str_cpy(v,"OPEN",5); break;
    case 11: str_cpy(v,step->borrow ? "ON" : "OFF",4); break;
    case 10: if(!step->inversion) str_cpy(v,"ROOT",5); else fmt_int(v,step->inversion); break;
    }
}

static void omni_preview_draw(void)
{
    static const char *const titles[] = {"", "CHORD SEQUENCER", "HARP ARPEGGIATOR", "CHORD BUILDER", "HARMONY"};
    static const char *const knobs[4][4] = {{"K1 LEVEL","K2 DEG","K3 BEATS","K4 LENGTH"},
        {"K1 OFFSET","K2 DEPTH","K3 RATE","K4 SHAPE"},
        {"K1 DEG","K2 SIZE","K3 STEP","K4 MODE"},
        {"K1 KEY","K2 SCALE","K3 TRANS","K4 ENTRY"}};
    const uint16_t bg = FA_RGB(0x1B,0x19,0x17);
    uint32_t i;
    char b[32];
    fa_frame(omni_page==OMNI_SEQ && omni_seq_view ? (omni_seq_view==1 ? "SLOT OPTIONS" : "GLOBAL OPTIONS") : titles[omni_page]);
    if (omni_page == OMNI_SEQ) {
        str_cpy(b,os_running ? "PLAY " : "STOP ",8);
        fmt_int(b+str_len(b), os_running ? os_playhead+1 : omni_seq[0]);
        str_cpy(b+str_len(b),"/",2); fmt_int(b+str_len(b),os_length);
        str_cpy(b+str_len(b),"   BPM ",8); fmt_int(b+str_len(b),os_bpm);
        fa_ctext(120,53,&AF_X,b,FA_OR);
    } else fa_ctext(120, 53, &AF_X, omni_page==OMNI_HARP ? (os_running ? "AUTO RUN / CHORD SYNC" : "AUTO WITH PLAY / STOPPED") : "DIATONIC CHORD SETTINGS", FA_OR);
    if (omni_page == OMNI_SEQ) {
        if(omni_seq_view==1) {
            str_cpy(b,"EDIT SLOT ",12); fmt_int(b+str_len(b),omni_seq[0]); str_cpy(b+str_len(b)," / ",4);
            char chord[32]; omni_chord_name(omni_seq[0]-1,chord); str_cpy(b+str_len(b),chord,16);
        } else {
            str_cpy(b,OMNI_KEY[os_key],16); str_cpy(b+str_len(b),os_minor ? " MINOR" : " MAJOR",8);
            str_cpy(b+str_len(b)," / POLY CHORDS",24);
        }
        fa_ctext(120, 67, &AF_X, b, FA_MU);
        if(omni_seq_view) {
            const uint8_t *items=omni_seq_view==1 ? OMNI_SLOT_FOCUS : OMNI_GLOBAL_FOCUS;
            uint32_t count=omni_seq_view==1 ? 7u : 5u;
            for(i=0;i<count;i++) {
                int32_t x=20+(int32_t)(i/6)*100, y=76+(int32_t)(i%6)*11;
                uint8_t selected=omni_cursor==items[i];
                if(selected) { cv_rect(x,y,98,11,FA_OR); cv_rect(x+1,y+1,96,9,bg); }
                omni_seq_option(items[i]-16,b);
                fa_ctext(x+49,y+2,&AF_X,b,selected ? FA_OR : FA_CR);
            }
        } else for (i = 0; i < 16; i++) {
            int32_t x = 21 + (int32_t)(i % 4) * 50, y = 76 + (int32_t)(i / 4) * 18;
            uint16_t c = os_running && i==os_playhead ? FA_OR : i < os_length ? FA_RED : FA_LINE;
            if (i+1 == (uint32_t)omni_seq[0]) cv_rect(x-1,y-1,49,19,FA_CR);
            cv_rrect(x, y, 47, 17, 3, c, bg);
            char cell[32], bottom[32];
            omni_chord_name(i,b);
            omni_slot_wrap(i < os_length ? b : "-",cell,bottom);
            fa_ctext(x+23, y+(bottom[0] ? 1 : 5), &AF_X, cell, FA_CR);
            if(bottom[0]) fa_ctext(x+23,y+9,&AF_X,bottom,FA_CR);
        }
    } else if (omni_page == OMNI_HARP) {
        omni_chord_name(os_running ? os_playhead : (uint32_t)omni_seq[0]-1,b);
        fa_ctext(120, 68, &AF_S, b, FA_CR);
        for (i = 0; i < 192; i++) {
            int32_t h=oh_lfo(i*65535/191);
            if(oh_mode==1 && oh_controls[3]<2)
                h=i<96 ? (int32_t)i*65535/96-32768 : 98303-(int32_t)i*65535/96;
            if(oh_mode==2) h=(i/24)%2 ? 32767 : -32768;
            h=(int32_t)oh_controls[0]+(int32_t)((int64_t)oh_controls[1]*h/(2*32768));
            cv_pset(24+(int32_t)i, 128-clamp(h,0,100)*36/100, FA_OR);
        }
        str_cpy(b,OMNI_HARP_MODE[oh_mode],8); str_cpy(b+str_len(b)," / ",4);
        if(oh_note<128) { str_cpy(b+str_len(b),OMNI_KEY[oh_note%12],4); fmt_int(b+str_len(b),oh_note/12-1); }
        else str_cpy(b+str_len(b),"-",2);
        fa_ctext(120, 131, &AF_X, b, FA_MU);
    } else if (omni_page == OMNI_BUILD) {
        uint8_t notes[6], count=os_resolve(&os_steps[omni_seq[0]-1],notes);
        omni_chord_name(omni_seq[0]-1,b);
        fa_ctext(120, 72, &AF_L, b, FA_CR);
        b[0]=0;
        for(i=0;i<count;i++) {
            str_cpy(b+str_len(b),OMNI_KEY[notes[i]%12],4); fmt_int(b+str_len(b),notes[i]/12-1);
            if(i+1<count) str_cpy(b+str_len(b)," ",2);
        }
        fa_ctext(120, 103, &AF_X, b, FA_OR);
        fa_ctext(120, 116, &AF_X, "DEGREE / SIZE EDIT SELECTED STEP", FA_MU);
        fa_ctext(120, 130, &AF_X, omni_root_armed ? "PLAY A KEY TO LATCH ROOT" : "SELECT: ROOT LATCH / RESET", FA_MU);
    } else {
        fa_ctext(120, 75, &AF_L, OMNI_KEY[omni_harmony[0]], FA_OR);
        fa_ctext(120, 103, &AF_M, omni_harmony[1] ? "NATURAL MINOR" : "MAJOR", FA_CR);
        fa_ctext(120, 130, &AF_X, "SHARED KEY FOR SEQ + ARP", FA_MU);
    }
    for (i = 0; i < 4; i++) {
        int32_t x = 37+(int32_t)i*55;
        static const char *const bank2[]={"K1 LEVEL","K2 LENGTH","K3 ALGO","K4 TEMPO"};
        static const char *const slot_labels[]={"K1 DEG","K2 VOICE","K3 INVERT","K4 BORROW"};
        static const uint8_t slot_focus[]={17,20,26,27}, global_focus[]={16,19,21,22};
        fa_ctext(x, 151, &AF_X, omni_page==OMNI_SEQ && omni_seq_view ? (omni_seq_view==1 ? slot_labels[i] : bank2[i]) : knobs[omni_page-1][i],
            (omni_page==OMNI_SEQ ? (omni_seq_view && omni_cursor==(omni_seq_view==1 ? slot_focus[i] : global_focus[i])) : omni_cursor==i) ? FA_OR : FA_MU);
        omni_value(i,b);
        fa_ctext(x, 168, &AF_S, b, FA_CR);
    }
    if(omni_page==OMNI_BUILD && omni_cursor>=7) {
        fa_ctext(120,189,&AF_X,omni_cursor==7 ? (omni_root_armed ? "ROOT LATCH: ARMED" : "ROOT LATCH / ALGO: ARM") : "ROOT RESET / ALGO: APPLY",FA_OR);
    } else if(omni_page==OMNI_BUILD && omni_cursor==6) {
        str_cpy(b,"BORROW: ",12); str_cpy(b+str_len(b),os_steps[omni_seq[0]-1].borrow ? "ON" : "OFF",4);
        fa_ctext(120,189,&AF_X,b,FA_OR);
    } else if(omni_page==OMNI_BUILD && omni_cursor==5) {
        str_cpy(b,"INVERSION: ",16); fmt_int(b+str_len(b),os_steps[omni_seq[0]-1].inversion);
        fa_ctext(120,189,&AF_X,b,FA_OR);
    } else if(omni_page==OMNI_HARP && omni_cursor>=5) {
        static const char *const names[]={"LOW: ","HIGH: ","GATE MS: ","MODE: ","FILL PERIOD: ","RATE MS: ","LOW VELOCITY: ","HIGH VELOCITY: "};
        str_cpy(b,names[omni_cursor-5],20);
        if(omni_cursor==8) str_cpy(b+str_len(b),OMNI_HARP_MODE[oh_mode],8);
        else if(omni_cursor==9) str_cpy(b+str_len(b),oh_fill ? "ON" : "OFF",4);
        else fmt_int(b+str_len(b),omni_cursor==5 ? oh_low : omni_cursor==6 ? oh_high : omni_cursor==7 ? oh_gate_ms : omni_cursor==10 ? oh_rate_ms : omni_cursor==11 ? oh_velocity_low : oh_velocity_high);
        fa_ctext(120,189,&AF_X,b,FA_OR);
    } else if (omni_page == OMNI_SEQ) {
        static const char *const options[]={"LEVEL","DEGREE","BEATS","LENGTH","VOICING","HARP ALGO","TEMPO","STEP MODE","HARMONY","BUILDER","INVERSION","BORROW"};
        if(omni_cursor<16) {
            str_cpy(b,"SLOT ",8); fmt_int(b+str_len(b),omni_cursor+1);
            str_cpy(b+str_len(b)," / ALGO: DEGREE",22);
        } else {
            str_cpy(b,options[omni_cursor-16],16);
            if(omni_cursor==23) { str_cpy(b+str_len(b),": ",3); str_cpy(b+str_len(b),OMNI_MODE[os_steps[omni_seq[0]-1].mode],8); }
            else str_cpy(b+str_len(b),(omni_cursor==24 || omni_cursor==25) ? " / ALGO: OPEN" : " / ALGO: EDIT",16);
        }
        fa_ctext(120,189,&AF_X,b,FA_OR);
    } else fa_ctext(120, 189, &AF_X, omni_cursor < 4 ? "SELECT: MORE / ALGO: EDIT" :
        omni_page == OMNI_BUILD || omni_page == OMNI_HARMONY ? "ALGO: BACK" :
        omni_cursor == 4 ? "ALGO: OPEN HARMONY" : "ALGO: OPEN BUILDER", omni_cursor >= 4 ? FA_OR : FA_MU);
    fa_ctext(120, 200, &AF_X, omni_page == OMNI_BUILD ? "ADD / REMOVE STILL PENDING" : omni_page==OMNI_SEQ ? "SEQ: NEXT PAGE / SELECT: MOVE" : "PLAY: START/STOP / SELECT: MORE", FA_MU);
}
#endif
