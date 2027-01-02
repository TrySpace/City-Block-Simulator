#include "measure.h"

#include <algorithm>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace viewer {
namespace {

// Seconds of CPU the process has used, over all its threads.
double cpuSeconds() {
#if defined(_WIN32)
    FILETIME created, exited, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return 0;
    const auto seconds = [](const FILETIME& t) {  // in steps of 100 ns
        return static_cast<double>((static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 1e7;
    };
    return seconds(kernel) + seconds(user);
#else
    return 0;
#endif
}

}  // namespace

CpuMeter::CpuMeter() : began_(Clock::now()), stretch_(began_), beganCpu_(cpuSeconds()), stretchCpu_(beganCpu_) {}

void CpuMeter::sample() {
    const auto now = Clock::now();
    const double seconds = std::chrono::duration<double>(now - stretch_).count();
    if (seconds < 1) return;
    const double cpu = cpuSeconds();
    maximum_ = std::max(maximum_, (cpu - stretchCpu_) / seconds * 100);
    stretch_ = now;
    stretchCpu_ = cpu;
}

double CpuMeter::average() const {
    const double seconds = std::chrono::duration<double>(Clock::now() - began_).count();
    return seconds > 0 ? (cpuSeconds() - beganCpu_) / seconds * 100 : 0;
}

// A run shorter than a stretch, or whose busiest part was its unfinished last one, still has a
// maximum no lower than its average.
double CpuMeter::maximum() const { return std::max(maximum_, average()); }

double peakMemoryMb() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof counters;
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof counters);
    return static_cast<double>(counters.PeakWorkingSetSize) / 1e6;
#else
    return 0;
#endif
}

unsigned processors() { return std::max(1u, std::thread::hardware_concurrency()); }

}  // namespace viewer
