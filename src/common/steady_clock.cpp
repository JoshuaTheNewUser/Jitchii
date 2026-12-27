// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-2.0-or-later

#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

#include "common/steady_clock.h"

namespace Common {

#ifdef _WIN32
static s64 WindowsQueryPerformanceFrequency() {
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
}

static s64 WindowsQueryPerformanceCounter() {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

static s64 GetSystemTimeNS() {
    // GetSystemTimePreciseAsFileTime is only available on Windows 8+. Resolve it
    // dynamically so the Windows 7 SDK/API baseline does not need its declaration.
    using GetSystemTimePreciseAsFileTimeFn = VOID(WINAPI*)(LPFILETIME);
    static const auto precise_time = reinterpret_cast<GetSystemTimePreciseAsFileTimeFn>(
        GetProcAddress(GetModuleHandleW(L"Kernel32.dll"), "GetSystemTimePreciseAsFileTime"));

    FILETIME filetime;
    if (precise_time) {
        precise_time(&filetime);
    } else {
        // Windows 7 fallback: lower precision, but still a real wall-clock timestamp.
        GetSystemTimeAsFileTime(&filetime);
    }

    // FILETIME is measured in 100 ns units since 1601-01-01; convert to Unix nanoseconds.
    constexpr s64 Multiplier = 100;
    constexpr s64 WindowsEpochToUnixEpoch = 0x19DB1DED53E8000LL;
    const s64 ticks = (s64{filetime.dwHighDateTime} << 32) | filetime.dwLowDateTime;
    return Multiplier * (ticks - WindowsEpochToUnixEpoch);
}
#endif

SteadyClock::time_point SteadyClock::Now() noexcept {
#if defined(_WIN32)
    static const auto timer_freq = WindowsQueryPerformanceFrequency();
    const auto counter = WindowsQueryPerformanceCounter();
    const auto whole = (counter / timer_freq) * period::den;
    const auto part = (counter % timer_freq) * period::den / timer_freq;
    return time_point{duration{whole + part}};
#elif defined(__APPLE__)
    return time_point{duration{clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW)}};
#else
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return time_point{std::chrono::seconds{ts.tv_sec} + std::chrono::nanoseconds{ts.tv_nsec}};
#endif
}

RealTimeClock::time_point RealTimeClock::Now() noexcept {
#if defined(_WIN32)
    return time_point{duration{GetSystemTimeNS()}};
#elif defined(__APPLE__)
    return time_point{duration{clock_gettime_nsec_np(CLOCK_REALTIME)}};
#else
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return time_point{std::chrono::seconds{ts.tv_sec} + std::chrono::nanoseconds{ts.tv_nsec}};
#endif
}

std::chrono::nanoseconds HostSuspendedTime() noexcept {
#ifdef __linux__
    const auto now = [](clockid_t clock) {
        timespec ts{};
        clock_gettime(clock, &ts);
        return std::chrono::seconds{ts.tv_sec} + std::chrono::nanoseconds{ts.tv_nsec};
    };
    // Both count from boot, but only CLOCK_BOOTTIME goes on while the host sleeps. If this thread
    // was held up between the reads, that time would count as sleep, so read them again.
    while (true) {
        const auto awake = now(CLOCK_MONOTONIC);
        const auto total = now(CLOCK_BOOTTIME);
        if (now(CLOCK_MONOTONIC) - awake < std::chrono::milliseconds{10}) {
            return total - awake;
        }
    }
#else
    return {};
#endif
}

}; // namespace Common
