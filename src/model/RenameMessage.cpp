#include "RenameMessage.h"

#include <stdexcept>

namespace dtp {

RenameMessage::RenameMessage(const TextDocumentPtr& document, const std::string& oldName, const std::string& newName)
    : Message(RENAME_MESSAGE), _document(document), _oldName(oldName), _newName(newName) {
    if (_document == nullptr) throw std::invalid_argument("RenameMessage requires a document");
}

const TextDocumentPtr& RenameMessage::document() const {
    return _document;
}

const std::string& RenameMessage::oldName() const {
    return _oldName;
}

const std::string& RenameMessage::newName() const {
    return _newName;
}

}  // namespace dtp
