/* SPDX-License-Identifier: GPL-3.0-only
 * Included by omni_preview.h after its navigation helpers. */
static uint8_t od_lane_selected,od_slot_selected,od_return_page,od_return_view,od_return_cursor;
static uint8_t od_home_down,od_home_done,od_seeded;
static uint32_t od_home_ms,od_random_until;
static const char *const OD_NAMES[]={"KICK","SNARE","TOM","SHAKER"};
static const uint8_t OD_KEYS[]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static void fa_home(void);
static void od_toggle_page(void)
{
    if(od_editing) {
        omni_open(od_return_page);omni_view=od_return_view;omni_cursor=od_return_cursor;
    } else {
        od_return_page=omni_page;od_return_view=omni_view;od_return_cursor=omni_cursor;
        if(!od_seeded) {od_rng^=fm1_ticks();if(!od_rng) od_rng=1;od_seeded=1;}
        omni_open(OMNI_DRUMS);
    }
    ui.force=1;
}
static int od_home_input(uint32_t pressed)
{
    if((pressed>>panel.btn[B_HOME])&1u) {od_home_down=1;od_home_done=0;od_home_ms=fm1_ms;}
    if(!od_home_down) return 0;
    if(!((fm1_in.buttons>>panel.btn[B_HOME])&1u)) {
        od_home_down=0;
        if(!od_home_done) {omni_open(OMNI_OFF);fa_home();}
    } else if(!od_home_done && (uint32_t)(fm1_ms-od_home_ms)>=400u) {
        od_home_done=1;od_toggle_page();
    }
    return 1;
}
static void od_keyboard(uint32_t edges)
{
    for(uint32_t i=0;i<16;i++) if(edges&(1u<<OD_KEYS[i])) {
        od_lanes[od_lane_selected].mask^=(uint16_t)(1u<<i);od_slot_selected=(uint8_t)i;
        omni_store_dirty=1;ui.force=1;
    }
}
static void od_panel(uint32_t pressed)
{
    uint8_t before_lane=od_lane_selected,before_slot=od_slot_selected,before_balance=od_balance;
    od_lane_t before=od_lanes[od_lane_selected];uint32_t before_random=od_random_until;
    int32_t d=panel_enc(EN_ALGO);
    if(d) od_lane_selected=(uint8_t)((od_lane_selected+d%4+4)%4);
    d=panel_enc(EN_SELECT);
    if(d) od_slot_selected=(uint8_t)((od_slot_selected+d%16+16)%16);
    od_lane_t *s=&od_lanes[od_lane_selected];
    d=panel_enc(EN_K1);
    if(d) {if(d>0) s->mask|=(uint16_t)(1u<<od_slot_selected);else s->mask&=(uint16_t)~(1u<<od_slot_selected);omni_store_dirty=1;}
    if((d=panel_enc(EN_K2))) {s->level=(uint8_t)clamp(s->level+d,0,127);omni_store_dirty=1;}
    if((d=panel_enc(EN_K3))) {s->tune=(int8_t)clamp(s->tune+d,-24,24);omni_store_dirty=1;}
    if((d=panel_enc(EN_K4))) {s->decay=(uint8_t)clamp(s->decay+d,0,127);omni_store_dirty=1;}
    if((d=panel_enc(EN_PRESET))) {od_balance=(uint8_t)clamp(od_balance+clamp(d,-128,128)*4,0,128);omni_store_dirty=1;}
    if((pressed>>panel.btn[B_REC])&1u) {od_randomise(od_lane_selected);omni_store_dirty=1;od_random_until=fm1_ms+900u;}
    if(od_random_until && (int32_t)(fm1_ms-od_random_until)>=0) od_random_until=0;
    if(before_balance!=od_balance || before_lane!=od_lane_selected || before_slot!=od_slot_selected || before_random!=od_random_until ||
       memcmp(&before,&od_lanes[od_lane_selected],sizeof before)) {on_revision++;ui.force=1;}
}
static uint32_t od_key_lights(void)
{
    uint32_t keys=0;
    for(uint32_t i=0;i<16;i++) if(od_lanes[od_lane_selected].mask&(1u<<i)) keys|=1u<<OD_KEYS[i];
    return keys;
}
static void od_draw(void)
{
    const uint16_t bg=FA_RGB(0x1B,0x19,0x17);
    fa_frame("DRUMS");char b[64];
    str_cpy(b,os_running ? "PLAY / " : "STOP / ",12);fmt_int(b+str_len(b),os_bpm);
    str_cpy(b+str_len(b),omni_store_error ? " BPM / SAVE ERROR" : omni_store_dirty ? " BPM / UNSAVED" : " BPM / SAVED",24);
    fa_ctext(120,53,&AF_X,b,FA_OR);
    str_cpy(b,OD_NAMES[od_lane_selected],12);
    if(od_random_until) str_cpy(b+str_len(b)," SLOTS RANDOMISED",20);
    else {str_cpy(b+str_len(b)," / SLOT ",9);fmt_int(b+str_len(b),od_slot_selected+1);str_cpy(b+str_len(b)," OF 16",8);}
    fa_ctext(120,64,&AF_X,b,od_random_until ? FA_OR : FA_CR);
    for(uint32_t row=0;row<4;row++) {
        int y=79+(int)row*16;
        cv_text_on(23,y+2,&AF_X,OD_NAMES[row],row==od_lane_selected ? FA_OR : FA_MU,bg);
        for(uint32_t step=0;step<16;step++) {
            int x=54+(int)step*10;uint8_t selected=row==od_lane_selected && step==od_slot_selected;
            uint8_t hit=(od_lanes[row].mask>>step)&1u;
            cv_rrect(x,y,8,11,1,selected ? FA_CR : hit ? FA_RED : FA_LINE,bg);
            if(os_running && step==od_step) cv_rect(x,y+12,8,2,FA_OR);
            if(selected && hit) cv_rect(x+3,y+4,2,3,bg);
        }
    }
    fa_ctext(120,145,&AF_X,"ALGO: LANE / SELECT: SLOT",FA_MU);
    static const char *const labels[]={"K1 SLOT","K2 LEVEL","K3 TUNE","K4 DECAY"};
    const od_lane_t *s=&od_lanes[od_lane_selected];
    for(uint32_t k=0;k<4;k++) {
        int x=37+(int)k*55;fa_ctext(x,158,&AF_X,labels[k],FA_MU);
        if(!k) str_cpy(b,(s->mask>>od_slot_selected)&1u ? "ON" : "OFF",5);
        if(k==1) {fmt_int(b,s->level*100/127);str_cpy(b+str_len(b),"%",2);}
        if(k==2) {fmt_int(b,s->tune);str_cpy(b+str_len(b)," ST",4);}
        if(k==3) {fmt_int(b,s->decay*100/127);str_cpy(b+str_len(b),"%",2);}
        fa_ctext(x,172,&AF_S,b,FA_CR);
    }
    str_cpy(b,"PRESET MIX: S",16);fmt_int(b+str_len(b),100-od_balance*100/128);
    str_cpy(b+str_len(b)," / D",5);fmt_int(b+str_len(b),od_balance*100/128);
    fa_ctext(120,185,&AF_X,b,FA_OR);
    fa_ctext(120,196,&AF_X,"REC: RANDOM / HOLD HOME: BACK",FA_MU);
}
