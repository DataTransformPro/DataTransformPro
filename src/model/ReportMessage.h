#ifndef DTP_REPORTMESSAGE_H
#define DTP_REPORTMESSAGE_H
#include "Report.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

/**
 * Published when the user asks to save a report to a file.
 * QTextDocument is a QObject and can't be copied, so the document is shared.
 */
class SaveReportMessage : public Message {
    TextDocumentPtr _report;

   public:
    // throws std::invalid_argument if report is null
    explicit SaveReportMessage(const TextDocumentPtr& report);

    ~SaveReportMessage() override = default;

    const TextDocumentPtr& report() const;

    static constexpr unsigned typeID = SAVE_REPORT_MESSAGE;

    SaveReportMessage(const SaveReportMessage&) = delete;

    SaveReportMessage(SaveReportMessage&&) = delete;

    SaveReportMessage& operator=(const SaveReportMessage&) = delete;

    SaveReportMessage& operator=(SaveReportMessage&&) = delete;
};

/**
 * Published when the user asks to delete a report. Subscribers remove it from the tree and the workspace.
 */
class DeleteReportMessage : public Message {
    TextDocumentPtr _report;

   public:
    // throws std::invalid_argument if report is null
    explicit DeleteReportMessage(const TextDocumentPtr& report);

    ~DeleteReportMessage() override = default;

    const TextDocumentPtr& report() const;

    static constexpr unsigned typeID = DELETE_REPORT_MESSAGE;

    DeleteReportMessage(const DeleteReportMessage&) = delete;

    DeleteReportMessage(DeleteReportMessage&&) = delete;

    DeleteReportMessage& operator=(const DeleteReportMessage&) = delete;

    DeleteReportMessage& operator=(DeleteReportMessage&&) = delete;
};

}  // namespace dtp

#endif
