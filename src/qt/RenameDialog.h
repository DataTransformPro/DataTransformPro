#ifndef DTP_RENAMEDIALOG_H
#define DTP_RENAMEDIALOG_H

#include <QDialog>
#include <memory>
#include <string>

QT_BEGIN_NAMESPACE

namespace Ui {
class RenameDialog;
}

QT_END_NAMESPACE

namespace dtp {

// Asks for a new name for anything nameable (report, script, ...). The line edit starts with the
// current name selected; OK is only enabled once the trimmed name is non-empty and differs from it.
class RenameDialog : public QDialog {
    Q_OBJECT

    std::unique_ptr<Ui::RenameDialog> _ui;
    QString _currentName;

   public:
    RenameDialog(const QString& windowTitle, const std::string& currentName, QWidget* parent = nullptr);

    ~RenameDialog() override;

    // the entered name, trimmed of surrounding whitespace
    std::string name() const;

    void setName(const std::string& name);

    // true if OK can be pressed for the entered name
    bool canAccept() const;

    RenameDialog(const RenameDialog&) = delete;

    RenameDialog(RenameDialog&&) = delete;

    RenameDialog& operator=(const RenameDialog&) = delete;

    RenameDialog& operator=(RenameDialog&&) = delete;

   private:
    void nameChanged();
};

}  // namespace dtp

#endif  // DTP_RENAMEDIALOG_H
