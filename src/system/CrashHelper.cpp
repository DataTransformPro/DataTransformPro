#include "CrashHelper.h"

#include "io/Directory.h"

#include <array>
#include <climits>
#include <cstring>
#include <string>
#include <cpptrace/cpptrace.hpp>
#include <csignal>

#ifndef DTP_WINDOWS
#include <unistd.h>
#include <fcntl.h>

extern char** environ;
#endif

namespace dtp {

const char* getSignalName(int sig) {
    switch (sig) {
        case SIGABRT:
            return "SIGABRT (Abort)";
        case SIGFPE:
            return "SIGFPE (Floating point exception)";
        case SIGILL:
            return "SIGILL (Illegal instruction)";
        case SIGINT:
            return "SIGINT (Interrupt)";
        case SIGSEGV:
            return "SIGSEGV (Segmentation fault)";
        case SIGTERM:
            return "SIGTERM (Termination)";
#ifndef DTP_WINDOWS
        case SIGBUS:
            return "SIGBUS (Bus error)";
        case SIGQUIT:
            return "SIGQUIT (Quit)";
        case SIGTRAP:
            return "SIGTRAP (Trace/breakpoint trap)";
#endif
        default:
            return "Unknown signal";
    }
}

#ifdef DTP_WINDOWS
// Not yet implemented on Windows (fork/execve/sigaltstack/pipe are POSIX-only). The stubs
// report failure so main.cpp logs its existing warnings and falls back to default OS
// crash/termination handling. A future port could use SetUnhandledExceptionFilter() +
// CreateProcess() for the --crash-report relaunch.
void setCrashReportExePath(const char*) {
}

bool installThreadAltStack() {
    return true;  // nothing to install; not a failure worth warning about per thread
}

bool installCrashHandler() {
    return false;
}

int installTerminationHandler() {
    return -1;
}

void drainTerminationSignal() {
}

#else

namespace {
char s_crashReportExePath[PATH_MAX] = {};
char s_rawCrashDumpPath[PATH_MAX] = {};

// Size of the per-thread alternate signal stack installed by installThreadAltStack(). Fixed
// size rather than SIGSTKSZ: on newer glibc, SIGSTKSZ is a runtime function call, not a
// compile-time constant, so it can't size a static array.
constexpr std::size_t ALT_STACK_SIZE = 64 * 1024;

// How long crashHandler() lets fork() run before SIGALRM kills the process (see crashHandler()).
constexpr unsigned int CRASH_FORK_TIMEOUT_SECONDS = 5;
}  // namespace

void setCrashReportExePath(const char* path) {
    // Reject rather than truncate: execve() on a truncated path would launch the wrong file (or fail).
    if (path == nullptr || std::strlen(path) >= sizeof(s_crashReportExePath)) {
        s_crashReportExePath[0] = '\0';
        return;
    }
    std::strncpy(s_crashReportExePath, path, sizeof(s_crashReportExePath) - 1);
}

static void crashHandler(int sig) {
    // Only async-signal-safe work happens here: no allocation, no iostreams/std::ofstream,
    // no strftime/localtime, and no symbolication (cpptrace::generate_trace() resolves
    // symbols, which allocates). If the crash happened inside malloc itself (e.g. heap
    // corruption), re-entering allocation machinery here risks deadlocking or crashing
    // again before anything is reported. Capture only raw, unresolved addresses via
    // cpptrace's signal-safe API and write them out with raw write() calls; the relaunched
    // --crash-report process below (a normal, uncorrupted process) does the symbolication,
    // formatting, and file I/O.
    static cpptrace::frame_ptr rawFrames[MAX_RAW_CRASH_FRAMES];
    std::size_t numFrames = cpptrace::safe_generate_raw_trace(rawFrames, MAX_RAW_CRASH_FRAMES);

    if (s_rawCrashDumpPath[0] != '\0') {
        int fd = ::open(s_rawCrashDumpPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) {
            ssize_t ignored = ::write(fd, &sig, sizeof(sig));
            ignored = ::write(fd, &numFrames, sizeof(numFrames));
            ignored = ::write(fd, rawFrames, numFrames * sizeof(cpptrace::frame_ptr));
            (void)ignored;
            ::close(fd);
        }
    }

    // Re-launch ourselves in --crash-report mode so a crash dialog is shown from a fresh,
    // uncorrupted process rather than trying to pop a QMessageBox from here - Qt's dialog
    // and event-loop machinery is not async-signal-safe. posix_spawn() is NOT on POSIX's
    // async-signal-safe function list (see signal-safety(7)) - its internal locking/allocation
    // can deadlock or corrupt state if the crashing thread was already inside related libc
    // machinery, exactly the hazard this handler exists to avoid. fork() isn't fully safe either:
    // POSIX.1-2024 dropped it from the async-signal-safe list because it runs atfork handlers,
    // and on macOS/glibc those take the malloc locks - a crash inside malloc can deadlock right
    // here. _Fork() (glibc 2.34+) skips the atfork handlers, so it's used where available; macOS
    // has no equivalent, so there an alarm() bounds the residual risk - if fork() hangs, the
    // default SIGALRM action kills the process instead of leaving it wedged. The child does
    // nothing but call execve() immediately - no malloc, no other library calls - and doesn't
    // inherit the alarm; execve() itself is documented async-signal-safe. Deliberately not
    // waited on: the parent exits immediately below and the relaunched process is already
    // independent by then. That process resolves the raw dump above into a symbolicated stack
    // trace and appends it to FATAL_ERROR_LOG_FILE() before showing the dialog.
    if (s_crashReportExePath[0] != '\0') {
        char* const spawnArgv[] = {s_crashReportExePath, const_cast<char*>("--crash-report"), nullptr};
        struct sigaction alarmDefault{};
        alarmDefault.sa_handler = SIG_DFL;
        sigemptyset(&alarmDefault.sa_mask);
        sigaction(SIGALRM, &alarmDefault, nullptr);
        alarm(CRASH_FORK_TIMEOUT_SECONDS);
#if defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 34))
        pid_t pid = _Fork();
#else
        pid_t pid = fork();
#endif
        if (pid == 0) {
            execve(s_crashReportExePath, spawnArgv, environ);
            _exit(127);  // execve() only returns on failure
        }
    }

    // _Exit() skips atexit handlers and static-destructor teardown. exit() would run
    // Qt's internal per-thread cleanup for whichever thread happened to catch the signal
    // (which may be a worker QThread mid-run()), producing "QThread::wait: Thread tried
    // to wait on itself" and hanging - not safe to do from an arbitrary crash context.
    std::_Exit(1);
}

bool installThreadAltStack() {
    // Alternate signal stack for crashHandler(): a stack-overflow SIGSEGV/SIGBUS is delivered on
    // the thread's own (exhausted) stack unless one of these is installed - without it, the
    // handler itself would fault immediately, and the very crash this file exists to catch would
    // go unreported. sigaltstack() is per-thread (new threads start with none), so each thread
    // needs its own buffer - thread_local also keeps two threads overflowing at once from sharing
    // one stack. The buffer lives until the thread exits, after which no signal can reach it.
    // An alternate stack already installed on this thread (e.g. by AddressSanitizer, which
    // munmap()s whatever stack is registered when the thread exits) is kept rather than replaced,
    // whatever its size: GCC's ASan on Linux installs only 32 KB, and replacing it makes ASan abort
    // on thread exit trying to munmap() t_altStack.
    stack_t current{};
    if (sigaltstack(nullptr, &current) == 0 && !(current.ss_flags & SS_DISABLE)) {
        return true;
    }

    thread_local std::array<char, ALT_STACK_SIZE> t_altStack{};
    stack_t altStack{};
    altStack.ss_sp = t_altStack.data();
    altStack.ss_size = t_altStack.size();
    altStack.ss_flags = 0;
    return sigaltstack(&altStack, nullptr) == 0;
}

/**
 * list of funcs which are safe to use here - https://www.man7.org/linux/man-pages/man7/signal-safety.7.html
 * @param sig
 */
bool installCrashHandler() {
    // Resolved once here, in normal (non-signal) context, so crashHandler() itself never
    // needs to build a path (std::string concatenation/filesystem calls are not
    // async-signal-safe).
    std::strncpy(s_rawCrashDumpPath, CRASH_RAW_DUMP_FILE().c_str(), sizeof(s_rawCrashDumpPath) - 1);

    // Give the crash handler a valid stack to run on even when the crashing thread's own
    // stack is exhausted (a stack overflow is one of the most common real-world SIGSEGV causes).
    // Covers the calling thread only - worker threads call installThreadAltStack() themselves.
    bool ok = installThreadAltStack();

    struct sigaction action{};
    action.sa_handler = crashHandler;
    action.sa_flags = SA_ONSTACK;
    sigemptyset(&action.sa_mask);

    // SIGINT/SIGTERM are normal termination requests, not crashes - they're handled
    // separately by installTerminationHandler() so the Qt event loop can shut down cleanly.
    for (const int sig : {SIGABRT, SIGFPE, SIGILL, SIGSEGV, SIGBUS, SIGQUIT}) {
        if (sigaction(sig, &action, nullptr) != 0) ok = false;
    }
    return ok;
}

namespace {
int s_terminationPipe[2] = {-1, -1};

void terminationSignalHandler(int sig) {
    char byte = static_cast<char>(sig);
    ssize_t ignored = ::write(s_terminationPipe[1], &byte, 1);  // write() is async-signal-safe
    (void)ignored;
}
}  // namespace

int installTerminationHandler() {
    if (::pipe(s_terminationPipe) != 0) {
        return -1;
    }
    // if either end fails to go non-blocking, drainTerminationSignal()'s read() loop could
    // block indefinitely once the pipe is empty - bail out rather than install a handler that
    // can hang the caller
    if (::fcntl(s_terminationPipe[0], F_SETFL, O_NONBLOCK) != 0 || ::fcntl(s_terminationPipe[1], F_SETFL, O_NONBLOCK) != 0) {
        ::close(s_terminationPipe[0]);
        ::close(s_terminationPipe[1]);
        s_terminationPipe[0] = s_terminationPipe[1] = -1;
        return -1;
    }

    // sigaction rather than signal(): signal()'s handler-reset and syscall-restart behaviour varies by platform
    struct sigaction action{};
    action.sa_handler = terminationSignalHandler;
    action.sa_flags = SA_RESTART;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, nullptr) != 0 || sigaction(SIGTERM, &action, nullptr) != 0) {
        ::close(s_terminationPipe[0]);
        ::close(s_terminationPipe[1]);
        s_terminationPipe[0] = s_terminationPipe[1] = -1;
        return -1;
    }

    return s_terminationPipe[0];
}

void drainTerminationSignal() {
    char buf[16];
    while (::read(s_terminationPipe[0], buf, sizeof(buf)) > 0) {
    }
}

#endif  // DTP_WINDOWS

}  // namespace dtp
