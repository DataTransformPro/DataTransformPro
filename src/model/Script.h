#ifndef DTP_SCRIPT_H
#define DTP_SCRIPT_H
#include "Report.h"
#include "core/Id.h"

#include <QTextDocument>
#include <nlohmann/json_fwd.hpp>

namespace dtp {

constexpr const char* SCRIPT_ID_PREFIX = "sc";

// unique id of the script; scripts saved before ids existed get a new one when loaded
Id scriptId(const TextDocumentPtr& doc);

void setScriptId(QTextDocument& doc, const Id& id);

// id of the dataframe the script belongs to - needed to show a loaded script in the workspace tree
Id scriptDataFrameId(const TextDocumentPtr& doc);

void setScriptDataFrameId(QTextDocument& doc, const Id& dataFrameId);

// appends the script as plain text with its id and dataframe id
void saveScript(const TextDocumentPtr& doc, nlohmann::ordered_json& scriptArray);

// throws LoadException if the entry has no text
TextDocumentPtr loadScript(const nlohmann::ordered_json& scriptData);

}  // namespace dtp
#endif  // DTP_SCRIPT_H
