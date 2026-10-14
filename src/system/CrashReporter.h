#ifndef DTP_SYSTEM_CRASH_REPORTER_H
#define DTP_SYSTEM_CRASH_REPORTER_H
#include <QString>

#include "core/Global.h"

namespace dtp {

// Entry point used when crashHandler() (CrashHelper.cpp) re-launches this same executable
// with --crash-report after a fatal signal. Deliberately minimal - it must not touch
// DataTransformPro/Workspace/loadConfig or anything else that could plausibly have been
// involved in the crash it's reporting on. Runs as a normal (non-signal-handler) process, so
// ordinary Qt/file I/O is fine. Creates its own QApplication and returns the process exit code.
int runCrashReportMode(int argc, char* argv[]);

// crashHandler() (CrashHelper.cpp) runs in signal context, so it can only capture a raw,
// unresolved backtrace (cpptrace::safe_generate_raw_trace) and write it via write() to
// CRASH_RAW_DUMP_FILE() - symbolicating it there would allocate, which risks deadlocking if
// the crash happened inside malloc itself. Does the actual symbolication/formatting in the
// freshly relaunched --crash-report process, where ordinary allocation and file I/O are safe
// again, then appends the result to FATAL_ERROR_LOG_FILE() and removes the raw dump.
void resolveRawCrashDump();

// fatal_error.log accumulates one entry per crash (resolveRawCrashDump() appends, never
// truncates - crashHandler() only writes the raw dump), each starting with a "[timestamp] signal SIGXXX (...)" header line. A
// report about *this* crash should only include the most recent entry, not the whole history.
// Returns fullLog unchanged if it has no such header.
QString lastCrashEntry(const QString& fullLog);

// A coarse hardware/software fingerprint for a crash report, built only from OS name/version,
// CPU core count, and total RAM via crc32() (math/Hash.h). Deliberately excludes anything that
// could identify the user or single out this specific machine - no hostname, MAC address,
// serial number, or username - so this only says "what kind of machine", not "whose machine",
// letting reports be grouped by machine class without violating anyone's privacy.
size32 computerFingerprint();

}  // namespace dtp

#endif
