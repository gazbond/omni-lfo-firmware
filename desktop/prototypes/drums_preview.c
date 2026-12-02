/* SPDX-License-Identifier: GPL-3.0-only
 * Static UI proposal only: no drum audio, input handlers or shipped firmware changes. */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>

static void save_frame(const char *dir,const char *name)
{
    char path[1024]; snprintf(path,sizeof path,"%s/%s.ppm",dir,name);
    FILE *f=fopen(path,"wb"); assert(f);
    fprintf(f,"P6\n240 240\n255\n");
    for(uint32_t i=0;i<240u*240u;i++) {
        uint16_t c=swap16(host_screen[i]);
        uint8_t pixel[3]={(uint8_t)((c>>11)*255u/31u),(uint8_t)(((c>>5)&63)*255u/63u),(uint8_t)((c&31)*255u/31u)};
        fwrite(pixel,1,3,f);
    }
    fclose(f);
}
static void draw_drums_body(const uint16_t *mask,uint8_t lane,uint8_t slot,uint8_t randomised)
{
    static const char *const names[]={"KICK","SNARE","TOM","SHAKER"};
    static const char *const labels[]={"K1 SLOT","K2 LEVEL","K3 TUNE","K4 DECAY"};
    const uint16_t bg=FA_RGB(0x1B,0x19,0x17);
    fa_frame("DRUMS");
    fa_ctext(120,53,&AF_X,"PLAY / 120 BPM / UNSAVED",FA_OR);
    if(randomised) fa_ctext(120,64,&AF_X,"KICK SLOTS RANDOMISED",FA_OR);
    else {
        char line[48]; snprintf(line,sizeof line,"%s / SLOT %02u OF 16",names[lane],slot+1);
        fa_ctext(120,64,&AF_X,line,FA_CR);
    }
    for(uint32_t row=0;row<4;row++) {
        int y=79+(int)row*16;
        cv_text_on(23,y+2,&AF_X,names[row],row==lane ? FA_OR : FA_MU,bg);
        for(uint32_t step=0;step<16;step++) {
            int x=54+(int)step*10;
            uint8_t selected=row==lane && step==slot, hit=(mask[row]>>step)&1u;
            cv_rrect(x,y,8,11,1,selected ? FA_CR : hit ? FA_RED : FA_LINE,bg);
            if(step==4) cv_rect(x,y+12,8,2,FA_OR); /* Current playhead, distinct from edit cursor. */
            if(selected && hit) cv_rect(x+3,y+4,2,3,bg);
        }
    }
    fa_ctext(120,145,&AF_X,"ALGO: LANE / SELECT: SLOT",FA_MU);
    for(uint32_t k=0;k<4;k++) {
        int x=37+(int)k*55;
        fa_ctext(x,158,&AF_X,labels[k],FA_MU);
        const char *value=k==0 ? ((mask[lane]>>slot)&1u ? "ON" : "OFF") : k==1 ? "80%" : k==2 ? "0 ST" : "45%";
        fa_ctext(x,172,&AF_S,value,FA_CR);
    }
    char hint[40];snprintf(hint,sizeof hint,"REC: RANDOMISE %s",names[lane]);
    fa_ctext(120,190,&AF_X,hint,FA_CR);
    fa_ctext(120,201,&AF_X,"HOLD HOME: BACK / PLAY: BOTH",FA_MU);
}
static void draw_drums(const uint16_t *mask,uint8_t lane,uint8_t slot,uint8_t randomised)
{
    for(uint32_t band=0;band<2;band++) {
        cv_begin(240,120,FA_RGB(0x17,0x15,0x13));
        cv_oy=-(int32_t)band*120;
        fa_scene(); draw_drums_body(mask,lane,slot,randomised);
        cv_blit(0,band*120u);
    }
}
int main(int argc,char **argv)
{
    assert(argc==2);
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();
    omni_page=OMNI_OFF;ui.force=1;fa_draw();save_frame(argv[1],"synth-home");
    const uint16_t pattern[]={0x1111,0x1010,0x4400,0xAAAA};
    draw_drums(pattern,0,0,0);save_frame(argv[1],"drums-kick-edit");
    draw_drums(pattern,1,8,0);save_frame(argv[1],"drums-snare-edit");
    const uint16_t shuffled[]={0x2089,0x1010,0x4400,0xAAAA};
    draw_drums(shuffled,0,0,1);save_frame(argv[1],"drums-kick-randomised");
    puts("Rendered static drum-page proposals; firmware behavior unchanged");
}
