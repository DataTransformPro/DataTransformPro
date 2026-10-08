#ifndef DTP_REPORTCREATEDMESSAGE_H
#define DTP_REPORTCREATEDMESSAGE_H
#include "core/Message.h"
#include "core/MessageTypes.h"
#include "model/dataframe/DataFrame.h"

#include <QTextDocument>
#include <memory>

namespace dtp {

using TextDocumentPtr = std::shared_ptr<QTextDocument>;

/**
 * Published when a report plugin has generated a report for a dataframe.
 * QTextDocument is a QObject and can't be copied, so the document is shared: subscribers may keep the
 * pointer to display the report after publish() returns. The document must have no QObject parent.
 */
class ReportCreatedMessage : public Message {
    DataFramePtr _dataFrame;
    TextDocumentPtr _report;

   public:
    // throws std::invalid_argument if report is null
    ReportCreatedMessage(const DataFramePtr& dataFrame, const TextDocumentPtr& report);

    ~ReportCreatedMessage() override = default;

    const TextDocumentPtr& report() const;

    const DataFramePtr& dataFrame() const;

    static constexpr unsigned typeID = REPORT_CREATED_MESSAGE;

    ReportCreatedMessage(const ReportCreatedMessage&) = delete;

    ReportCreatedMessage(ReportCreatedMessage&&) = delete;

    ReportCreatedMessage& operator=(const ReportCreatedMessage&) = delete;

    ReportCreatedMessage& operator=(ReportCreatedMessage&&) = delete;
};

}  // namespace dtp

#endif
