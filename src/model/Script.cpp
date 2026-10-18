#include "Script.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <nlohmann/json.hpp>
#include "core/Format.h"
#include "LoadException.h"
#include "io/Directory.h"

namespace dtp {

// keys shared by the QTextDocument properties and the saved script json
constexpr const char* const SCRIPT_KEY_ID = "id";
constexpr const char* const SCRIPT_KEY_DATAFRAME_ID = "dataFrameId";
constexpr const char* const SCRIPT_KEY_TEXT = "text";
// saved as its integer value - ScriptLanguage values are part of the plugin ABI and never renumbered
constexpr const char* const SCRIPT_KEY_LANGUAGE = "language";
// json only - the document keeps it as QTextDocument::DocumentTitle (tab title and save file name)
constexpr const char* const SCRIPT_KEY_TITLE = "title";

static auto logger = spdlog::basic_logger_mt("Script", LOG_FILE());

Id scriptId(const TextDocumentPtr& doc) {
    return doc->property(SCRIPT_KEY_ID).toString().toStdString();
}

void setScriptId(QTextDocument& doc, const Id& id) {
    doc.setProperty(SCRIPT_KEY_ID, QString::fromStdString(id));
}

Id scriptDataFrameId(const TextDocumentPtr& doc) {
    return doc->property(SCRIPT_KEY_DATAFRAME_ID).toString().toStdString();
}

void setScriptDataFrameId(QTextDocument& doc, const Id& dataFrameId) {
    doc.setProperty(SCRIPT_KEY_DATAFRAME_ID, QString::fromStdString(dataFrameId));
}

api::ScriptLanguage scriptLanguage(const TextDocumentPtr& doc) {
    return static_cast<api::ScriptLanguage>(doc->property(SCRIPT_KEY_LANGUAGE).toUInt());
}

void setScriptLanguage(QTextDocument& doc, api::ScriptLanguage language) {
    doc.setProperty(SCRIPT_KEY_LANGUAGE, static_cast<quint8>(language));
}

void saveScript(const TextDocumentPtr& doc, nlohmann::ordered_json& scriptArray) {
    if (doc == nullptr) {
        logger->warn("Null script not saved");
        return;
    }
    nlohmann::ordered_json scriptData;
    scriptData[SCRIPT_KEY_ID] = scriptId(doc);
    scriptData[SCRIPT_KEY_DATAFRAME_ID] = scriptDataFrameId(doc);
    scriptData[SCRIPT_KEY_LANGUAGE] = static_cast<quint8>(scriptLanguage(doc));
    scriptData[SCRIPT_KEY_TITLE] = doc->metaInformation(QTextDocument::DocumentTitle).toStdString();
    scriptData[SCRIPT_KEY_TEXT] = doc->toPlainText().toStdString();
    scriptArray.push_back(scriptData);
}

// load script saved by saveScript(), restoring its text, id and dataframe id
TextDocumentPtr loadScript(const nlohmann::ordered_json& scriptData) {
    try {
        const std::string text = scriptData.at(SCRIPT_KEY_TEXT);
        TextDocumentPtr doc = std::make_shared<QTextDocument>();
        doc->setPlainText(QString::fromStdString(text));
        // optional - scripts saved before ids existed get a new one, kept from the next save on
        const std::string id = scriptData.value(SCRIPT_KEY_ID, std::string());
        setScriptId(*doc, id.empty() ? generateId(SCRIPT_ID_PREFIX) : id);
        if (scriptData.contains(SCRIPT_KEY_DATAFRAME_ID)) setScriptDataFrameId(*doc, scriptData.at(SCRIPT_KEY_DATAFRAME_ID));
        // optional - older workspace files have neither
        setScriptLanguage(*doc, static_cast<api::ScriptLanguage>(scriptData.value(SCRIPT_KEY_LANGUAGE, quint8{0})));
        const std::string title = scriptData.value(SCRIPT_KEY_TITLE, std::string());
        if (!title.empty()) doc->setMetaInformation(QTextDocument::DocumentTitle, QString::fromStdString(title));
        return doc;
    } catch (const std::exception& err) {
        const std::string msg = formatString("Failed to load script from workspace config: {}", err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

}  // namespace dtp
