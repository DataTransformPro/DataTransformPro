#ifndef DTP_SCRIPTMESSAGE_H
#define DTP_SCRIPTMESSAGE_H
#include "Report.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

/**
 * Published when the user asks to save a script to a file.
 * QTextDocument is a QObject and can't be copied, so the document is shared.
 */
class SaveScriptMessage : public Message {
    TextDocumentPtr _script;

   public:
    // throws std::invalid_argument if script is null
    explicit SaveScriptMessage(const TextDocumentPtr& script);

    ~SaveScriptMessage() override = default;

    const TextDocumentPtr& script() const;

    static constexpr unsigned typeID = SAVE_SCRIPT_MESSAGE;

    SaveScriptMessage(const SaveScriptMessage&) = delete;

    SaveScriptMessage(SaveScriptMessage&&) = delete;

    SaveScriptMessage& operator=(const SaveScriptMessage&) = delete;

    SaveScriptMessage& operator=(SaveScriptMessage&&) = delete;
};

/**
 * Published when the user asks to delete a script. Subscribers remove it from the tree and the workspace.
 */
class DeleteScriptMessage : public Message {
    TextDocumentPtr _script;

   public:
    // throws std::invalid_argument if script is null
    explicit DeleteScriptMessage(const TextDocumentPtr& script);

    ~DeleteScriptMessage() override = default;

    const TextDocumentPtr& script() const;

    static constexpr unsigned typeID = DELETE_SCRIPT_MESSAGE;

    DeleteScriptMessage(const DeleteScriptMessage&) = delete;

    DeleteScriptMessage(DeleteScriptMessage&&) = delete;

    DeleteScriptMessage& operator=(const DeleteScriptMessage&) = delete;

    DeleteScriptMessage& operator=(DeleteScriptMessage&&) = delete;
};

}  // namespace dtp

#endif
