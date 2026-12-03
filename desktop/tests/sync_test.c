/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_FMINI_ONLY 1
#include "ui_test.c"
#include "fmini_rec.c"
#include "fmini_bank.c"
#include "fmini_app.c"
#include <assert.h>

int main(void)
{
    for(uint32_t i=0;i<G_COUNT;i++) song.g[i]=GP[i].def;
    panel_init();fb_names_init();fa_init();os_init();
    fa_preset(2); /* Live preview reproduction: PLUCK ARP, including its effects. */
    os_length=os_length_requested=1;
    os_steps[0]=(os_step_t){0,4,3,OS_PLAY,0,0,0,OS_ARP_ADAPT};
    on_source=0;on_length=16;on_division=2;
    const uint16_t tempos[]={30,80,97,120,137,173,299};
    for(uint32_t k=0;k<sizeof tempos/sizeof *tempos;k++) {
        os_bpm=tempos[k];os_request=1;
        uint32_t first=on_triggers;
        for(uint32_t block=0;block<FS*90u/32u;block++) {
            uint32_t before=od_revision;
            events_block(32);
            uint32_t expected=1u+(uint64_t)block*32u*os_bpm*4u/(FS*60u);
            assert(on_triggers-first==expected);
            assert((od_revision!=before)==(on_triggers-first!=
                (block ? 1u+(uint64_t)(block-1)*32u*os_bpm*4u/(FS*60u) : 0u)));
        }
    }
    /* Each displayed straight/triplet rate is an exact fraction of the beat. */
    const uint8_t num[]={1,1,1,1,1,1,2,4,8,16,4,2,1,8,16,32};
    const uint8_t den[]={1,2,4,8,3,6,1,1,1,1,3,3,12,3,3,3};
    for(uint32_t div=0;div<16;div++) {
        os_bpm=137;on_division=div;os_request=1;
        uint32_t first=on_triggers;
        for(uint32_t block=0;block<FS*30u/32u;block++) {
            events_block(32);
            uint32_t expected=1u+(uint64_t)block*32u*137u*den[div]/((uint64_t)FS*60u*num[div]);
            assert(on_triggers-first==expected);
        }
    }
    /* A tempo edit takes effect on harmony immediately, without restarting it. */
    os_bpm=120;os_request=1;events_block(32);
    for(int i=0;i<100;i++) events_block(32);
    uint64_t phase=os_phase;
    os_bpm=173;events_block(32);
    assert(os_phase==phase+32u*173u);
    puts("sync: exact shared boundaries for 90 seconds at seven tempos, all 16 straight/triplet rates and immediate chord tempo edits OK");
}
