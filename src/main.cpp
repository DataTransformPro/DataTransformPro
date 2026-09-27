#include <iostream>
#include <fstream>
#include <cpptrace/cpptrace.hpp>
#include <qfile.h>
#include <qapplication.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "app/DataTransformPro.h"
#include "io/Directory.h"
#include "system/CrashHelper.h"
#include "math/Hash.h"
#include <QMessageBox>
#include <QPushButton>
#include <QSocketNotifier>
#include <QTextStream>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFont>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QSysInfo>
#include <thread>
#ifdef DTP_OSX
#include <mach-o/dyld.h>
#include <sys/sysctl.h>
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
        QMessageBox::critical(nullptr, title, message);
    } else {
        std::cerr << title.toStdString() << ": " << message.toStdString() << std::endl;
    }
}

static void processException(const std::exception_ptr& eptr) {
    try {
        if (eptr) {
            std::rethrow_exception(eptr);
        }
    } catch (const std::exception& e) {
        logFatal(std::string("Fatal error: ") + e.what());
        showFatalDialog("Fatal Error", QString("The application encountered an unrecoverable error:\n\n%1\n\n"
                                               "It will now close.")
                                           .arg(e.what()));
    } catch (...) {
        logFatal("Fatal error: unknown exception");
        showFatalDialog("Fatal Error", "An unknown error occurred.");
    }
}

// The recipient for the "Email Crash Report" button below - the developer's own address,
// so a crash on a dev machine can be forwarded without setting up an SMTP dependency.
const char* const CRASH_REPORT_EMAIL = "smerzlia@gmail.com";

// fatal_error.log accumulates one entry per crash (crashHandler() in CrashHelper.cpp appends,
// never truncates), each starting with a "[timestamp] signal SIGXXX (...)" header line. A
// report about *this* crash should only include the most recent entry, not the whole history.
static QString lastCrashEntry(const QString& fullLog) {
    static const QRegularExpression headerPattern(R"(^\[[^\]]*\]\s+signal\b.*$)", QRegularExpression::MultilineOption);
    qsizetype lastStart = -1;
    QRegularExpressionMatchIterator it = headerPattern.globalMatch(fullLog);
    while (it.hasNext()) {
        lastStart = it.next().capturedStart();
    }
    return lastStart >= 0 ? fullLog.mid(lastStart) : fullLog;
}

// Total physical RAM in bytes - one input to computerFingerprint() below. Returns 0 if it
// can't be determined rather than throwing/asserting (this is diagnostic-only data).
static quint64 totalPhysicalMemoryBytes() {
#ifdef DTP_OSX
    int64_t memSize = 0;
    size_t len = sizeof(memSize);
    return sysctlbyname("hw.memsize", &memSize, &len, nullptr, 0) == 0 ? static_cast<quint64>(memSize) : 0;
#elif defined(DTP_LINUX)
    long pages = sysconf(_SC_PHYS_PAGES);
    long pageSize = sysconf(_SC_PAGE_SIZE);
    return (pages > 0 && pageSize > 0) ? static_cast<quint64>(pages) * static_cast<quint64>(pageSize) : 0;
#elif defined(DTP_WINDOWS)
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    return GlobalMemoryStatusEx(&status) ? static_cast<quint64>(status.ullTotalPhys) : 0;
#else
    return 0;
#endif
}

// A coarse hardware/software fingerprint for a crash report, built only from OS name/version,
// CPU core count, and total RAM via crc32() (math/Hash.h). Deliberately excludes anything that
// could identify the user or single out this specific machine - no hostname, MAC address,
// serial number, or username - so this only says "what kind of machine", not "whose machine",
// letting reports be grouped by machine class without violating anyone's privacy.
static size32 computerFingerprint() {
    QString info = QString("%1|%2|%3").arg(QSysInfo::prettyProductName()).arg(std::thread::hardware_concurrency()).arg(totalPhysicalMemoryBytes());
    return crc32(info.toStdString());
}

// Shows the recipient, subject, and crash details for the user to copy into their own email
// client - not sent automatically (mailto: handoff proved unreliable across mail clients/OSes,
// see git history). All three fields stay editable/selectable so the user can tweak or copy
// exactly what they need before closing.
static void showEmailComposeDialog(const QString& toAddress, const QString& subject, const QString& body) {
    QDialog dialog;
    dialog.setWindowTitle("Email Crash Report");

    auto* instructions = new QLabel("Copy these details into your email client and send me an email manually");
    QFont instructionsFont = instructions->font();
    instructionsFont.setBold(true);
    instructions->setFont(instructionsFont);
    instructions->setAlignment(Qt::AlignHCenter);

    auto* toEdit = new QLineEdit(toAddress);
    auto* subjectEdit = new QLineEdit(subject);
    auto* bodyEdit = new QPlainTextEdit(body);

    constexpr int FIELD_WIDTH = 500;
    bodyEdit->setMinimumSize(FIELD_WIDTH, 300);
    toEdit->setMinimumWidth(FIELD_WIDTH);
    subjectEdit->setMinimumWidth(FIELD_WIDTH);

    auto* form = new QFormLayout;
    form->addRow("To:", toEdit);
    form->addRow("Subject:", subjectEdit);
    form->addRow("Details:", bodyEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(instructions);
    layout->addLayout(form);
    layout->addWidget(buttons);

    dialog.exec();
}

// crashHandler() (CrashHelper.cpp) runs in signal context, so it can only capture a raw,
// unresolved backtrace (cpptrace::safe_generate_raw_trace) and write it via write() to
// CRASH_RAW_DUMP_FILE() - symbolicating it there would allocate, which risks deadlocking if
// the crash happened inside malloc itself. Do the actual symbolication/formatting here, in
// the freshly relaunched --crash-report process, where ordinary allocation and file I/O are
// safe again, then append the result to FATAL_ERROR_LOG_FILE() and remove the raw dump.
static void resolveRawCrashDump() {
    std::ifstream rawFile(CRASH_RAW_DUMP_FILE(), std::ios::binary);
    if (!rawFile.is_open()) {
        return;
    }

    int sig = 0;
    std::size_t numFrames = 0;
    rawFile.read(reinterpret_cast<char*>(&sig), sizeof(sig));
    rawFile.read(reinterpret_cast<char*>(&numFrames), sizeof(numFrames));
    if (!rawFile.good()) {
        // truncated/corrupt header - nothing trustworthy to report, and don't leave it behind
        rawFile.close();
        std::remove(CRASH_RAW_DUMP_FILE().c_str());
        return;
    }

    if (numFrames > MAX_RAW_CRASH_FRAMES) numFrames = MAX_RAW_CRASH_FRAMES;

    cpptrace::raw_trace rawTrace;
    if (rawFile && numFrames > 0) {
        rawTrace.frames.resize(numFrames);
        rawFile.read(reinterpret_cast<char*>(rawTrace.frames.data()), numFrames * sizeof(cpptrace::frame_ptr));
        // a truncated dump leaves the tail zero-filled - keep only the frames that were really read
        numFrames = static_cast<std::size_t>(rawFile.gcount()) / sizeof(cpptrace::frame_ptr);
        rawTrace.frames.resize(numFrames);
    }
    rawFile.close();
    std::remove(CRASH_RAW_DUMP_FILE().c_str());

    std::ofstream logFile(FATAL_ERROR_LOG_FILE(), std::ios::app);
    if (!logFile.is_open()) {
        return;
    }
    std::time_t now = std::time(nullptr);
    char timestamp[20];
    std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    logFile << "[" << timestamp << "] signal " << getSignalName(sig) << "\n";
    if (numFrames == 0 && !cpptrace::can_signal_safe_unwind()) {
        // Not a bug in the capture above - this build of cpptrace has no signal-safe unwind
        // back-end for this platform (e.g. the execinfo back-end cpptrace auto-selects on
        // macOS), so crashHandler() could only ever record 0 raw frames. See the
        // CPPTRACE_UNWIND_WITH_LIBUNWIND cmake option if full traces are needed here.
        logFile << "(no stack trace: this platform's cpptrace build has no signal-safe unwinder)\n";
    } else {
        rawTrace.resolve().print(logFile);
    }
}

// Entry point used when crashHandler() (CrashHelper.cpp) re-launches this same executable
// after a fatal signal. Deliberately minimal - it must not touch DataTransformPro/Workspace/
// loadConfig or anything else that could plausibly have been involved in the crash it's
// reporting on. Runs as a normal (non-signal-handler) process, so ordinary Qt/file I/O is fine.
static int runCrashReportMode(int argc, char* argv[]) {
    QApplication app(argc, argv);

    resolveRawCrashDump();

    QString fullLog;
    QFile logFile(QString::fromStdString(FATAL_ERROR_LOG_FILE()));
    if (logFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        fullLog = QTextStream(&logFile).readAll();
    }
    QString detail = lastCrashEntry(fullLog);

    QMessageBox box(QMessageBox::Critical, "DataTransformPro Crashed",
                    QString("DataTransformPro crashed and had to close.\n\n"
                            "Crash details were saved to:\n%1")
                        .arg(QString::fromStdString(FATAL_ERROR_LOG_FILE())));
    box.setDetailedText(detail);
    // QMessageBox is fixed-size by default (its layout uses QLayout::SetFixedSize), which
    // truncates long crash details - relax that constraint and enable a size grip so the
    // whole error message can be read.
    box.setSizeGripEnabled(true);
    if (auto* gridLayout = qobject_cast<QGridLayout*>(box.layout())) {
        gridLayout->setSizeConstraint(QLayout::SetNoConstraint);
    }
    box.resize(700, 500);
    const QPushButton* emailButton = box.addButton("Email Crash Report", QMessageBox::ActionRole);
    box.addButton(QMessageBox::Close);
    box.exec();

    if (box.clickedButton() == emailButton) {
        const QString machineId = QString::number(computerFingerprint(), 16).rightJustified(8, '0').toUpper();
        const QString subject = QString("[%1] DataTransformPro Crash Report").arg(machineId);
        const QString body = QString("Operating System: %1\n\n%2").arg(QSysInfo::prettyProductName(), detail);
        showEmailComposeDialog(CRASH_REPORT_EMAIL, subject, body);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--crash-report") {
        return runCrashReportMode(argc, argv);
    }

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
    try {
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

        // TODO configure this
        spdlog::flush_every(std::chrono::seconds(1));
        spdlog::set_level(spdlog::level::debug);
        return app->exec();
    } catch (...) {
        const std::exception_ptr eptr = std::current_exception();
        processException(eptr);
        spdlog::shutdown();
        return EXIT_FAILURE;
    }
}