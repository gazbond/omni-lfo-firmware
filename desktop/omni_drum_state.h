/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef OMNI_DRUM_STATE_H
#define OMNI_DRUM_STATE_H
#include <stdint.h>
typedef struct { uint16_t mask; uint8_t level; int8_t tune; uint8_t decay; } od_lane_t;
static od_lane_t od_lanes[4]={{0,100,0,64},{0,100,0,64},{0,100,0,64},{0,100,0,64}};
static uint8_t od_editing;
/* 0 = synth only, 64 = centre, 128 = drums only. */
static uint8_t od_balance=64;
static uint32_t od_rng=0x936AF251u;
static uint32_t od_random(void) {
    od_rng^=od_rng<<13;od_rng^=od_rng>>17;od_rng^=od_rng<<5;return od_rng;
}
static void od_randomise(uint32_t lane) {
    if(lane>=4) return;
    uint16_t mask=0;
    for(uint32_t i=0;i<16;i++) if((od_random()&3u)==0) mask|=(uint16_t)(1u<<i);
    if(!mask) mask=(uint16_t)(1u<<(od_random()&15u));
    if(mask==od_lanes[lane].mask) mask^=(uint16_t)(1u<<(od_random()&15u));
    od_lanes[lane].mask=mask ? mask : od_lanes[lane].mask==1 ? 2 : 1;
}
#endif
