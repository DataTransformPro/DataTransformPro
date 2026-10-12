#include "Report.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <nlohmann/json.hpp>
#include "core/Format.h"
#include "LoadException.h"
#include "io/Directory.h"

namespace {
const char* REPORT_ID = "id";
const char* REPORT_DATAFRAME_ID = "dataFrameId";
}
namespace dtp {

constexpr std::string_view REPORT_JSON_ID = "id";
constexpr std::string_view REPORT_JSON_HTML = "html";
constexpr std::string_view REPORT_JSON_DATAFRAME_ID = "dataFrameId";

static auto logger = spdlog::basic_logger_mt("Report", LOG_FILE());

QString getReportId(TextDocumentPtr doc) {
    return doc->property(REPORT_ID).toString();
}

void setReportId(QTextDocument& doc, const Id& id) {
    doc.setProperty(REPORT_ID, QString::fromStdString(id));
}

Id getReportDataFrameId(const TextDocumentPtr& doc) {
    return doc->property(REPORT_DATAFRAME_ID).toString().toStdString();
}

void setReportDataFrameId(QTextDocument& doc, const Id& dataFrameId) {
    doc.setProperty(REPORT_DATAFRAME_ID, QString::fromStdString(dataFrameId));
}

void saveReport(const TextDocumentPtr& doc, nlohmann::ordered_json& reportArray) {
    if (doc == nullptr) {
        logger->warn("Null report not saved");
        return;
    }
    nlohmann::ordered_json reportData;
    reportData[REPORT_JSON_ID] = getReportId(doc).toStdString();
    reportData[REPORT_JSON_DATAFRAME_ID] = getReportDataFrameId(doc);
    reportData[REPORT_JSON_HTML] = doc->toHtml().toStdString();
    reportArray.push_back(reportData);
}

// load report saved by saveReport(), restoring its content and id
TextDocumentPtr loadReport(const nlohmann::ordered_json& reportData) {
    std::string id;
    try {
        id = reportData.at(REPORT_JSON_ID);
        const std::string html = reportData.at(REPORT_JSON_HTML);
        if (id.empty()) {
            logger->error("Invalid report in workspace: no id in workspace config");
            throw LoadException("Report has no id");
        }

        TextDocumentPtr doc = std::make_shared<QTextDocument>();
        doc->setHtml(QString::fromStdString(html));
        setReportId(*doc, id);
        // optional - older workspace files do not have it
        if (reportData.contains(REPORT_JSON_DATAFRAME_ID)) setReportDataFrameId(*doc, reportData.at(REPORT_JSON_DATAFRAME_ID));
        return doc;
    } catch (const std::exception& err) {
        const std::string msg = formatString("Failed to load report [{}] from workspace config: {}", id, err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}
}  // namespace dtp
