#include <iostream>
#include <cpptrace/from_current.hpp>
#include <qapplication.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "app/DataTransformPro.h"
#include "io/Directory.h"
#include "system/CrashHelper.h"
#include "system/CrashReporter.h"
#include <QMessageBox>
#include <QSocketNotifier>
#ifdef DTP_OSX
#include <climits>
#include <mach-o/dyld.h>
#elif defined(DTP_LINUX)
#include <climits>
#include <unistd.h>
#elif defined(DTP_WINDOWS)
#include <windows.h>
#endif

using namespace dtp;

static auto logger = spdlog::basic_logger_mt("Application", LOG_FILE());
static auto fatalLogger = spdlog::basic_logger_mt("FatalError", FATAL_ERROR_LOG_FILE());

static void logFatal(const std::string& message) {
    try {
        fatalLogger->critical(message);
        fatalLogger->flush();
    } catch (const std::exception& e) {
        std::cerr << "Failed to write fatal error to log " << FATAL_ERROR_LOG_FILE() << ": " << e.what() << std::endl;
    }
}

// QMessageBox requires a live QApplication; fall back to stderr if we're crashing
// before one exists.
static void showFatalDialog(const QString& title, const QString& message) {
    if (qApp) {
        QMessageBox msg;
        msg.setIcon(QMessageBox::Critical);
        msg.setWindowTitle(title);
        msg.setStyleSheet("QLabel#qt_msgbox_label{min-width: 400px;}");
        msg.setText(message);
        msg.setStandardButtons(QMessageBox::Ok);
        msg.setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        msg.exec();
    } else {
        std::cerr << title.toStdString() << ": " << message.toStdString() << std::endl;
    }
}

// trace is the stack captured where the exception was thrown (by CPPTRACE_CATCH in main()), since
// by the time we get here the stack has already unwound.
static void processException(const std::exception_ptr& eptr, const std::string& trace) {
    try {
        if (eptr) {
            std::rethrow_exception(eptr);
        }
    } catch (const std::exception& e) {
        logFatal(std::string("Fatal error: ") + e.what() + "\n" + trace);
        showFatalDialog("Fatal Error", QString("The application encountered an unrecoverable error:\n\n%1\n\n"
                                               "It will now close.")
                                           .arg(e.what()));
    } catch (...) {
        logFatal("Fatal error: unknown exception\n" + trace);
        showFatalDialog("Fatal Error", "An unknown error occurred.");
    }
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--crash-report") {
        return runCrashReportMode(argc, argv);
    }
    // TODO configure this
    spdlog::flush_every(std::chrono::seconds(1));
    spdlog::set_level(spdlog::level::debug);

#ifdef DTP_OSX
    // Resolve the absolute exe path once, up front, so crashHandler() (which runs in a
    // signal handler and must not resolve or allocate paths itself) has it ready.
    char exePathBuf[PATH_MAX];
    uint32_t exePathSize = sizeof(exePathBuf);
    if (_NSGetExecutablePath(exePathBuf, &exePathSize) == 0) {
        setCrashReportExePath(exePathBuf);
    }
#elif defined(DTP_LINUX)
    // /proc/self/exe is the standard way to resolve the running executable's absolute
    // path on Linux - readlink() does not null-terminate, so do that manually.
    char exePathBuf[PATH_MAX];
    ssize_t exePathLen = readlink("/proc/self/exe", exePathBuf, sizeof(exePathBuf) - 1);
    if (exePathLen != -1) {
        exePathBuf[exePathLen] = '\0';
        setCrashReportExePath(exePathBuf);
    }
#elif defined(DTP_WINDOWS)
    // GetModuleFileName resolves the running executable's absolute path on Windows.
    char exePathBuf[MAX_PATH];
    DWORD exePathLen = GetModuleFileNameA(nullptr, exePathBuf, sizeof(exePathBuf));
    if (exePathLen > 0 && exePathLen < sizeof(exePathBuf)) {
        setCrashReportExePath(exePathBuf);
    }
#endif
    if (!installCrashHandler()) logger->warn("Crash handler could not be fully installed - some fatal signals will not produce a crash report");
    std::shared_ptr<QApplication> app;
    // CPPTRACE_TRY/CATCH capture the stack at the throw point - a plain try/catch only sees the
    // already-unwound stack. No return inside the TRY block (the MSVC macro wraps it in lambdas).
    int exitCode = EXIT_FAILURE;
    CPPTRACE_TRY {
        logger->info("----------------- STARTING DATA TRANSFORM PRO -----------------");
        logger->flush();
        app = std::make_shared<QApplication>(argc, argv);

        // SIGINT/SIGTERM: request a clean shutdown through the Qt event loop rather than
        // the crash-handler's exit() path (see CrashHelper.h).
        int termFd = installTerminationHandler();
        if (termFd >= 0) {
            auto* termNotifier = new QSocketNotifier(termFd, QSocketNotifier::Read, app.get());
            QObject::connect(termNotifier, &QSocketNotifier::activated, app.get(), [rawApp = app.get()]() {
                drainTerminationSignal();
                rawApp->quit();
            });
        } else {
            logger->warn("installTerminationHandler failed - SIGINT/SIGTERM will fall back to default OS termination");
        }

        DataTransformPro dtpApplication(app);
        dtpApplication.loadConfig(homeDirectory());
        dtpApplication.show();
        exitCode = app->exec();
    }
    CPPTRACE_CATCH(...) {
        const std::exception_ptr eptr = std::current_exception();
        processException(eptr, cpptrace::from_current_exception().to_string());
        spdlog::shutdown();
        return EXIT_FAILURE;
    }
    return exitCode;
}