/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Drum machine fork: 2026 DEADACTIVE
 * Selected unchanged function bodies from Hortator 44c9ad4aa57bebf63f412bd552e57143c30b4065.
 * Types are provided by the Omni adapter; see SOURCES.md. */
static void tom_trigger(track_t *t, dvoice_t *v)
{
    const int16_t *p = &t->p[P_E0];
    v->inc[0] = inc_tune(HZ(120), dm_tune(t));
    v->x[0] = (int32_t)(v->inc[0] / 256u * (uint32_t)p[3]);      /* starts up to ~50 % higher */
    v->env[0] = v->env[1] = v->env[2] = ENV1;
    v->k[0] = dk(40 + p[1] * 50 / 127);
    v->k[1] = dk(40);
    v->k[2] = dk(45 + p[1] * 50 / 127);
    v->x[1] = p[2] * 60;
    v->x[2] = 0;
    v->x[3] = 2;
    dsvf_coef(&v->c[0], CUT_600, 0);
}
