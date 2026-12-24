/* SPDX-License-Identifier: MIT
 * NOBD-style co-registration, adapted from t3chnicallyinclined/GP2040-CE-NOBD
 * src/input/core/sync_window.c (classic fixed-window mode).
 * See LICENSE.NOBD. No eager commit, macros, or synthetic button presses.
 */
#pragma once
#include <stdint.h>

class NobdSyncWindow {
public:
    using Mask = uint64_t;
    static constexpr uint32_t maxDelayMs = 16;

    void reset() {
        committed = pending = 0;
        openedAt = 0;
        activeDelayUs = 0;
        open = false;
    }

    // Only the caller-selected attack GPIOs enter this state machine.
    // A bit may be published only while physically held.
    Mask step(Mask raw, uint32_t nowUs, uint32_t delayMs) {
        if (delayMs == 0) {
            reset();
            return raw;
        }
        if (delayMs > maxDelayMs) delayMs = maxDelayMs;
        const uint32_t windowUs = delayMs * 1000u;
        if (activeDelayUs != windowUs) {
            reset();
            activeDelayUs = windowUs;
        }
        committed &= raw;   // immediate release
        pending &= raw;     // discard released, not-yet-committed taps
        const Mask fresh = raw & ~committed & ~pending;
        if (fresh) {
            if (!open) {
                openedAt = nowUs;
                open = true;
            }
            pending |= fresh;
        }
        // Unsigned elapsed time is safe across the 32-bit timer wrap.
        if (open && uint32_t(nowUs - openedAt) >= windowUs) {
            committed |= pending;
            pending = 0;
            open = false;
        }
        return committed;
    }

private:
    Mask committed = 0;
    Mask pending = 0;
    uint32_t openedAt = 0;
    uint32_t activeDelayUs = 0;
    bool open = false;
};
