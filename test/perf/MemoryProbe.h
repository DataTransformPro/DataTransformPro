#ifndef DTP_MEMORYPROBE_H
#define DTP_MEMORYPROBE_H
#include "core/Global.h"

namespace dtp::perf {

// Process memory, in bytes. All values are 0 when the platform query fails.
// RSS includes touched pages of memory-mapped files (the CSV itself), which the OS can drop at
// any time - footprint excludes them and is the closer measure of memory the app really owns.
struct MemorySample {
    size64 footprint = 0;  // macOS phys_footprint / Linux smaps_rollup Anonymous / Windows PrivateUsage
    size64 rss = 0;        // current resident set / working set
    size64 peakRss = 0;    // process lifetime peak resident set / working set
};

MemorySample sampleMemory();

}  // namespace dtp::perf

#endif
