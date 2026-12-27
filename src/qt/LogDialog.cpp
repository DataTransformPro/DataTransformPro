
#include "LogDialog.h"

#include <algorithm>
#include <fstream>
#include <string_view>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHeaderView>

#include "core/StrUtil.h"
#include "io/Directory.h"
#include "ui_LogDialog.h"
#include "widget/DialogHelper.h"

namespace dtp {

static constexpr int COLUMN_DATE = 0;
static constexpr int COLUMN_SEVERITY = 1;
static constexpr int COLUMN_MODULE = 2;
static constexpr int COLUMN_MESSAGE = 3;
// space above and below the text in each row, as in DataFrameTab
static constexpr int ROW_PADDING = 6;
// only the tail of each log is shown
static constexpr std::size_t MAX_LOG_LINES = 1000;
// CrashReporter writes "[date] signal SIGxxx" followed by the stack trace, one frame per line
static constexpr std::string_view CRASH_LINE_PREFIX = "signal ";
static constexpr std::string_view CRASH_MODULE = "CrashReporter";
static constexpr std::string_view CRASH_SEVERITY = "crash";

// reads a leading "[...]" field from line starting at pos; advances pos past it and the following space
static bool readBracketField(const std::string& line, std::size_t& pos, std::string& field) {
    if (pos >= line.size() || line[pos] != '[') return false;
    const std::size_t end = line.find(']', pos + 1);
    if (end == std::string::npos) return false;
    field = line.substr(pos + 1, end - pos - 1);
    pos = end + 1;
    if (pos < line.size() && line[pos] == ' ') pos++;
    return true;
}

// positions file at the start of its last maxLines lines by scanning backwards in blocks
static void seekToLastLines(std::ifstream& file, std::size_t maxLines) {
    constexpr std::streamoff BLOCK_SIZE = 64 * 1024;
    file.seekg(0, std::ios::end);
    std::streamoff end = file.tellg();
    if (end <= 0) return;

    // a trailing newline ends the last line rather than starting a new one
    file.seekg(end - 1);
    if (file.get() == '\n') end--;

    std::size_t newlines = 0;
    std::string block;
    std::streamoff pos = end;
    while (pos > 0) {
        const std::streamoff size = std::min(BLOCK_SIZE, pos);
        pos -= size;
        block.resize(static_cast<std::size_t>(size));
        file.seekg(pos);
        file.read(block.data(), size);
        for (std::streamoff i = size - 1; i >= 0; i--) {
            if (block[static_cast<std::size_t>(i)] == '\n' && ++newlines == maxLines) {
                file.seekg(pos + i + 1);
                return;
            }
        }
    }
    file.seekg(0);
}

std::vector<LogEntry> parseLogFile(const std::filesystem::path& path, std::size_t maxLines) {
    std::vector<LogEntry> entries;
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return entries;
    seekToLastLines(file, maxLines);

    std::string line;
    bool inCrashReport = false;
    while (std::getline(file, line)) {
        strutil::rtrim(line);
        if (line.empty()) continue;

        std::size_t pos = 0;
        LogEntry entry;
        if (!readBracketField(line, pos, entry.date)) {
            if (inCrashReport) entries.back().message += "\n" + line;
            continue;
        }
        inCrashReport = false;

        if (line.compare(pos, CRASH_LINE_PREFIX.size(), CRASH_LINE_PREFIX) == 0) {
            entry.module = CRASH_MODULE;
            entry.severity = CRASH_SEVERITY;
            entry.message = line.substr(pos);
            entries.push_back(std::move(entry));
            inCrashReport = true;
            continue;
        }
        if (!readBracketField(line, pos, entry.module)) continue;
        if (!readBracketField(line, pos, entry.severity)) continue;
        entry.message = line.substr(pos);
        entries.push_back(std::move(entry));
    }
    return entries;
}

LogDialog::LogDialog(QWidget* parent) : QDialog(parent), ui(new Ui::LogDialog) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->closeButton});
    fillTable(ui->messageTable, parseLogFile(LOG_FILE(), MAX_LOG_LINES));
    fillTable(ui->fatalTable, parseLogFile(FATAL_ERROR_LOG_FILE(), MAX_LOG_LINES));
}

LogDialog::~LogDialog() {
    delete ui;
}

void LogDialog::fillTable(QTableWidget* table, std::vector<LogEntry> entries) {
    // newest first; reversing before the stable sort keeps entries with the same timestamp newest first too
    std::ranges::reverse(entries);
    std::ranges::stable_sort(entries, std::ranges::greater{}, &LogEntry::date);

    const QFont fixedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const int lineHeight = std::max(QFontMetrics(table->font()).height(), QFontMetrics(fixedFont).height());
    table->setUpdatesEnabled(false);
    table->setWordWrap(false);
    table->verticalHeader()->setMinimumSectionSize(lineHeight);
    table->verticalHeader()->setDefaultSectionSize(lineHeight + ROW_PADDING);
    table->setRowCount(static_cast<int>(entries.size()));
    for (int row = 0; row < static_cast<int>(entries.size()); row++) {
        const LogEntry& entry = entries[row];
        table->setItem(row, COLUMN_DATE, new QTableWidgetItem(QString::fromStdString(entry.date)));
        table->setItem(row, COLUMN_SEVERITY, new QTableWidgetItem(QString::fromStdString(entry.severity)));
        table->setItem(row, COLUMN_MODULE, new QTableWidgetItem(QString::fromStdString(entry.module)));
        const QString message = QString::fromStdString(entry.message);
        auto* messageItem = new QTableWidgetItem(message);
        messageItem->setFont(fixedFont);
        // rows don't wrap, so the full text is in the tooltip; escaped so '<' in a message isn't read as
        // rich text, pre-wrap keeps stack trace line breaks and indentation but still wraps long lines
        messageItem->setToolTip("<p style=\"white-space:pre-wrap\">" + message.toHtmlEscaped() + "</p>");
        table->setItem(row, COLUMN_MESSAGE, messageItem);
        // crash entries span several lines (stack trace)
        const auto lines = static_cast<int>(std::ranges::count(entry.message, '\n')) + 1;
        if (lines > 1) table->setRowHeight(row, lines * lineHeight + ROW_PADDING);
    }
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->setVisible(false);
    table->resizeColumnToContents(COLUMN_DATE);
    table->resizeColumnToContents(COLUMN_SEVERITY);
    table->resizeColumnToContents(COLUMN_MODULE);
    table->horizontalHeader()->setSectionResizeMode(COLUMN_MESSAGE, QHeaderView::Stretch);
    table->setUpdatesEnabled(true);
    table->scrollToTop();
}
}  // namespace dtp
