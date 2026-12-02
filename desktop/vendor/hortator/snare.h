/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Drum machine fork: 2026 DEADACTIVE
 * Selected unchanged function bodies from Hortator 44c9ad4aa57bebf63f412bd552e57143c30b4065.
 * Types are provided by the Omni adapter; see SOURCES.md. */
static void snare_render(track_t *t, dvoice_t *v, int32_t *out, uint32_t n)
{
    uint32_t i;
    (void)t;
    for (i = 0; i < n; i++) {
        int32_t bp, hp, lp, nz, x;
        x = mulq15(mulq15(sine_i(v->ph[0]), env_q15(v->env[0])), v->x[0]) +
            mulq15(mulq15(sine_i(v->ph[1]), env_q15(v->env[1])), v->x[1]);
        v->ph[0] += v->inc[0];
        v->ph[1] += v->inc[1];
        lp = dsvf_tick(&v->c[0], dnoise(v), &v->f[0], &v->f[1], &bp, &hp);
        if (v->x[3]) {
            dsvf_tick(&v->c[1], lp, &v->f[2], &v->f[3], &bp, &hp);
            nz = hp;
        } else {
            nz = bp;
        }
        x += mulq15(mulq15(nz, env_q15(v->env[2])), v->x[2]);
        dm_put(v, out, i, x);
        env_step(v, 0);
        env_step(v, 1);
        env_step(v, 2);
    }
    if (v->env[0] < ENV_END && v->env[1] < ENV_END && v->env[2] < ENV_END)
        dm_end(v);
}


static void s808_trigger(track_t *t, dvoice_t *v)
{
    const int16_t *p = &t->p[P_E0];
    v->inc[0] = inc_tune(HZ(173), dm_tune(t));
    v->inc[1] = inc_tune(HZ(336), dm_tune(t));
    v->env[0] = v->env[1] = v->env[2] = ENV1;
    v->k[0] = v->k[1] = dk(33);                      /* ~29 ms, as measured on a TR-808 */
    v->k[2] = dk(40 + p[1] * 50 / 127);
    v->x[0] = 32767 - p[2] * 200;
    v->x[1] = 8000 + p[2] * 190;
    v->x[2] = p[3] * 258;
    v->x[3] = 0;
    dsvf_coef(&v->c[0], CUT_4000 + (p[4] - 64) * 80, 40);
}
