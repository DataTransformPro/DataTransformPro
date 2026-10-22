#include "RenameDialog.h"

#include "ui_RenameDialog.h"
#include "widget/DialogHelper.h"

namespace dtp {

RenameDialog::RenameDialog(const QString& windowTitle, const std::string& currentName, QWidget* parent)
    : QDialog(parent), _ui(std::make_unique<Ui::RenameDialog>()), _currentName(QString::fromStdString(currentName).trimmed()) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->okButton, _ui->cancelButton});
    setWindowTitle(windowTitle);

    connect(_ui->nameEdit, &QLineEdit::textChanged, this, &RenameDialog::nameChanged);
    _ui->nameEdit->setText(QString::fromStdString(currentName));
    _ui->nameEdit->selectAll();
    nameChanged();  // textChanged is not emitted when the name starts empty
}

// out of line so ~unique_ptr<Ui::RenameDialog> sees the complete type
RenameDialog::~RenameDialog() = default;

std::string RenameDialog::name() const {
    return _ui->nameEdit->text().trimmed().toStdString();
}

void RenameDialog::setName(const std::string& name) {
    _ui->nameEdit->setText(QString::fromStdString(name));
}

bool RenameDialog::canAccept() const {
    const QString entered = _ui->nameEdit->text().trimmed();
    return !entered.isEmpty() && entered != _currentName;
}

void RenameDialog::nameChanged() {
    _ui->okButton->setEnabled(canAccept());
}

}  // namespace dtp
