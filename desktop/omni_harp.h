/* SPDX-License-Identifier: GPL-3.0-only
 * Mono LFO / timed glissando / bisbigliando harp. Automatic with the chord transport; no screen-clock timing. */
#ifndef OMNI_HARP_H
#define OMNI_HARP_H
#include "omni_sequence.h"
static int16_t oh_controls[4] = {50,100,3,0}; /* offset %, depth %, cycle, shape */
static uint8_t oh_low=48, oh_high=72;
static uint16_t oh_gate_ms=120;
static uint8_t oh_mode=1, oh_fill=1; /* LFO, GLISS, BISB; fill sweep period */
static uint16_t oh_rate_ms=80;
static uint8_t oh_velocity_low=88, oh_velocity_high=88, oh_velocity=88;
static uint8_t oh_old_mode=255, oh_first, oh_last;
static int8_t oh_direction=1;
static uint64_t oh_elapsed;
static uint8_t oh_pool[128], oh_count, oh_note=128, oh_index=128, oh_on;
static uint16_t oh_mask;
static uint8_t oh_old_low=255, oh_old_high=255;
static uint64_t oh_phase, oh_period;
static uint32_t oh_gate_left, oh_plucks;

static int32_t oh_lfo(uint32_t phase)
{
    if (oh_controls[3]==2) return (int32_t)phase-32768;
    if (oh_controls[3]==3) return 32767-(int32_t)phase;
    if (oh_controls[3]==1) {
        /* Bhaskara sine approximation, shifted to start at the bottom. */
        uint32_t p=(phase+49152u)&65535u, x=p&32767u;
        uint64_t product=(uint64_t)x*(32768u-x);
        int32_t value=(int32_t)(32768u*16*product/(5ull*32768*32768-4*product));
        return p<32768 ? value : -value;
    }
    return phase<32768 ? (int32_t)phase*2-32768 : 98303-(int32_t)phase*2;
}

static void oh_release(os_emit_t emit)
{
    if (oh_note<128) emit(0,oh_note);
    oh_note=128; oh_gate_left=0;
}

static void oh_pluck(uint32_t index, uint32_t rate, os_emit_t emit)
{
    oh_release(emit); oh_index=(uint8_t)index;
    oh_velocity=oh_first==oh_last ? oh_velocity_low : (uint8_t)((int32_t)oh_velocity_low+
        ((int32_t)oh_velocity_high-oh_velocity_low)*(int32_t)(index-oh_first)/(oh_last-oh_first));
    oh_note=oh_pool[index]; emit(1,oh_note); oh_plucks++;
    oh_gate_left=rate*oh_gate_ms/1000;
}

static void oh_tick(uint32_t n, uint32_t rate, os_emit_t emit)
{
    static const uint8_t beats2[6]={1,2,4,8,16,32};
    uint32_t i, phase, index;
    uint16_t mask=0;
    uint64_t period=(uint64_t)rate*60*beats2[oh_controls[2]];
    int64_t position;
    if (!os_running) {
        oh_release(emit); oh_on=0; oh_phase=0; oh_period=period; oh_index=128; return;
    }
    if (!oh_on) { oh_on=1; oh_index=128; oh_mask=65535; oh_phase=0; oh_old_mode=255; }
    if (oh_period && period!=oh_period) oh_phase=oh_phase*period/oh_period;
    oh_period=period;
    for(i=0;i<os_note_count;i++) mask |= (uint16_t)(1u<<(os_notes[i]%12));
    if(mask!=oh_mask || oh_low!=oh_old_low || oh_high!=oh_old_high) {
        oh_release(emit); oh_count=0; oh_index=128; oh_elapsed=0;
        oh_mask=mask; oh_old_low=oh_low; oh_old_high=oh_high;
        for(i=oh_low;i<=oh_high && i<128;i++)
            if(mask&(1u<<(i%12))) oh_pool[oh_count++]=(uint8_t)i;
    }
    if(oh_gate_left) {
        if(oh_gate_left<=n) oh_release(emit);
        else oh_gate_left-=n;
    }
    if(oh_old_mode!=oh_mode) { oh_release(emit); oh_index=128; oh_elapsed=0; oh_old_mode=oh_mode; }
    if(oh_count && oh_mode) {
        int32_t low=oh_controls[0]*2-oh_controls[1], high=oh_controls[0]*2+oh_controls[1];
        uint8_t first=(uint8_t)(((low<0 ? 0 : low>200 ? 200 : low)*(oh_count-1)+100)/200);
        uint8_t last=(uint8_t)(((high<0 ? 0 : high>200 ? 200 : high)*(oh_count-1)+100)/200);
        uint64_t interval;
        uint32_t steps;
        if(first!=oh_first || last!=oh_last) { oh_index=128; oh_elapsed=0; }
        oh_first=first; oh_last=last;
        if(oh_index==128) {
            oh_direction=oh_controls[3]==3 ? -1 : 1;
            oh_pluck(oh_direction<0 ? last : first,rate,emit);
        }
        /* Fill is one end-to-end traversal; RATE is the fixed inter-note time.
         * Retain fractional time and visit every crossed note, bounded per block. */
        interval=oh_mode==1 && oh_fill ? period/(last>first ? last-first : 1) :
            (uint64_t)rate*oh_rate_ms*os_bpm*2/1000;
        if(!interval) interval=1;
        oh_elapsed+=(uint64_t)n*os_bpm*2;
        for(steps=0;oh_elapsed>=interval && steps<128;steps++) {
            int32_t next=oh_index;
            oh_elapsed-=interval;
            if(oh_mode==2) next=oh_index==first ? last : first;
            else if(first!=last) {
                next+=oh_direction;
                if(next>last || next<first) {
                    if(oh_controls[3]<2) { oh_direction=-oh_direction; next=oh_index+oh_direction; }
                    else next=oh_direction>0 ? first : last;
                }
            }
            if(first!=last || oh_mode==2) oh_pluck((uint32_t)next,rate,emit);
        }
        return;
    }
    phase=(uint32_t)(oh_phase*65536/period);
    position=(int64_t)oh_controls[0]*65535/100 + (int64_t)oh_controls[1]*oh_lfo(phase)*65535/(200*32768);
    if(position<0) position=0;
    if(position>65535) position=65535;
    if(oh_count) {
        index=(uint32_t)(position*(oh_count-1)+32767)/65535;
        if(index!=oh_index) {
            oh_first=0; oh_last=oh_count-1;
            oh_pluck(index,rate,emit);
        }
    }
    oh_phase=(oh_phase+(uint64_t)n*os_bpm*2)%period;
}
#endif
