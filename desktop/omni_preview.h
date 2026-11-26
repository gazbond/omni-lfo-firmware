/* SPDX-License-Identifier: GPL-3.0-only
 * Desktop UI study. No chord generation, sequencing, second part or persistence.
 * Included inside FMini-1's app to reuse its actual fonts and drawing primitives. */
#ifndef OMNI_PREVIEW_H
#define OMNI_PREVIEW_H
enum { OMNI_OFF, OMNI_SEQ, OMNI_HARP, OMNI_BUILD, OMNI_HARMONY };
static uint8_t omni_page, omni_return = OMNI_SEQ, omni_cursor;
static int16_t omni_seq[4] = {3, 3, 4, 8};
static int16_t omni_harp[4] = {50, 100, 3, 0};
static int16_t omni_builder[4] = {0, 2, 67, 0};
static int16_t omni_harmony[4] = {0, 0, 0, 0};
static const char *const OMNI_DEG[] = {"I", "ii", "iii", "IV", "V", "vi", "vii"};
static const char *const OMNI_KEY[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const OMNI_SHAPE[] = {"TRI", "SINE", "UP", "DOWN"};
static const char *const OMNI_RATE[] = {"1/8", "1/4", "1/2", "1 BAR", "2 BAR", "4 BAR"};
static const char *const OMNI_EDIT[] = {"ROOT", "ADD", "REMOVE", "STORE", "CANCEL"};
static const char *const OMNI_SIZE[] = {"TRIAD", "7TH", "9TH", "11TH"};

static void omni_open(uint8_t page)
{
    if ((page == OMNI_BUILD || page == OMNI_HARMONY) &&
        (omni_page == OMNI_SEQ || omni_page == OMNI_HARP)) omni_return = omni_page;
    omni_page = page; omni_cursor = 0;
    fa_sv = fa_ar = fa_sq = fa_sc = fa_sq_rec = fa_tp = fmg_fx = 0;
    fa_arp_down = fa_seq_down = fa_rec_down = 0;
    fa_pp_until = fa_cpu_until = fa_msg_until = 0;
    fa_gl_close();
    ui.force = 1;
}

static void omni_turn(uint32_t row, int32_t s)
{
    int16_t *v = omni_page == OMNI_SEQ ? omni_seq : omni_page == OMNI_HARP ? omni_harp :
                 omni_page == OMNI_BUILD ? omni_builder : omni_harmony;
    static const int16_t lo[4][4] = {{1,0,1,1}, {0,0,0,0}, {0,0,0,0}, {0,0,-12,0}};
    static const int16_t hi[4][4] = {{16,6,16,16}, {100,100,5,3}, {6,3,127,4}, {11,1,12,1}};
    if (row >= 4) {
        omni_open(row == 4 ? OMNI_HARMONY : OMNI_BUILD);
        return;
    }
    v[row] = (int16_t)clamp((int32_t)v[row] + clamp(s, -128, 128), lo[omni_page-1][row], hi[omni_page-1][row]);
    if (omni_seq[0] > omni_seq[3]) omni_seq[0] = omni_seq[3];
    omni_cursor = (uint8_t)row;
    ui.force = 1;
}

static int omni_preview_input(uint32_t pressed)
{
    uint32_t k;
    int32_t s;
    /* Legacy sequencer/ARP cannot run behind an unwired replacement screen. */
    TSEL->p[P_AMODE] = TSEL->p[P_AHOLD] = 0;
    if ((pressed >> panel.btn[B_ARP]) & 1u) {
        omni_open(omni_page == OMNI_HARP ? OMNI_OFF : OMNI_HARP);
        return 1;
    }
    if ((pressed >> panel.btn[B_SEQ]) & 1u) {
        omni_open(omni_page == OMNI_SEQ ? OMNI_OFF : OMNI_SEQ);
        return 1;
    }
    if ((pressed >> panel.btn[B_REC]) & 1u) {
        omni_open(OMNI_BUILD);
        return 1;
    }
    if ((pressed >> panel.btn[B_PLAY]) & 1u) {
        if (!omni_page) omni_open(OMNI_SEQ);
        return 1; /* UI preview only: never request legacy transport. */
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
        uint32_t n = omni_page == OMNI_SEQ ? 6u : 5u;
        int32_t cursor = ((int32_t)omni_cursor + s % (int32_t)n + (int32_t)n) % (int32_t)n;
        omni_cursor = (uint8_t)cursor; ui.force = 1;
    }
    if ((s = panel_enc(EN_ALGO)) != 0) {
        if (omni_cursor == 4 && (omni_page == OMNI_BUILD || omni_page == OMNI_HARMONY))
            omni_open(omni_return);
        else omni_turn(omni_cursor, s);
    }
    for (k = 0; k < 4; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) omni_turn(k, s);
    (void)panel_enc(EN_PRESET); /* Preview controls cannot load or save a sound. */
    return 1;
}

static void omni_value(uint32_t k, char *b)
{
    if (omni_page == OMNI_SEQ) {
        if (k == 1) str_cpy(b, OMNI_DEG[omni_seq[k]], 16);
        else fmt_int(b, omni_seq[k]);
    } else if (omni_page == OMNI_HARP) {
        if (k == 2) str_cpy(b, OMNI_RATE[omni_harp[k]], 16);
        else if (k == 3) str_cpy(b, OMNI_SHAPE[omni_harp[k]], 16);
        else { fmt_int(b, omni_harp[k]); str_cpy(b + str_len(b), "%", 2); }
    } else if (omni_page == OMNI_BUILD) {
        if (k == 0) str_cpy(b, OMNI_DEG[omni_builder[k]], 16);
        else if (k == 1) str_cpy(b, OMNI_SIZE[omni_builder[k]], 16);
        else if (k == 3) str_cpy(b, OMNI_EDIT[omni_builder[k]], 16);
        else { str_cpy(b, OMNI_KEY[omni_builder[k] % 12], 16); fmt_int(b + str_len(b), omni_builder[k] / 12 - 1); }
    } else {
        if (k == 0) str_cpy(b, OMNI_KEY[omni_harmony[k]], 16);
        else if (k == 1) str_cpy(b, omni_harmony[k] ? "MINOR" : "MAJOR", 16);
        else if (k == 3) str_cpy(b, omni_harmony[k] ? "CHROM" : "DIAT", 16);
        else fmt_int(b, omni_harmony[k]);
    }
}

static void omni_preview_draw(void)
{
    static const char *const titles[] = {"", "CHORD SEQUENCER", "HARP ARPEGGIATOR", "CHORD BUILDER", "HARMONY"};
    static const char *const knobs[4][4] = {{"K1 STEP","K2 DEG","K3 BEATS","K4 LENGTH"},
        {"K1 OFFSET","K2 DEPTH","K3 RATE","K4 SHAPE"},
        {"K1 DEG","K2 SIZE","K3 NOTE","K4 EDIT"},
        {"K1 KEY","K2 SCALE","K3 TRANS","K4 ENTRY"}};
    const uint16_t bg = FA_RGB(0x1B,0x19,0x17);
    uint32_t i;
    char b[16];
    fa_frame(titles[omni_page]);
    fa_ctext(120, 53, &AF_X, "UI PREVIEW - PLAYBACK NOT WIRED", FA_OR);
    if (omni_page == OMNI_SEQ) {
        static const char *const examples[] = {"C", "Am", "F", "G"};
        fa_ctext(120, 67, &AF_X, "EXAMPLE CHORDS / NO PLAYHEAD", FA_MU);
        for (i = 0; i < 16; i++) {
            int32_t x = 21 + (int32_t)(i % 4) * 50, y = 80 + (int32_t)(i / 4) * 16;
            uint16_t c = i+1 == (uint32_t)omni_seq[0] ? FA_OR : i < (uint32_t)omni_seq[3] ? FA_RED : FA_LINE;
            cv_rrect(x, y, 47, 14, 3, c, bg);
            char cell[16];
            fmt_int(cell, (int32_t)i+1);
            str_cpy(cell + str_len(cell), " ", 2);
            str_cpy(cell + str_len(cell), i < (uint32_t)omni_seq[3] ? examples[i%4] : "-", 8);
            fa_ctext(x+23, y+2, &AF_X, cell, FA_CR);
        }
    } else if (omni_page == OMNI_HARP) {
        fa_ctext(120, 68, &AF_X, "PLANNED PART B: MONO / CROSS", FA_MU);
        for (i = 0; i < 192; i++) {
            int32_t h = (int32_t)(i % 96u); h = h < 48 ? h : 96-h;
            cv_pset(24+(int32_t)i, 124-h, FA_OR);
        }
        fa_ctext(120, 131, &AF_X, "EXAMPLE SWEEP - NO NOTES GENERATED", FA_MU);
    } else if (omni_page == OMNI_BUILD) {
        fa_ctext(120, 72, &AF_L, "Cmaj9", FA_CR);
        fa_ctext(120, 94, &AF_S, "C3 E3 G3 B3 D4 G4", FA_OR);
        fa_ctext(120, 116, &AF_X, "EXAMPLE: 6 NOTES / ROOT C3", FA_MU);
        fa_ctext(120, 130, &AF_X, "LATCH / ADD / REMOVE NOT WIRED", FA_MU);
    } else {
        fa_ctext(120, 75, &AF_L, OMNI_KEY[omni_harmony[0]], FA_OR);
        fa_ctext(120, 103, &AF_M, omni_harmony[1] ? "NATURAL MINOR" : "MAJOR", FA_CR);
        fa_ctext(120, 130, &AF_X, "PLANNED SHARED KEY FOR SEQ + ARP", FA_MU);
    }
    for (i = 0; i < 4; i++) {
        int32_t x = 37+(int32_t)i*55;
        fa_ctext(x, 151, &AF_X, knobs[omni_page-1][i], omni_cursor == i ? FA_OR : FA_MU);
        omni_value(i,b);
        fa_ctext(x, 168, &AF_S, b, FA_CR);
    }
    fa_ctext(120, 189, &AF_X, omni_cursor < 4 ? "SELECT: MORE / ALGO: EDIT" :
        omni_page == OMNI_BUILD || omni_page == OMNI_HARMONY ? "ALGO: BACK" :
        omni_cursor == 4 ? "ALGO: OPEN HARMONY" : "ALGO: OPEN BUILDER", omni_cursor >= 4 ? FA_OR : FA_MU);
    fa_ctext(120, 200, &AF_X, "HOME: SYNTH / PREVIEW VALUES ONLY", FA_MU);
}
#endif
