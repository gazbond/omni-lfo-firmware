/* SPDX-License-Identifier: GPL-3.0-only
 * Versioned performance autosave, separate from patches and native projects.
 * Main loop only. The native A/B store commits its CRC header last. */
#ifndef OMNI_STORE_H
#define OMNI_STORE_H
#include "omni_notes.h"
#include "omni_drum_state.h"
#define OMNI_STORE_V1_SIZE (8u+16u+16u*9u+NSTEP*11u)
#define OMNI_STORE_V2_SIZE (OMNI_STORE_V1_SIZE+20u)
#define OMNI_STORE_V3_SIZE (OMNI_STORE_V2_SIZE+1u)
#define OMNI_STORE_V4_SIZE (OMNI_STORE_V3_SIZE+64u)
#define OMNI_STORE_SIZE (OMNI_STORE_V4_SIZE+17u)
static uint8_t omni_store_buf[OMNI_STORE_SIZE];
static uint8_t omni_store_dirty, omni_store_error;
static uint32_t omni_store_seen, omni_store_saved, omni_store_poll_ms, omni_store_changed_ms, omni_store_retry_ms;
static uint32_t omni_store_hash(const uint8_t *p)
{
    uint32_t h=2166136261u;
    for(uint32_t i=0;i<OMNI_STORE_SIZE;i++) h=(h^p[i])*16777619u;
    return h;
}
static void omni_store_encode(uint8_t *b)
{
    memset(b,0,OMNI_STORE_SIZE);
    memcpy(b,"OMNI",4); b[4]=5; b[6]=OMNI_STORE_SIZE&255; b[7]=OMNI_STORE_SIZE>>8;
    uint8_t *p=b+8;
    p[0]=os_length; p[1]=os_key; p[2]=os_minor; p[3]=(uint8_t)(os_transpose+12);
    p[4]=os_bpm&255; p[5]=os_bpm>>8;
    p[6]=on_source; p[7]=on_length; p[8]=on_division; p[9]=on_gate; p[10]=on_order;
    p[11]=on_low; p[12]=on_high; p[13]=on_loop_continue; p[14]=(uint8_t)trk[0].p[P_SLEN]; p+=16;
    for(uint32_t i=0;i<16;i++,p+=9) {
        const os_step_t *s=&os_steps[i];
        p[0]=s->degree; p[1]=s->beats; p[2]=s->notes; p[3]=s->mode; p[4]=s->inversion; p[5]=s->borrow;
        p[6]=(uint16_t)s->root_shift&255; p[7]=(uint16_t)s->root_shift>>8; p[8]=s->arp;
    }
    for(uint32_t i=0;i<NSTEP;i++,p+=11) {
        const step_t *s=&trk[0].step[i];
        memcpy(p,s->note,4); p[4]=s->n; p[5]=s->time; p[6]=s->flags; p[7]=s->vel;
        p[8]=s->hit; p[9]=s->acc; p[10]=s->probability;
    }
    for(uint32_t i=0;i<4;i++,p+=5) {
        const od_lane_t *s=&od_lanes[i];p[0]=s->mask&255;p[1]=s->mask>>8;
        p[2]=s->level;p[3]=(uint8_t)(s->tune+24);p[4]=s->decay;
    }
    *p++=od_balance;
    memcpy(p,on_step_mode,64); p+=64;
    *p++=os_start;
    for(uint32_t i=0;i<16;i++) *p++=os_steps[i].omit;
}
/* Validate the entire record before touching live settings. */
static int omni_store_decode(const uint8_t *b,uint32_t n)
{
    if(n<8 || memcmp(b,"OMNI",4) || b[5] || (uint32_t)(b[6]|b[7]<<8)!=n ||
       !((b[4]==1 && n==OMNI_STORE_V1_SIZE) || (b[4]==2 && n==OMNI_STORE_V2_SIZE) || (b[4]==3 && n==OMNI_STORE_V3_SIZE) || (b[4]==4 && n==OMNI_STORE_V4_SIZE) || (b[4]==5 && n==OMNI_STORE_SIZE))) return 0;
    const uint8_t *p=b+8;
    uint32_t bpm=p[4]|p[5]<<8;
    if(p[0]<1 || p[0]>16 || p[1]>11 || p[2]>1 || p[3]>24 || bpm<30 || bpm>300 ||
       p[6]>1 || p[7]<1 || p[7]>NSTEP || p[8]>15 || p[9]<1 || p[9]>127 || p[10]>2 ||
       p[11]>p[12] || p[12]>127 || p[13]>1 || p[14]<1 || p[14]>NSTEP || p[15]) return 0;
    p+=16;
    for(uint32_t i=0;i<16;i++,p+=9) {
        int16_t shift=(int16_t)(p[6]|p[7]<<8);
        if(p[0]>6 || p[1]<1 || p[1]>16 || p[2]<(b[4]>=5 ? 2 : 3) || p[2]>(b[4]>=5 ? 7 : 6) || p[3]>OS_TIE ||
           p[4]>=p[2] || p[5]>1 || shift < -127 || shift>127 || p[8]>OS_ARP_CONTINUE) return 0;
    }
    for(uint32_t i=0;i<NSTEP;i++,p+=11) {
        if(p[4]>4 || p[5]>ST_REST || p[7]>127 || p[10]>112) return 0;
        for(uint32_t k=0;k<4;k++) if(p[k]>127) return 0;
    }
    if(b[4]>=2) for(uint32_t i=0;i<4;i++,p+=5)
        if(p[2]>127 || p[3]>48 || p[4]>127) return 0;
    if(b[4]>=3 && *p++>128) return 0;
    if(b[4]>=4) {
        for(uint32_t i=0;i<64;i++) if(p[i]>2) return 0;
        p+=64;
    }
    if(b[4]>=5 && (*p>15 || *p+b[8]>16)) return 0;
    if(b[4]>=5) for(uint32_t i=1;i<=16;i++) if(p[i]>3) return 0;
    p=b+8;
    os_length=os_length_requested=p[0]; os_key=p[1]; os_minor=p[2]; os_transpose=(int8_t)p[3]-12;
    os_bpm=(uint16_t)bpm; on_source=p[6]; on_length=p[7]; on_division=p[8]; on_gate=p[9];
    on_order=p[10]; on_low=p[11]; on_high=p[12]; on_loop_continue=p[13]; trk[0].p[P_SLEN]=p[14]; p+=16;
    for(uint32_t i=0;i<16;i++,p+=9) {
        os_steps[i]=(os_step_t){p[0],p[1],p[2],p[3],p[4],p[5],(int16_t)(p[6]|p[7]<<8),p[8],0};
    }
    for(uint32_t i=0;i<NSTEP;i++,p+=11) {
        step_t *s=&trk[0].step[i]; memset(s,0,sizeof *s);
        memcpy(s->note,p,4); s->n=p[4]; s->time=p[5]; s->flags=p[6]; s->vel=p[7];
        s->hit=p[8]; s->acc=p[9]; s->probability=p[10];
    }
    if(b[4]==1) for(uint32_t i=0;i<4;i++) od_lanes[i]=(od_lane_t){0,100,0,64};
    else for(uint32_t i=0;i<4;i++,p+=5)
        od_lanes[i]=(od_lane_t){(uint16_t)(p[0]|p[1]<<8),p[2],(int8_t)(p[3]-24),p[4]};
    od_balance=b[4]>=3 ? *p++ : 64;
    if(b[4]>=4) memcpy(on_step_mode,p,64);
    else memset(on_step_mode,0,64);
    for(uint32_t i=0;i<16;i++) os_steps[i].omit=b[4]>=5 ? b[OMNI_STORE_V4_SIZE+1+i] : 0;
    os_start=b[4]>=5 ? b[OMNI_STORE_V4_SIZE] : 0;
    return 1;
}
static void omni_store_boot(void)
{
    os_init();
#if FELUCCA_FLASH
    if(flash_ok) {
        int n=st_load(OBJ_OMNI,omni_store_buf,sizeof omni_store_buf);
        if(n>0) omni_store_decode(omni_store_buf,(uint32_t)n);
    }
#endif
    omni_store_encode(omni_store_buf);
    omni_store_saved=omni_store_seen=omni_store_hash(omni_store_buf);
    omni_store_dirty=omni_store_error=0;
    omni_store_poll_ms=omni_store_changed_ms=fm1_ms; omni_store_retry_ms=0;
}
static void omni_store_poll(void)
{
#if FELUCCA_FLASH
    if((uint32_t)(fm1_ms-omni_store_poll_ms)<250u) return;
    omni_store_poll_ms=fm1_ms;
    omni_store_encode(omni_store_buf);
    uint32_t sig=omni_store_hash(omni_store_buf);
    omni_store_dirty=sig!=omni_store_saved;
    if(!omni_store_dirty) omni_store_error=0;
    if(omni_store_dirty && !flash_ok) { omni_store_error=1; return; }
    if(sig!=omni_store_seen || fa_sq_rec || od_busy() || !autosave_quiet()) {
        omni_store_seen=sig; omni_store_changed_ms=fm1_ms; return;
    }
    if(!omni_store_dirty || (uint32_t)(fm1_ms-omni_store_changed_ms)<2000u ||
       (omni_store_error && (uint32_t)(fm1_ms-omni_store_retry_ms)<5000u)) return;
    omni_store_retry_ms=fm1_ms;
    omni_store_error=st_save(OBJ_OMNI,omni_store_buf,sizeof omni_store_buf)!=0;
    if(!omni_store_error) { omni_store_saved=sig; omni_store_dirty=0; }
#endif
}
#endif
