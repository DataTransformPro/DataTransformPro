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

}  // namespace dtp
