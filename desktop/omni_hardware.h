/* SPDX-License-Identifier: GPL-3.0-only
 * Serialize panel edits with the audio ISR, keeping USB and input scanning live.
 * Panel encoder helpers re-enable global interrupts, so mask the audio source.
 */
#ifndef OMNI_HARDWARE_H
#define OMNI_HARDWARE_H
#include "omni_irq.h"
static void omni_hw_keyboard(uint32_t edges)
{
    uint32_t saved = omni_audio_lock();
    omni_keyboard(edges);
    omni_audio_unlock(saved);
}
static int omni_hw_input(uint32_t pressed)
{
    /* omni_open closes GLO. Flush its dirty settings before masking audio;
     * the later fa_gl_close then has no flash work inside the critical section. */
    uint32_t exit=(1u<<panel.btn[B_HOME])|(1u<<panel.btn[B_LFO])|(1u<<panel.btn[B_EDIT])|
        (1u<<panel.btn[B_SCL])|(1u<<panel.btn[B_FX])|(1u<<panel.btn[B_ENV])|(1u<<panel.btn[B_GLO])|(1u<<panel.btn[B_SAVE]);
    if(((pressed>>panel.btn[B_HOME])&1u) || (((pressed>>panel.btn[B_SEQ])&1u) && omni_page!=OMNI_SEQ) ||
       (((pressed>>panel.btn[B_ARP])&1u) && omni_page!=OMNI_ARP) || (omni_page && (pressed&exit)))
        fa_cfg_save();
    uint32_t saved = omni_audio_lock();
    int consumed = omni_preview_input(pressed);
    omni_audio_unlock(saved);
    return consumed;
}
#endif
