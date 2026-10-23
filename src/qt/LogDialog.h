
#ifndef DTP_LOGDIALOG_H
#define DTP_LOGDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <filesystem>
#include <string>
#include <vector>

QT_BEGIN_NAMESPACE

namespace Ui {
class LogDialog;
}

QT_END_NAMESPACE

namespace dtp {

// one parsed log entry: "[date] [module] [severity] message" (spdlog default pattern), or a
// CrashReporter "[date] signal SIGxxx" line whose following stack trace lines join its message
struct LogEntry {
    std::string date;
    std::string severity;
    std::string module;
    std::string message;
};

// parses only the last maxLines lines of the file, so large logs open quickly. Lines in neither
// pattern (interleaved writes, stack traces not following a crash line) are skipped.
std::vector<LogEntry> parseLogFile(const std::filesystem::path& path, std::size_t maxLines);

// shows the application log and the fatal error log, each in its own tab, loaded on creation
class LogDialog : public QDialog {
    Q_OBJECT

   public:
    explicit LogDialog(QWidget* parent = nullptr);
    ~LogDialog() override;

   private:
    static void fillTable(QTableWidget* table, std::vector<LogEntry> entries);

    Ui::LogDialog* ui;
};
}  // namespace dtp

#endif  // DTP_LOGDIALOG_H
