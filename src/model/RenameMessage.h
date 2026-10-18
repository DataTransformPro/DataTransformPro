#ifndef DTP_RENAMEMESSAGE_H
#define DTP_RENAMEMESSAGE_H
#include <string>

#include "Report.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

/**
 * Published after a document (report or script) has been renamed - its QTextDocument::DocumentTitle
 * already holds the new name. Subscribers update the tree node and tab showing the document.
 */
class RenameMessage : public Message {
    TextDocumentPtr _document;
    std::string _oldName;  // previous DocumentTitle, empty if the document had none
    std::string _newName;

   public:
    // throws std::invalid_argument if document is null
    RenameMessage(const TextDocumentPtr& document, const std::string& oldName, const std::string& newName);

    ~RenameMessage() override = default;

    const TextDocumentPtr& document() const;

    const std::string& oldName() const;

    const std::string& newName() const;

    static constexpr unsigned typeID = RENAME_MESSAGE;

    RenameMessage(const RenameMessage&) = delete;

    RenameMessage(RenameMessage&&) = delete;

    RenameMessage& operator=(const RenameMessage&) = delete;

    RenameMessage& operator=(RenameMessage&&) = delete;
};

}  // namespace dtp

#endif
