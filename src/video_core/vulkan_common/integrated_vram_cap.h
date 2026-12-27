// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include "common/common_types.h"

namespace Vulkan {

// Integrated GPUs share system RAM, so a fixed 4-6 GiB cache allowance is unsafe on small-RAM
// machines. Keep the renderer's working set bounded by installed host RAM and the currently
// available Vulkan heap budget. This is a cache budget, not a reservation.
[[nodiscard]] constexpr u64 SelectIntegratedVramCap(bool is_switch2, bool aggressive,
                                                    u64 host_ram_bytes, bool host_ram_installed,
                                                    s64 available_memory) {
    constexpr u64 GiB = u64{1} << 30;
    if (available_memory <= 0) {
        return 0;
    }

    u64 cap{};
    // 6 GiB is the low-memory floor. Leave room for Windows/Linux, the emulator, game data,
    // audio and other applications; aggressive mode is deliberately only a small increase.
    if (host_ram_bytes < 8 * GiB) {
        cap = aggressive ? 2 * GiB : (3 * GiB) / 2;
    } else if (host_ram_bytes < 12 * GiB) {
        cap = aggressive ? (5 * GiB) / 2 : 2 * GiB;
    } else if (host_ram_bytes < 16 * GiB) {
        cap = aggressive ? 3 * GiB : (5 * GiB) / 2;
    } else {
        // Larger Switch 2 workloads need more cache, but only when the OS reports enough usable
        // device heap budget. Installed and managed RAM have different safety margins.
        const u64 min_ram = host_ram_installed ? 24 * GiB : 20 * GiB;
        if (is_switch2 && host_ram_bytes >= min_ram &&
            available_memory >= static_cast<s64>(10 * GiB)) {
            cap = aggressive ? 8 * GiB : 6 * GiB;
        } else {
            cap = aggressive ? 6 * GiB : 4 * GiB;
        }
    }

    return (std::min)(cap, static_cast<u64>(available_memory));
}

} // namespace Vulkan
