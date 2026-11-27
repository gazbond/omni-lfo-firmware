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
    TSEL->p[P_AMODE] = 0;
    fpress(B_ARP);
    /* The new ARP destination must never enable the old arpeggiator. */
    assert(!TSEL->p[P_AMODE] && !fa_ar);
    fpress(B_SEQ);
    assert(!fa_sq && !fa_sc && !song.playing && !transport_req);
    fpress(B_PLAY);
    events_block(32); /* PLAY now schedules a poly chord, not only a screen. */
    {
        uint32_t gates = 0;
        for (i = 0; i < NVOICE; i++) gates += trk[1].v[i].gate != 0;
        assert(gates == 3);
    }
    fpress(B_PLAY);
    events_block(32);
    fpress(B_PLAY); events_block(32);
    assert(os_running);
    panic_req |= 1u; events_block(32);
    assert(!os_running && !os_note_count);
    fpress(B_REC);
    assert(!fa_sq_rec && !song.playing && !transport_req);
#ifdef OMNI_PREVIEW_H
    assert(omni_page == OMNI_BUILD);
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
    fpress(B_ARP);
    assert(omni_page == OMNI_HARP);
    fturn(EN_K1, 1000); assert(omni_harp[0] == 100);
    fturn(EN_K1, -1000); assert(omni_harp[0] == 0);
    ui.force = 1; fa_draw(); dump(out, 101);
    fpress(B_REC); assert(omni_page == OMNI_BUILD);
    assert(omni_return == OMNI_HARP);
    ui.force = 1; fa_draw(); dump(out, 102);
    fpress(B_SEQ);
    fturn(EN_SELECT, 4); fturn(EN_ALGO, 1);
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
