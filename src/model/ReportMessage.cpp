#include "ReportMessage.h"

#include <stdexcept>

namespace dtp {

SaveReportMessage::SaveReportMessage(const TextDocumentPtr& report) : Message(SAVE_REPORT_MESSAGE), _report(report) {
    if (_report == nullptr) throw std::invalid_argument("SaveReportMessage requires a report document");
}

const TextDocumentPtr& SaveReportMessage::report() const {
    return _report;
}

DeleteReportMessage::DeleteReportMessage(const TextDocumentPtr& report) : Message(DELETE_REPORT_MESSAGE), _report(report) {
    if (_report == nullptr) throw std::invalid_argument("DeleteReportMessage requires a report document");
}

const TextDocumentPtr& DeleteReportMessage::report() const {
    return _report;
}

}  // namespace dtp
