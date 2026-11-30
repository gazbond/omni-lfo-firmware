/* SPDX-License-Identifier: GPL-3.0-only
 * Installed into firmware/hal by the hardware build. Nested locks retain the mask.
 */
#ifndef OMNI_IRQ_H
#define OMNI_IRQ_H
static uint32_t omni_audio_lock(void)
{
#ifdef FM1_IRQ_TARGET
    uint32_t saved = FM1_ICFG(FM1_IRQ_ALNK0);
    fm1_irq_mask(FM1_IRQ_ALNK0);
    __asm__ volatile("csync" ::: "memory");
    return saved;
#else
    return 0;
#endif
}
static void omni_audio_unlock(uint32_t saved)
{
#ifdef FM1_IRQ_TARGET
    __asm__ volatile("csync" ::: "memory");
    FM1_ICFG(FM1_IRQ_ALNK0) = saved;
    __asm__ volatile("csync" ::: "memory");
#else
    (void)saved;
#endif
}
#endif
