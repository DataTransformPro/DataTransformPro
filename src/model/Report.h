#ifndef DTP_REPORT_H
#define DTP_REPORT_H
#include "core/Id.h"

#include <QTextDocument>
#include <nlohmann/json_fwd.hpp>

namespace dtp {
using TextDocumentPtr = std::shared_ptr<QTextDocument>;

Id getReportId(const TextDocumentPtr& doc);

void setReportId(QTextDocument& doc, const Id& id);

// id of the dataframe the report was generated from - empty for reports saved before it was stored
Id getReportDataFrameId(const TextDocumentPtr& doc);

void setReportDataFrameId(QTextDocument& doc, const Id& dataFrameId);

void saveReport(const TextDocumentPtr& doc, nlohmann::ordered_json& reportArray);

TextDocumentPtr loadReport(const nlohmann::ordered_json& reportData);

}  // namespace dtp
#endif  // DTP_REPORT_H
