#include "ReportCreatedMessage.h"

#include <stdexcept>

namespace dtp {

ReportCreatedMessage::ReportCreatedMessage(const DataFramePtr& dataFrame, const TextDocumentPtr& report)
    : Message(REPORT_CREATED_MESSAGE), _dataFrame(dataFrame), _report(report) {
    if (_report == nullptr) throw std::invalid_argument("ReportCreatedMessage requires a report document");
}

const TextDocumentPtr& ReportCreatedMessage::report() const {
    return _report;
}

const DataFramePtr& ReportCreatedMessage::dataFrame() const {
    return _dataFrame;
}

}  // namespace dtp
