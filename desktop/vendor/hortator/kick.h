/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Drum machine fork: 2026 DEADACTIVE
 * Selected unchanged function bodies from Hortator 44c9ad4aa57bebf63f412bd552e57143c30b4065.
 * Types are provided by the Omni adapter; see SOURCES.md. */
static void body_render(track_t *t, dvoice_t *v, int32_t *out, uint32_t n)
{
    uint32_t i;
    int32_t drv = v->x[2];
    (void)t;
    for (i = 0; i < n; i++) {
        uint32_t inc = v->inc[0] + (uint32_t)(v->x[0] >> 8) * (uint32_t)(v->env[1] >> 16);
        int32_t x = mulq15(sine_i(v->ph[0]), env_q15(v->env[0])), c;
        if (v->x[3] == 1)
            c = sine_i(v->ph[1]);
        else if (v->x[3] == 2) {
            int32_t bp, hp;
            c = dsvf_tick(&v->c[0], dnoise(v), &v->f[0], &v->f[1], &bp, &hp);
        } else
            c = dnoise(v);
        x += mulq15(mulq15(c, env_q15(v->env[2])), v->x[1]);
        v->ph[0] += inc;
        v->ph[1] += v->inc[1];
        if (drv)
            x = softclip(x + ((x * drv) >> 6));
        dm_put(v, out, i, x);
        env_step(v, 0);
        env_step(v, 1);
        env_step(v, 2);
    }
    if (v->env[0] < ENV_END && v->env[2] < ENV_END)
        dm_end(v);
}


static void k909_trigger(track_t *t, dvoice_t *v)
{
    const int16_t *p = &t->p[P_E0];
    v->inc[0] = inc_tune(HZ(52), dm_tune(t));
    v->x[0] = (int32_t)inc_tune(HZ(4) * (uint32_t)p[2], dm_tune(t));   /* up to ~500 Hz above */
    v->env[0] = v->env[1] = v->env[2] = ENV1;
    v->k[0] = dk(50 + p[1] * 60 / 127);
    v->k[1] = dk(10 + p[4] * 50 / 127);
    v->k[2] = dk(0);
    v->x[1] = p[3] * 200;
    v->x[2] = p[5];
    v->x[3] = 0;
}
