// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <catch2/catch_test_macros.hpp>

#include "video_core/vulkan_common/integrated_vram_cap.h"

namespace {

constexpr u64 GiB = u64{1} << 30;

} // namespace

TEST_CASE("Integrated GPU cache budgets scale down on low-memory hosts",
          "[video_core][integrated_vram_cap]") {
    using Vulkan::SelectIntegratedVramCap;

    // The minimum target (6 GiB RAM) gets a small cache to leave memory for the OS and game.
    CHECK(SelectIntegratedVramCap(false, false, 6 * GiB, true, 5 * GiB) == (3 * GiB) / 2);
    CHECK(SelectIntegratedVramCap(false, true, 6 * GiB, true, 5 * GiB) == 2 * GiB);

    // 10 GiB is the recommended low-end target, not a reason to consume most of system RAM.
    CHECK(SelectIntegratedVramCap(false, false, 10 * GiB, true, 8 * GiB) == 2 * GiB);
    CHECK(SelectIntegratedVramCap(false, true, 10 * GiB, true, 8 * GiB) == (5 * GiB) / 2);

    CHECK(SelectIntegratedVramCap(false, false, 14 * GiB, true, 8 * GiB) == (5 * GiB) / 2);
    CHECK(SelectIntegratedVramCap(false, true, 14 * GiB, true, 8 * GiB) == 3 * GiB);
    CHECK(SelectIntegratedVramCap(false, false, 16 * GiB, true, 12 * GiB) == 4 * GiB);
    CHECK(SelectIntegratedVramCap(false, true, 16 * GiB, true, 12 * GiB) == 6 * GiB);
}

TEST_CASE("Switch 2 integrated GPU cache cap requires enough host RAM and heap budget",
          "[video_core][integrated_vram_cap]") {
    using Vulkan::SelectIntegratedVramCap;

    CHECK(SelectIntegratedVramCap(true, false, 16 * GiB, true, 12 * GiB) == 4 * GiB);
    CHECK(SelectIntegratedVramCap(true, true, 16 * GiB, true, 12 * GiB) == 6 * GiB);
    CHECK(SelectIntegratedVramCap(true, false, 19 * GiB, false, 12 * GiB) == 4 * GiB);

    CHECK(SelectIntegratedVramCap(true, false, 24 * GiB, true, 10 * GiB) == 6 * GiB);
    CHECK(SelectIntegratedVramCap(true, true, 24 * GiB, true, 10 * GiB) == 8 * GiB);
    CHECK(SelectIntegratedVramCap(true, false, 20 * GiB, false, 12 * GiB) == 6 * GiB);
    CHECK(SelectIntegratedVramCap(true, true, 30 * GiB, false, 12 * GiB) == 8 * GiB);

    CHECK(SelectIntegratedVramCap(true, false, 32 * GiB, true, 10 * GiB - 1) == 4 * GiB);
    CHECK(SelectIntegratedVramCap(true, true, 32 * GiB, true, 8 * GiB) == 6 * GiB);
    CHECK(SelectIntegratedVramCap(true, false, 32 * GiB, true, -1) == 0);
    CHECK(SelectIntegratedVramCap(false, false, 32 * GiB, true, GiB - 1) == GiB - 1);
}
