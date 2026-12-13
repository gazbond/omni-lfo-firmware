/* SPDX-License-Identifier: GPL-3.0-only
 * Three views each for silent chords and the chord-directed native note sequencer. */
#ifndef OMNI_PREVIEW_H
#define OMNI_PREVIEW_H
#include "omni_notes.h"
enum { OMNI_OFF, OMNI_SEQ, OMNI_ARP, OMNI_DRUMS };
static uint8_t omni_page, omni_view, omni_cursor, omni_slot, omni_root_armed;
static const char *const OMNI_DEG[]={"I","ii","iii","IV","V","vi","vii"};
static const char *const OMNI_KEY[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static const char *const OMNI_SIZE[]={"DYAD","TRIAD","7TH","9TH","11TH","13TH"};
static const char *const OMNI_OMIT[]={"OFF","3RD","5TH","BOTH"};
static const char *const OMNI_CHORD_MODE[]={"CHORD","REST","HOLD"};
static const char *const OMNI_ARP_CHANGE[]={"ADAPT","RESET","CONTINUE"};
static const char *const OMNI_ORDER[]={"UP","DOWN","UP-DOWN"};
static const char *const OMNI_RATE[]={"1/4","1/8","1/16","1/32","1/8T","1/16T","1/2","1/1","2BAR","4BAR","1/2T","1/4T","1/32T","1/1T","2BART","4BART"};
static void omni_chord_name(uint32_t index, char *b)
{
    uint8_t notes[7];
    os_step_t *s = &os_steps[index];
    if (s->mode != OS_PLAY) { str_cpy(b, OMNI_CHORD_MODE[s->mode], 16); return; }
    os_step_t root=*s; root.inversion=0; root.omit=0;
    if (!os_resolve(&root, notes)) { str_cpy(b,"-",2); return; }
    str_cpy(b, OMNI_KEY[notes[0]%12],16);
    if(s->notes==2) { str_cpy(b+str_len(b),"dyad",5); return; }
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
        if(s->notes>=6 && notes[5]-notes[0]==17) extension=11;
        if(s->notes==7) extension=13;
        fmt_int(b+str_len(b),(int32_t)extension);
    }
    if(notes[2]-notes[0]==6) str_cpy(b+str_len(b),"b5",3);
    if(s->notes>=5 && notes[4]-notes[0]==13) str_cpy(b+str_len(b),"b9",3);
    if(s->notes>=5 && notes[4]-notes[0]==15) str_cpy(b+str_len(b),"#9",3);
    if(s->notes>=6 && notes[5]-notes[0]==18) str_cpy(b+str_len(b),"#11",4);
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

/* Add the generated track to the same keyboard LEDs used for live notes.
 * Prefer the exact visible pitch, otherwise show one octave-equivalent key. */
static uint32_t omni_sound_keys(void)
{
    uint32_t mask=0;
    for(uint32_t i=0;i<NVOICE;i++) if(trk[2].v[i].active && trk[2].v[i].gate) {
        uint32_t note=trk[2].v[i].note, match=27;
        for(uint32_t k=0;k<27;k++) {
            uint32_t pitch=kb_map(&trk[0],k);
            if(pitch==note) { match=k; break; }
            if(match==27 && pitch%12==note%12) match=k;
        }
        if(match<27) mask|=1u<<match;
    }
    return mask;
}

static uint8_t omni_count(void)
{
    if(omni_page==OMNI_SEQ) return os_length;
    if(omni_page==OMNI_ARP && !omni_view) return on_source ? clamp(trk[0].p[P_SLEN],1,NSTEP) : on_length;
    return 4;
}
static void omni_disarm(void) { fa_sq_rec=fa_rec_down=fa_rec_done=0; omni_root_armed=0; }
static void omni_open(uint8_t page)
{
    omni_disarm(); omni_page=page; omni_view=0;od_editing=page==OMNI_DRUMS;
    if(omni_slot<os_start || omni_slot>=os_start+os_length) omni_slot=os_start;
    omni_cursor=page==OMNI_SEQ ? omni_slot : 0;
    fa_sv=fa_ar=fa_sq=fa_sc=fa_tp=fmg_fx=0;
    fa_arp_down=fa_seq_down=0; fa_pp_until=fa_cpu_until=fa_msg_until=0;
    fa_gl_close(); os_init(); ui.force=1;
}
#include "omni_drum_ui.h"
static void omni_source(int32_t delta)
{
    on_source=(uint8_t)clamp(on_source+delta,0,1);
    omni_disarm(); on_revision++; ui.force=1;
}
static void omni_rate_turn(int32_t delta)
{
    static const uint8_t order[]={0,11,1,4,2,5,3,12,6,10,7,13,8,14,9,15};
    int32_t position=0;
    while(position<15 && order[position]!=on_division) position++;
    on_division=order[clamp(position+delta,0,15)];
}
static void omni_edit(uint32_t field,int32_t delta)
{
    delta=clamp(delta,-128,128);
    omni_store_dirty=1;
    os_step_t *s=&os_steps[omni_slot];
    if(omni_page==OMNI_SEQ) {
        if(!omni_view) {
            if(field==0) s->degree=(uint8_t)clamp(s->degree+delta,0,6);
            if(field==1) { s->notes=(uint8_t)clamp(s->notes+delta,2,7); if(s->inversion>=s->notes) s->inversion=s->notes-1; }
            if(field==2) s->omit=(uint8_t)clamp(s->omit+delta,0,3);
            if(field==3) s->beats=(uint8_t)clamp(s->beats+delta,1,16);
            if(field==4 || field==5) {
                if(field==4) os_set_start((uint8_t)clamp(os_start+delta,0,15));
                else os_set_length((uint8_t)clamp(os_length+delta,1,16-os_start));
                if(omni_slot<os_start || omni_slot>=os_start+os_length) omni_slot=os_start;
            }
        } else if(omni_view==1) {
            if(field==0) s->inversion=(uint8_t)clamp(s->inversion+delta,0,s->notes-1);
            if(field==1) s->borrow=(uint8_t)clamp(s->borrow+delta,0,1);
            if(field==2) s->mode=(uint8_t)clamp(s->mode+delta,0,2);
            if(field==3) s->arp=(uint8_t)clamp(s->arp+delta,0,2);
            if(field==4) { omni_root_armed=delta>0; if(delta<0) s->root_shift=0; }
        } else {
            if(field==0) os_key=(uint8_t)clamp(os_key+delta,0,11);
            if(field==1) os_minor=(uint8_t)clamp(os_minor+delta,0,1);
            if(field==2) os_bpm=(uint16_t)clamp(os_bpm+delta,30,300);
            if(field==3) os_transpose=(int8_t)clamp(os_transpose+delta,-12,12);
        }
    } else if(omni_page==OMNI_ARP) {
        if(!omni_view) {
            if(field==0) {
                if(on_source) trk[0].p[P_SLEN]=(int16_t)clamp(trk[0].p[P_SLEN]+delta,1,NSTEP);
                else on_length=(uint8_t)clamp(on_length+delta,1,NSTEP);
                if(omni_cursor>=omni_count()) omni_cursor=omni_count()-1;
            }
            if(field==1) omni_rate_turn(delta);
            if(field==2) on_gate=(uint8_t)clamp(on_gate+delta,1,127);
            if(field==3 && !on_source) on_order=(uint8_t)clamp(on_order+delta,0,2);
        } else if(omni_view==1) {
            if(field==0) { uint8_t view=omni_view; omni_view=0; omni_edit(0,delta); omni_view=view; }
            if(field==1 && !on_source) on_order=(uint8_t)clamp(on_order+delta,0,2);
            if(field==2 && !on_source) on_low=(uint8_t)clamp(on_low+delta,0,on_high);
            if(field==3 && !on_source) on_high=(uint8_t)clamp(on_high+delta,on_low,127);
        } else {
            if(field==0) omni_rate_turn(delta);
            if(field==1) on_gate=(uint8_t)clamp(on_gate+delta,1,127);
            if(field==2) omni_source(delta);
            if(field==3 && !on_source) on_loop_continue=(uint8_t)clamp(on_loop_continue+delta,0,1);
        }
    }
    on_revision++; ui.force=1;
}
static void omni_step_edit(int32_t delta)
{
    uint8_t *mode=&on_step_mode[omni_cursor];
    int32_t value=on_source ? (trk[0].step[omni_cursor].time==ST_TIE ? 2 : trk[0].step[omni_cursor].time==ST_NOTE && trk[0].step[omni_cursor].n ? 1 : 0) : (*mode==1 ? 0 : *mode==2 ? 2 : 1);
    value=clamp(value+delta,0,2);
    if(on_source) {
        step_t *s=&trk[0].step[omni_cursor];
        s->time=value==2 ? ST_TIE : value ? ST_NOTE : ST_REST;
        if(value==1 && !s->n) {s->n=1;s->note[0]=60;s->vel=100;}
    } else { *mode=value==0 ? 1 : value==2 ? 2 : 0; }
    on_pattern_valid=0; omni_store_dirty=1; on_revision++; ui.force=1;
}
static void omni_keyboard(uint32_t edges)
{
    if(od_editing) {od_keyboard(edges);return;}
    if(omni_page!=OMNI_SEQ || !omni_root_armed) return;
    for(uint32_t k=0;k<27;k++) if(edges&(1u<<k)) {
        os_step_t candidate=os_steps[omni_slot]; uint8_t notes[7];
        os_step_t base=candidate; base.inversion=0; base.root_shift=0;
        int32_t pitch=kb_map(&trk[0],k);
        if(pitch>=0 && pitch<=127 && os_resolve(&base,notes)) {
            candidate.root_shift=(int16_t)(pitch-notes[0]);
            if(os_resolve(&candidate,notes)) { os_steps[omni_slot]=candidate; omni_store_dirty=1; }
        }
        omni_root_armed=0; ui.force=1; break;
    }
}
static int omni_preview_input(uint32_t pressed)
{
    os_init();
    /* A slower tempo can make a saved A-SYNC division exceed the delay line.
     * Keep the delay audible at the next shorter fitting musical division. */
    if(song.g[G_DTIME]==7 && (!dly_fits() || song.g[G_DRREV]>11)) {
        song.g[G_DRREV]=(int16_t)async_turn(clamp(song.g[G_DRREV],0,11),1);
        fmg_gdirty=1;
    }
    if((pressed>>panel.btn[B_PLAY])&1u) {
        os_request=(os_running || os_request==1) ? 2 : 1;ui.force=1;return 1;
    }
    if(od_home_input(pressed)) return 1;
    trk[0].p[P_AMODE]=trk[0].p[P_AHOLD]=0;
    if(omni_page!=OMNI_ARP || !on_source) { fa_sq_rec=0; fa_rec_down=0; }
    if((pressed>>panel.btn[B_SEQ])&1u) {
        if(omni_page!=OMNI_SEQ) omni_open(OMNI_SEQ);
        else { omni_view=(omni_view+1)%3; omni_cursor=omni_view ? 0 : omni_slot; omni_root_armed=0; }
        ui.force=1; return 1;
    }
    if((pressed>>panel.btn[B_ARP])&1u) {
        if(omni_page!=OMNI_ARP) omni_open(OMNI_ARP);
        else { omni_view=(omni_view+1)%3; omni_cursor=0; }
        ui.force=1; return 1;
    }
    if(od_editing && !((pressed>>panel.btn[B_SEQ])&1u) && !((pressed>>panel.btn[B_ARP])&1u)) {
        uint32_t exits=(1u<<panel.btn[B_LFO])|(1u<<panel.btn[B_EDIT])|(1u<<panel.btn[B_SCL])|(1u<<panel.btn[B_FX])|(1u<<panel.btn[B_ENV])|(1u<<panel.btn[B_GLO])|(1u<<panel.btn[B_SAVE]);
        if(!(pressed&exits)) {od_panel(pressed);return 1;}
    }
    if(fa_sq_rec) omni_store_dirty=1;
    /* Native recording helper/state machine, available only here in ORIGINAL. */
    if(omni_page==OMNI_ARP && on_source) {
        uint8_t down=(fm1_in.buttons>>panel.btn[B_REC])&1u;
        if((pressed>>panel.btn[B_REC])&1u) { fa_rec_down=1; fa_rec_done=0; fa_rec_t0=fm1_ms; }
        if(fa_rec_down) {
            if(!down) { fa_rec_down=0; if(!fa_rec_done) { fa_sq_rec=!fa_sq_rec; if(fa_sq_rec) { fa_sq_cur=0; fa_sq_fresh=1; } } ui.force=1; }
            else if(!fa_rec_done && fm1_ms-fa_rec_t0>=700u) { fa_rec_done=1; fa_seq_clear(); omni_store_dirty=1; ui.force=1; }
        }
    }
    if((pressed>>panel.btn[B_REC])&1u) return 1; /* Inactive outside ORIGINAL ARP. */
    if((pressed>>panel.btn[B_PLAY])&1u) {
        os_request=(os_running || os_request==1) ? 2 : 1; ui.force=1; return 1;
    }
    if(!omni_page) return 0;
    /* Recording a replacement take can shorten ORIGINAL without a K1 edit. */
    if(omni_page==OMNI_ARP && !omni_view && omni_cursor>=omni_count())
        omni_cursor=omni_count()-1;
    uint32_t exit=(1u<<panel.btn[B_HOME])|(1u<<panel.btn[B_LFO])|(1u<<panel.btn[B_EDIT])|
        (1u<<panel.btn[B_SCL])|(1u<<panel.btn[B_FX])|(1u<<panel.btn[B_ENV])|(1u<<panel.btn[B_GLO])|(1u<<panel.btn[B_SAVE]);
    if(pressed&exit) { omni_open(OMNI_OFF); return 0; }
    int32_t delta=panel_enc(EN_SELECT);
    if(delta) {
        if(omni_page==OMNI_ARP && on_source && fa_sq_rec) fa_seq_rest(delta);
        else if(omni_page==OMNI_SEQ) {
            int32_t count=os_length+(!omni_view ? 2 : 0);
            int32_t position=!omni_view && omni_cursor>=16 ? os_length+omni_cursor-16 : omni_slot-os_start;
            position=(position+delta%count+count)%count;
            if(!omni_view && position>=os_length) omni_cursor=(uint8_t)(16+position-os_length);
            else { omni_slot=(uint8_t)(os_start+position); omni_cursor=!omni_view ? omni_slot : 0; }
            omni_root_armed=0;
        } else {
            uint32_t count=omni_count();
            omni_cursor=(uint8_t)((omni_cursor+delta%(int32_t)count+(int32_t)count)%count);
        }
        ui.force=1;
    }
    if((delta=panel_enc(EN_ALGO))) {
        if(omni_page==OMNI_ARP && !omni_view && !fa_sq_rec) omni_step_edit(delta);
        else {
            uint32_t field=omni_cursor;
            if(omni_page==OMNI_SEQ) {
                field=0;
                if(omni_view==1) field=4;
                else if(!omni_view && omni_cursor>=16) field=omni_cursor-12;
            }
            omni_edit(field,delta);
        }
    }
    for(uint32_t k=0;k<4;k++) if((delta=panel_enc(EN_K1+k))) omni_edit(k,delta);
    (void)panel_enc(EN_PRESET);
    return 1;
}
static void omni_value(uint32_t field,char *b)
{
    os_step_t *s=&os_steps[omni_slot]; b[0]=0;
    if(omni_page==OMNI_SEQ) {
        if(!omni_view) {
            if(field==0) str_cpy(b,OMNI_DEG[s->degree],16);
            if(field==1) str_cpy(b,OMNI_SIZE[s->notes-2],16);
            if(field==2) str_cpy(b,OMNI_OMIT[s->omit],8);
            if(field==3) fmt_int(b,s->beats);
            if(field==4) fmt_int(b,os_start+1);
            if(field==5) fmt_int(b,os_length);
        } else if(omni_view==1) {
            if(field==0) { if(!s->inversion) str_cpy(b,"ROOT",5); else fmt_int(b,s->inversion); }
            if(field==1) str_cpy(b,s->borrow ? "ON" : "OFF",4);
            if(field==2) str_cpy(b,OMNI_CHORD_MODE[s->mode],16);
            if(field==3) str_cpy(b,OMNI_ARP_CHANGE[s->arp],16);
            if(field==4) str_cpy(b,omni_root_armed ? "PLAY KEY" : s->root_shift ? "LATCHED" : "DIATONIC",16);
        } else {
            if(field==0) str_cpy(b,OMNI_KEY[os_key],4);
            if(field==1) str_cpy(b,os_minor ? "MINOR" : "MAJOR",8);
            if(field==2) fmt_int(b,os_bpm);
            if(field==3) fmt_int(b,os_transpose);
        }
    } else {
        if((!omni_view && field==0)||(omni_view==1 && field==0)) fmt_int(b,on_source ? clamp(trk[0].p[P_SLEN],1,NSTEP) : on_length);
        if((!omni_view && field==1)||(omni_view==2 && field==0)) str_cpy(b,OMNI_RATE[on_division],8);
        if((!omni_view && field==2)||(omni_view==2 && field==1)) { fmt_int(b,on_gate*100/128); str_cpy(b+str_len(b),"%",2); }
        if((!omni_view && field==3)||(omni_view==1 && field==1)) str_cpy(b,on_source ? "REC PITCH" : OMNI_ORDER[on_order],16);
        if(omni_view==1 && field>=2) {
            if(on_source) str_cpy(b,"-",2);
            else { uint8_t note=field==2 ? on_low : on_high; str_cpy(b,OMNI_KEY[note%12],4); fmt_int(b+str_len(b),note/12-1); }
        }
        if(omni_view==2 && field==3) str_cpy(b,on_source ? "-" : on_loop_continue ? "CONTINUE" : "RESET",16);
        if(omni_view==2 && field==2) str_cpy(b,on_source ? "ORIGINAL" : "CHORD",16);
    }
}
static void omni_preview_draw(void)
{
    if(od_editing) {od_draw();return;}
    static const char *const seq_titles[]={"CHORD SEQUENCE","SLOT OPTIONS","PROGRESSION"};
    static const char *const arp_titles[]={"NOTE SEQUENCE","NOTE OPTIONS","PLAYBACK OPTIONS"};
    static const char *const seq_labels[3][4]={{"DEGREE","SIZE","OMIT","BEATS"},{"INVERT","BORROW","MODE","ARP"},{"KEY","SCALE","TEMPO","TRANS"}};
    static const char *const arp_labels[3][4]={{"NOTES","RATE","GATE","ORDER"},{"NOTES","ORDER","LOW","HIGH"},{"RATE","GATE","SOURCE","LOOP"}};
    const uint16_t bg=FA_RGB(0x1B,0x19,0x17);
    char b[64]; fa_frame(omni_page==OMNI_SEQ ? seq_titles[omni_view] : arp_titles[omni_view]);
    str_cpy(b,os_running ? "PLAY / " : "STOP / ",12); fmt_int(b+str_len(b),os_bpm); str_cpy(b+str_len(b)," BPM",5);
    str_cpy(b+str_len(b),omni_store_error ? " / SAVE ERROR" : omni_store_dirty ? " / UNSAVED" : " / SAVED",16);
    fa_ctext(120,53,&AF_X,b,FA_OR);
    if(omni_page==OMNI_SEQ) {
        if(!omni_view) {
            str_cpy(b,OMNI_KEY[os_key],4); str_cpy(b+str_len(b),os_minor ? " MINOR / SILENT CHORDS" : " MAJOR / SILENT CHORDS",28);
            fa_ctext(120,66,&AF_X,b,FA_MU);
            for(uint32_t i=0;i<16;i++) {
                int32_t x=21+(i%4)*50,y=77+(i/4)*15;
                uint8_t selected=omni_cursor<16 && i==omni_slot, playing=os_running && i==os_playhead;
                if(selected) cv_rect(x-1,y-1,49,16,playing ? FA_OR : FA_CR);
                cv_rrect(x,y,47,14,3,selected ? FA_CR : playing ? FA_OR : i>=os_start && i<os_start+os_length ? FA_RED : FA_LINE,bg);
                char top[32],bottom[32]; omni_chord_name(i,b); omni_slot_wrap(i<os_start+os_length ? b : "-",top,bottom);
                fa_pc_text(x+23,y+(bottom[0] ? 0 : 3),&AF_X,top,selected ? bg : i<os_start ? FA_MU : FA_CR,selected ? FA_CR : playing ? FA_OR : i>=os_start && i<os_start+os_length ? FA_RED : FA_LINE);
                if(bottom[0]) fa_pc_text(x+23,y+7,&AF_X,bottom,selected ? bg : i<os_start ? FA_MU : FA_CR,selected ? FA_CR : playing ? FA_OR : i>=os_start && i<os_start+os_length ? FA_RED : FA_LINE);
            }
        } else {
            omni_chord_name(omni_slot,b); fa_ctext(120,70,&AF_S,b,FA_CR);
            if(omni_view==1) {
                uint8_t notes[7],count=os_resolve(&os_steps[omni_slot],notes); b[0]=0;
                for(uint32_t i=0;i<count;i++) { str_cpy(b+str_len(b),OMNI_KEY[notes[i]%12],4); fmt_int(b+str_len(b),notes[i]/12-1); if(i+1<count) str_cpy(b+str_len(b)," ",2); }
                fa_ctext(120,89,&AF_X,b,FA_OR);
            }
        }
    } else {
        if(!omni_view) {
            fa_ctext(120,65,&AF_X,on_source ? "ORIGINAL / REC + KEYBOARD" : "CHORD-DIRECTED / AUTO PITCH",FA_MU);
            uint32_t length=on_source ? clamp(trk[0].p[P_SLEN],1,NSTEP) : on_length;
            for(uint32_t i=0;i<NSTEP;i++) {
                int32_t x=23+(i%16)*12,y=76+(i/16)*11;
                uint8_t mode=on_source ? (trk[0].step[i].time==ST_TIE ? 2 : trk[0].step[i].time==ST_NOTE && trk[0].step[i].n ? 0 : 1) : on_step_mode[i];
                uint16_t color=i>=length ? FA_LINE : mode==1 ? FA_MU : FA_RED;
                if(i==omni_cursor) cv_rect(x-1,y-1,12,11,FA_CR);
                if(os_running && i==trk[2].seq_idx) color=FA_OR;
                if(fa_sq_rec && i==fa_sq_cur) color=FA_CR;
                cv_rrect(x,y,10,9,2,color,bg);
                if(i<length && mode==2) cv_rect(x+2,y+5,6,1,FA_CR);
            }
        } else {
            fa_ctext(120,72,&AF_S,on_source ? "ORIGINAL" : "CHORD",FA_CR);
            fa_ctext(120,91,&AF_X,on_source ? "PITCHES FROM REC + KEYBOARD" : "PITCHES FROM ACTIVE CHORD",FA_MU);
        }
    }
    const char *const *labels=omni_page==OMNI_SEQ ? seq_labels[omni_view] : arp_labels[omni_view];
    for(uint32_t k=0;k<4;k++) {
        int32_t x=37+k*55;
        if(!labels[k][0]) continue;
        str_cpy(b,"K",2); fmt_int(b+1,k+1); str_cpy(b+str_len(b)," ",2); str_cpy(b+str_len(b),labels[k],12);
        fa_ctext(x,omni_page==OMNI_SEQ && !omni_view ? 142 : 151,&AF_X,b,omni_page==OMNI_ARP && omni_view && omni_cursor==k ? FA_OR : FA_MU);
        omni_value(k,b); fa_ctext(x,omni_page==OMNI_SEQ && !omni_view ? 155 : 168,text_w(&AF_S,b)>51 ? &AF_X : &AF_S,b,FA_CR);
    }
    if(omni_page==OMNI_SEQ && !omni_view) {
        for(uint32_t k=0;k<2;k++) {
            int32_t x=20+k*102;
            cv_rect(x,172,98,16,omni_cursor==16+k ? FA_OR : FA_LINE);
            cv_rect(x+1,173,96,14,bg);
            str_cpy(b,k ? "LENGTH " : "START ",8);
            fmt_int(b+str_len(b),k ? os_length : os_start+1);
            fa_pc_text(x+49,177,&AF_X,b,omni_cursor==16+k ? FA_OR : FA_CR,bg);
        }
    }
    if(omni_view && omni_page==OMNI_SEQ) {
        if(omni_view==1) {
            static const char *const behavior[]={"ADAPT: FOLLOW CHORD / KEEP STEP","RESET: NEW CHORD / FIRST NOTE","CONTINUE: KEEP PITCHES + STEP"};
            fa_ctext(120,112,&AF_X,behavior[os_steps[omni_slot].arp],FA_OR);
        } else fa_ctext(120,112,&AF_X,"SELECT: EDIT SLOT",FA_OR);
        if(omni_view==1) {
            omni_value(4,b); char root[40]; str_cpy(root,"ALGO ROOT: ",12); str_cpy(root+str_len(root),b,16);
            fa_ctext(120,128,&AF_X,root,omni_root_armed ? FA_OR : FA_MU);
        } else fa_ctext(120,128,&AF_X,"K1-K4: EDIT OPTIONS",FA_MU);
    } else if(omni_view) {
        omni_value(omni_cursor,b); char row[64]; str_cpy(row,labels[omni_cursor],16); str_cpy(row+str_len(row),": ",3); str_cpy(row+str_len(row),b,24);
        fa_ctext(120,112,&AF_X,row,FA_OR);
        fa_ctext(120,128,&AF_X,"SELECT: MOVE / ALGO: EDIT",FA_MU);
    }
    if(omni_page==OMNI_SEQ) {
        str_cpy(b,"EDIT SLOT ",11); fmt_int(b+str_len(b),omni_slot+1);
        if(!omni_view) str_cpy(b,"SELECT: CHORDS > START > LENGTH",40);
        else { str_cpy(b+str_len(b)," / ",4); fmt_int(b+str_len(b),os_length); }
        fa_ctext(120,190,&AF_X,b,FA_CR);
    } else if(!omni_view && !fa_sq_rec) {
        static const char *const states[]={"OFF","ON","HOLD"};
        uint8_t state=on_source ? (trk[0].step[omni_cursor].time==ST_TIE ? 2 : trk[0].step[omni_cursor].time==ST_NOTE && trk[0].step[omni_cursor].n ? 1 : 0) : (on_step_mode[omni_cursor]==1 ? 0 : on_step_mode[omni_cursor]==2 ? 2 : 1);
        str_cpy(b,"EDIT STEP ",11); fmt_int(b+str_len(b),omni_cursor+1);
        str_cpy(b+str_len(b)," / ",4); str_cpy(b+str_len(b),states[state],5);
        fa_ctext(120,121,&AF_X,b,FA_CR);
        fa_ctext(120,134,&AF_X,"SELECT: STEP / ALGO: OFF ON HOLD",FA_MU);
        fa_ctext(120,190,&AF_X,on_source ? "REC: RECORD / HOLD: CLEAR" : "HOLD: SUSTAIN PREVIOUS NOTE",FA_MU);
    } else fa_ctext(120,190,&AF_X,fa_sq_rec ? "RECORD / SELECT: REST OR BACK" : omni_page==OMNI_ARP && on_source ? "REC: RECORD / HOLD: CLEAR" : "REC INACTIVE",FA_MU);
    fa_ctext(120,201,&AF_X,omni_page==OMNI_SEQ ? (!omni_view ? "ALGO: EDIT / SEQ: NEXT VIEW" : "SEQ: NEXT VIEW / PLAY: TRANSPORT") : "ARP: NEXT VIEW / PLAY: TRANSPORT",FA_MU);
}
#endif
