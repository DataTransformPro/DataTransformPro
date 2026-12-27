#include "CrashReporter.h"

#include <cpptrace/cpptrace.hpp>
#include <ctime>
#include <cstdio>
#include <fstream>
#include <thread>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFont>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSysInfo>
#include <QTextStream>
#include <QVBoxLayout>

#include "CrashHelper.h"
#include "io/Directory.h"
#include "math/Hash.h"
#ifdef DTP_OSX
#include <sys/sysctl.h>
#elif defined(DTP_LINUX)
#include <unistd.h>
#elif defined(DTP_WINDOWS)
#include <windows.h>
#endif

namespace dtp {

// The recipient for the "Email Crash Report" button below - the developer's own address,
// so a crash on a dev machine can be forwarded without setting up an SMTP dependency.
static constexpr std::string_view CRASH_REPORT_EMAIL = "smerzlia@gmail.com";

QString lastCrashEntry(const QString& fullLog) {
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
    const int64 pages = sysconf(_SC_PHYS_PAGES);
    const int64 pageSize = sysconf(_SC_PAGE_SIZE);
    return (pages > 0 && pageSize > 0) ? static_cast<quint64>(pages) * static_cast<quint64>(pageSize) : 0;
#elif defined(DTP_WINDOWS)
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    return GlobalMemoryStatusEx(&status) ? static_cast<quint64>(status.ullTotalPhys) : 0;
#else
    return 0;
#endif
}

size32 computerFingerprint() {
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

void resolveRawCrashDump() {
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

int runCrashReportMode(int argc, char* argv[]) {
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
        showEmailComposeDialog(QString::fromUtf8(CRASH_REPORT_EMAIL), subject, body);
    }
    return 0;
}

}  // namespace dtp
