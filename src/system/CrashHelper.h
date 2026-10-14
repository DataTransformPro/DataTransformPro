#ifndef DTP_APP_CRASH_HELPER_H
#define DTP_APP_CRASH_HELPER_H
#include "core/Global.h"

namespace dtp {

// POSIX only for now: on Windows (DTP_WINDOWS) the install*() functions are stubs that report
// failure (installThreadAltStack() returns true) and setCrashReportExePath() is a no-op.

// Human-readable name for a signal number, e.g. "SIGSEGV (Segmentation fault)". Pure/allocation-free,
// so it's safe to call both from crashHandler() (signal context) and from the relaunched
// --crash-report process (CrashReporter.cpp) when formatting the resolved crash entry.
const char* getSignalName(int sig);

// Installs an alternate signal stack for the calling thread so crashHandler() can still run
// (and report) after a stack overflow on it. sigaltstack() is per-thread and not inherited by
// new threads, so call this at the start of every QThread::run(); installCrashHandler() covers
// the thread that calls it. Returns false if sigaltstack() fails.
bool installThreadAltStack();

// Returns false if the alternate signal stack or any of the fatal-signal handlers could not be
// installed (the ones that could be are left in place).
bool installCrashHandler();

// Installs handlers for SIGINT/SIGTERM that request a clean Qt shutdown instead of
// treating them as crashes (crashHandler is not async-signal-safe and has no Qt cleanup).
// Returns the read end of a self-pipe; call after QApplication exists, hook a
// QSocketNotifier on the returned fd, and call drainTerminationSignal() + quit() on
// readyRead. Returns -1 on failure (pipe() or fcntl() error).
int installTerminationHandler();
void drainTerminationSignal();

// Records the absolute path to the current executable so crashHandler() can re-launch it
// with --crash-report after a fatal signal, to show a crash dialog from a clean process
// instead of the corrupted one. Must be called before installCrashHandler(); the signal
// handler itself must not resolve/allocate this path since it runs in a async-signal-unsafe
// context. Silently disables the crash-report relaunch (falls back to a plain exit) if the
// path is null, does not fit the internal PATH_MAX buffer (rejected, never truncated), or is
// never set.
void setCrashReportExePath(const char* path);

// Upper bound on frames captured for the raw (unsymbolicated) dump written from the signal
// handler - a fixed-size buffer so no allocation is needed in signal context. Shared with the
// relaunched reporter in CrashReporter.cpp, which clamps the frame count read back from the dump to it.
constexpr size32 MAX_RAW_CRASH_FRAMES = 128;

}  // namespace dtp

#endif
