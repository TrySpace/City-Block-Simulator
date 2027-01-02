#pragma once

// What a benchmark run costs the machine: CPU time and memory of this process alone.
#include <chrono>

namespace viewer {

// CPU use since construction, in percent of one core. sample() is called as often as convenient;
// the maximum is over stretches of a second, shorter ones being too coarse to mean anything.
class CpuMeter {
public:
    CpuMeter();
    void sample();
    double average() const;
    double maximum() const;

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point began_, stretch_;
    double beganCpu_, stretchCpu_, maximum_ = 0;
};

// The most memory the process has had resident, in MB.
double peakMemoryMb();
// Logical processors: percent of one core divided by this is percent of the whole CPU.
unsigned processors();

}  // namespace viewer
