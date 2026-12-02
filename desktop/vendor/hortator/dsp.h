/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Drum machine fork: 2026 DEADACTIVE */
/* Drum model building blocks, all fixed point. Envelopes are Q24 (ENV1 = full) and fall by a
 * per-sample factor from DECAY_K (Q16; index 0..127 = 5 ms .. 4 s to -60 dB, exponential). */
#define ENV1 (1 << 24)
#define ENV_END (1 << 10)                    /* -84 dB: the voice ends */
#define HZ(f) ((uint32_t)((f) * 97391.548))  /* phase increment of f Hz (2^32 / 44100); constants only */
#define CUT_ST 299                           /* dsvf cutoff units (0..127 << 8 = 30 Hz..16 kHz) per semitone */
/* cutoffs of the frequencies the models use: 127 * ln(f / 30) / ln(16000 / 30) << 8 */
#define CUT_600 15511
#define CUT_880 17494
#define CUT_1000 18156
#define CUT_1200 19100
#define CUT_2000 21745
#define CUT_3440 24553
#define CUT_4000 25334
#define CUT_6000 27433
#define CUT_7000 28232
#define CUT_7100 28305

static inline uint32_t dk(int32_t idx) { return DECAY_K[clamp(idx, 0, 127)]; }
static inline int32_t env_q15(int32_t e) { return e >> 9; }
static inline int32_t vel_gain(const dvoice_t *v) { return v->vel * 258; }       /* 127 -> 32766 */
static inline int32_t dnoise(dvoice_t *v) { return (int32_t)noise32(&v->rng) >> 16; }
static inline void env_step(dvoice_t *v, uint32_t i) { v->env[i] = mulq16(v->env[i], v->k[i]); }

/* Same Hortator pitch ratios, compressed to the one octave used by pow2_q16. */
static const uint32_t OD_POW2[192]={65549,65786,66024,66263,66503,66743,66984,67227,67470,67714,67959,68205,68451,68699,68947,69197,69447,69698,69950,70203,70457,70712,70968,71224,71482,71740,72000,72260,72522,72784,73047,73311,73576,73843,74110,74378,74647,74917,75188,75460,75732,76006,76281,76557,76834,77112,77391,77671,77952,78234,78516,78800,79085,79371,79659,79947,80236,80526,80817,81109,81403,81697,81993,82289,82587,82886,83185,83486,83788,84091,84395,84701,85007,85314,85623,85933,86243,86555,86868,87182,87498,87814,88132,88451,88770,89092,89414,89737,90062,90387,90714,91042,91372,91702,92034,92367,92701,93036,93372,93710,94049,94389,94731,95073,95417,95762,96108,96456,96805,97155,97506,97859,98213,98568,98925,99282,99642,100002,100364,100727,101091,101456,101823,102192,102561,102932,103304,103678,104053,104429,104807,105186,105567,105948,106332,106716,107102,107489,107878,108268,108660,109053,109447,109843,110240,110639,111039,111441,111844,112248,112654,113062,113471,113881,114293,114706,115121,115538,115955,116375,116796,117218,117642,118068,118495,118923,119353,119785,120218,120653,121089,121527,121967,122408,122851,123295,123741,124188,124637,125088,125541,125995,126450,126908,127367,127827,128290,128754,129219,129687,130156,130626};
static uint32_t pow2_q16(int32_t d16)
{
    uint32_t u = (uint32_t)(d16 + 192 * 16), oct = u / 192u;     /* no loop for negative d16 */
    uint32_t r = OD_POW2[u % 192u];   /* 2^(d/192) via the pitch table */
    return oct >= 16u ? r << (oct - 16u) : r >> (16u - oct);
}

/* inc * 2^(semis / 12); at trigger time only (a divide in pow2_q16, a 64-bit product) */
static uint32_t inc_tune(uint32_t inc, int32_t semis)
{
    return (uint32_t)(((uint64_t)inc * pow2_q16(clamp(semis, -48, 48) * 16)) >> 16);
}

/* TUNE as the models read it: the knob plus the playing step's note offset (a drum: +-24 semitones) */
static inline int32_t dm_tune(const od_track_t *t) { return t->p[P_E0] + clamp(t->nt, -24, 24); }

/* Simper SVF as tsvf (dsp.c), with the band-pass and high-pass outputs */
static void dsvf_coef(dsvf_t *c, int32_t cut, int32_t reso)       /* cut 0..127 << 8, reso 0..127 */
{
    tsvf_t t;
    tsvf_coef(&t, cut, reso);
    c->a1 = t.a1;
    c->a2 = t.a2;
    c->a3 = t.a3;
    c->k = 8192 - reso * 7600 / 127;          /* damping, Q12, as tsvf_coef */
}

static inline int32_t dsvf_tick(const dsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2, int32_t *bp, int32_t *hp)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    *bp = v1;
    *hp = in - ((c->k * v1) >> 12) - v2;
    return v2;
}

/* add one model sample to the output: velocity, voice level; remembers it for the declick */
static inline void dm_put(dvoice_t *v, int32_t *out, uint32_t i, int32_t x)
{
    x = mulq15(mulq15(x, vel_gain(v)), VOICE_FS);
    out[i] += x;
    v->last = x;
}

static inline void dm_end(dvoice_t *v)
{
    v->active = 0;
    v->last = 0;
}

