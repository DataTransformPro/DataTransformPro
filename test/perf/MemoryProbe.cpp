#include "MemoryProbe.h"

#if defined(DTP_OSX)
#include <mach/mach.h>
#include <sys/resource.h>
#elif defined(DTP_LINUX)
#include <fstream>
#include <string>
#include <sys/resource.h>
#elif defined(DTP_WINDOWS)
#include <windows.h>
#include <psapi.h>
#endif

namespace dtp::perf {

#if defined(DTP_OSX)

MemorySample sampleMemory() {
    MemorySample sample;
    task_vm_info_data_t info{};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &count) == KERN_SUCCESS) {
        sample.footprint = info.phys_footprint;
        sample.rss = info.resident_size;
    }
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) sample.peakRss = static_cast<size64>(usage.ru_maxrss);  // bytes on macOS
    return sample;
}

#elif defined(DTP_LINUX)

// value of a "Key:   1234 kB" line, in bytes; 0 if not found
static size64 procKiloBytes(const char* file, std::string_view key) {
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        if (line.starts_with(key) && line.size() > key.size() && line[key.size()] == ':') return std::stoull(line.substr(key.size() + 1)) * 1024;
    }
    return 0;
}

MemorySample sampleMemory() {
    MemorySample sample;
    sample.footprint = procKiloBytes("/proc/self/smaps_rollup", "Anonymous");
    sample.rss = procKiloBytes("/proc/self/status", "VmRSS");
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) sample.peakRss = static_cast<size64>(usage.ru_maxrss) * 1024;  // KB on Linux
    return sample;
}

#elif defined(DTP_WINDOWS)

MemorySample sampleMemory() {
    MemorySample sample;
    PROCESS_MEMORY_COUNTERS_EX counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters))) {
        sample.footprint = counters.PrivateUsage;
        sample.rss = counters.WorkingSetSize;
        sample.peakRss = counters.PeakWorkingSetSize;
    }
    return sample;
}

#else

MemorySample sampleMemory() {
    return {};
}

#endif

}  // namespace dtp::perf
