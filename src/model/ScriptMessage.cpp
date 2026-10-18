#include "ScriptMessage.h"

#include <stdexcept>

namespace dtp {

SaveScriptMessage::SaveScriptMessage(const TextDocumentPtr& script) : Message(SAVE_SCRIPT_MESSAGE), _script(script) {
    if (_script == nullptr) throw std::invalid_argument("SaveScriptMessage requires a script document");
}

const TextDocumentPtr& SaveScriptMessage::script() const {
    return _script;
}

DeleteScriptMessage::DeleteScriptMessage(const TextDocumentPtr& script) : Message(DELETE_SCRIPT_MESSAGE), _script(script) {
    if (_script == nullptr) throw std::invalid_argument("DeleteScriptMessage requires a script document");
}

const TextDocumentPtr& DeleteScriptMessage::script() const {
    return _script;
}

ScriptCreatedMessage::ScriptCreatedMessage(const DataFramePtr& dataFrame, const TextDocumentPtr& script)
    : Message(SCRIPT_CREATED_MESSAGE), _dataFrame(dataFrame), _script(script) {
    if (_script == nullptr) throw std::invalid_argument("ScriptCreatedMessage requires a script document");
}

const TextDocumentPtr& ScriptCreatedMessage::script() const {
    return _script;
}

const DataFramePtr& ScriptCreatedMessage::dataFrame() const {
    return _dataFrame;
}

}  // namespace dtp
