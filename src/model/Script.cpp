#include "Script.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <nlohmann/json.hpp>
#include "core/Format.h"
#include "LoadException.h"
#include "io/Directory.h"

namespace dtp {

// keys shared by the QTextDocument properties and the saved script json
constexpr const char* const SCRIPT_KEY_DATAFRAME_ID = "dataFrameId";
constexpr const char* const SCRIPT_KEY_TEXT = "text";

static auto logger = spdlog::basic_logger_mt("Script", LOG_FILE());

Id scriptDataFrameId(const TextDocumentPtr& doc) {
    return doc->property(SCRIPT_KEY_DATAFRAME_ID).toString().toStdString();
}

void setScriptDataFrameId(QTextDocument& doc, const Id& dataFrameId) {
    doc.setProperty(SCRIPT_KEY_DATAFRAME_ID, QString::fromStdString(dataFrameId));
}

void saveScript(const TextDocumentPtr& doc, nlohmann::ordered_json& scriptArray) {
    if (doc == nullptr) {
        logger->warn("Null script not saved");
        return;
    }
    nlohmann::ordered_json scriptData;
    scriptData[SCRIPT_KEY_DATAFRAME_ID] = scriptDataFrameId(doc);
    scriptData[SCRIPT_KEY_TEXT] = doc->toPlainText().toStdString();
    scriptArray.push_back(scriptData);
}

// load script saved by saveScript(), restoring its text and dataframe id
TextDocumentPtr loadScript(const nlohmann::ordered_json& scriptData) {
    try {
        const std::string text = scriptData.at(SCRIPT_KEY_TEXT);
        TextDocumentPtr doc = std::make_shared<QTextDocument>();
        doc->setPlainText(QString::fromStdString(text));
        if (scriptData.contains(SCRIPT_KEY_DATAFRAME_ID)) setScriptDataFrameId(*doc, scriptData.at(SCRIPT_KEY_DATAFRAME_ID));
        return doc;
    } catch (const std::exception& err) {
        const std::string msg = formatString("Failed to load script from workspace config: {}", err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

}  // namespace dtp
