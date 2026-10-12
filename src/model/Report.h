#ifndef DTP_REPORT_H
#define DTP_REPORT_H
#include "core/Id.h"

#include <QTextDocument>
#include <nlohmann/json_fwd.hpp>

namespace dtp {
using TextDocumentPtr = std::shared_ptr<QTextDocument>;

QString getReportId(TextDocumentPtr doc);

void setReportId(QTextDocument& doc, const Id& id);

void saveReport(const TextDocumentPtr& doc, nlohmann::ordered_json& reportArray);

TextDocumentPtr loadReport(const nlohmann::ordered_json& reportData);

}  // namespace dtp
#endif  // DTP_REPORT_H
