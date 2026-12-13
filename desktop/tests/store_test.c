/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define __attribute__(x)
#define FELUCCA_FLASH 1
#define BOARD_SMK37 0
static uint8_t nor[0x100000];
static int fail_after=-1, busy;
static uint32_t erases, fm1_ms;
static uint8_t flash_ok=1, fa_sq_rec;
static int st_read(uint32_t off,void *dst,uint32_t n) { memcpy(dst,nor+off,n); return 0; }
static int st_erase(uint32_t off) { memset(nor+off,255,4096); erases++; return 0; }
static int st_prog(uint32_t off,const void *src,uint32_t n) {
    if(fail_after==0) return -1;
    if(fail_after>0) fail_after--;
    for(uint32_t i=0;i<n;i++) nor[off+i]&=((const uint8_t *)src)[i];
    return 0;
}
#include "storage.c"
#define NSTEP 64
#define P_SLEN 0
#define ST_REST 2
typedef struct { uint8_t note[4],n,time,flags,vel,hit,acc,probability; } step_t;
static struct { int16_t p[1]; step_t step[NSTEP]; } trk[1];
static int autosave_quiet(void) { return !busy; }
static int od_busy(void) { return 0; }
#include "omni_store.h"
static void poll(uint32_t ms) { fm1_ms=ms; omni_store_poll(); }
int main(void)
{
    memset(nor,255,sizeof nor); st_owner_check(); trk[0].p[P_SLEN]=7;
    os_tick(0,44100); on_pool_update(); assert(on_pitch(0)==128);
    od_randomise(3);od_lanes[3].mask=0;
    os_init(); omni_store_boot();
    assert(!omni_store_dirty && erases==0);
    uint8_t v1[OMNI_STORE_V1_SIZE];omni_store_encode(omni_store_buf);memcpy(v1,omni_store_buf,sizeof v1);
    v1[4]=1;v1[6]=sizeof v1&255;v1[7]=sizeof v1>>8;
    od_lanes[2].mask=0xFFFF;assert(omni_store_decode(v1,sizeof v1));
    assert(!od_lanes[2].mask && od_lanes[2].level==100);

    os_steps[15].arp=OS_ARP_CONTINUE; os_steps[15].root_shift=-12;
    os_key=5; os_minor=1; os_transpose=-3; os_bpm=137; os_set_length(3);
    od_lanes[0]=(od_lane_t){0x1111,89,-7,108};od_balance=96;
    on_step_mode[0]=1;on_step_mode[1]=2;
    on_length=5; on_source=1; on_division=15; on_gate=90; on_order=2;
    on_low=30; on_high=90; on_loop_continue=1;
    trk[0].step[0]=(step_t){{60,64,67,0},3,0,0,100,0,0,0};
    poll(250); assert(omni_store_dirty && !erases);
    busy=1; poll(3000); assert(!erases);
    busy=0; poll(3250); poll(5500); assert(erases==1 && !omni_store_dirty);
    uint8_t expected[OMNI_STORE_SIZE]; omni_store_encode(expected);
    memcpy(v1,expected,sizeof v1);v1[4]=1;v1[6]=sizeof v1&255;v1[7]=sizeof v1>>8;
    assert(omni_store_decode(v1,sizeof v1));
    uint8_t migrated[OMNI_STORE_SIZE];omni_store_encode(migrated);
    assert(!memcmp(expected+8,migrated+8,OMNI_STORE_V1_SIZE-8));
    assert(on_source==1 && os_key==5 && trk[0].step[0].n==3 && !od_lanes[0].mask);
    uint8_t v2[OMNI_STORE_V2_SIZE];memcpy(v2,expected,sizeof v2);
    v2[4]=2;v2[6]=sizeof v2&255;v2[7]=sizeof v2>>8;
    assert(omni_store_decode(v2,sizeof v2));assert(od_balance==64 && od_lanes[0].mask==0x1111);
    assert(omni_store_decode(expected,sizeof expected));assert(od_balance==96 && on_step_mode[0]==1 && on_step_mode[1]==2);
    uint8_t v3[OMNI_STORE_V3_SIZE];memcpy(v3,expected,sizeof v3);
    v3[4]=3;v3[6]=sizeof v3&255;v3[7]=sizeof v3>>8;
    assert(omni_store_decode(v3,sizeof v3));assert(od_balance==96 && !on_step_mode[0] && !on_step_mode[1]);
    assert(omni_store_decode(expected,sizeof expected));
    od_balance=0;os_key=0; on_length=16; memset(os_steps,0,sizeof os_steps); memset(trk[0].step,0,sizeof trk[0].step);
    omni_store_boot(); uint8_t got[OMNI_STORE_SIZE]; omni_store_encode(got);
    assert(!memcmp(expected,got,sizeof got));
    assert(os_steps[15].arp==OS_ARP_CONTINUE && os_steps[15].root_shift==-12);
    poll(9000); assert(erases==1); /* no write on boot or unchanged state */
    uint8_t invalid[OMNI_STORE_SIZE]; memcpy(invalid,expected,sizeof invalid); invalid[8+11]=100;
    assert(!omni_store_decode(invalid,sizeof invalid)); /* LOW > HIGH */
    assert(!omni_store_decode(expected,sizeof expected-1));
    memcpy(invalid,expected,sizeof invalid);invalid[OMNI_STORE_V1_SIZE+2]=255;
    assert(!omni_store_decode(invalid,sizeof invalid));
    memcpy(invalid,expected,sizeof invalid);invalid[OMNI_STORE_V2_SIZE]=129;
    assert(!omni_store_decode(invalid,sizeof invalid));
    memcpy(invalid,expected,sizeof invalid);invalid[OMNI_STORE_V3_SIZE]=3;
    assert(!omni_store_decode(invalid,sizeof invalid));
    memcpy(invalid,expected,sizeof invalid); invalid[4]=99;
    assert(!omni_store_decode(invalid,sizeof invalid));
    omni_store_encode(got); assert(!memcmp(expected,got,sizeof got));
    on_length=6; poll(9250); fail_after=1; poll(12000); assert(omni_store_dirty && omni_store_error);
    fail_after=-1; omni_store_boot(); assert(on_length==5); /* interrupted save keeps previous A/B copy */
    on_length=6; poll(12250); fail_after=1; poll(15000);
    assert(omni_store_error); uint32_t failed_erases=erases; fail_after=-1;
    poll(17000); assert(erases==failed_erases); poll(20500);
    assert(!omni_store_dirty && !omni_store_error && erases==failed_erases+1);
    flash_ok=0; on_length=8; uint32_t before=erases; poll(21000);
    assert(omni_store_dirty && omni_store_error && erases==before);
    assert(st_sector(OBJ_OMNI,0)==0xBA000 && st_sector(OBJ_OMNI,1)==0xBB000);
    assert(st_sector(OBJ_PRESET_LAST,1)==0xB9000 && st_sector(OBJ_PROJECT0,0)==0x97000);
    os_set_length(8); os_set_start(4); os_steps[2].notes=7; os_steps[2].omit=3;
    omni_store_encode(got); os_set_start(0); os_steps[2].notes=3;
    assert(omni_store_decode(got,sizeof got));
    assert(os_start==4 && os_length==4 && os_steps[2].notes==7 && os_steps[2].omit==3);
    memcpy(invalid,got,sizeof got); invalid[OMNI_STORE_V4_SIZE]=16;
    assert(!omni_store_decode(invalid,sizeof invalid));
    assert(os_start==4);
    memcpy(invalid,got,sizeof got); invalid[OMNI_STORE_V4_SIZE+1]=4;
    assert(!omni_store_decode(invalid,sizeof invalid));
    uint8_t v4[OMNI_STORE_V4_SIZE]; memcpy(v4,expected,sizeof v4);
    v4[4]=4; v4[6]=sizeof v4&255; v4[7]=sizeof v4>>8;
    assert(omni_store_decode(v4,sizeof v4) && !os_start && !os_steps[2].omit);
    puts("performance storage: round trip, hidden slots, recorded notes, idle gating, validation and torn-write recovery OK");
}
