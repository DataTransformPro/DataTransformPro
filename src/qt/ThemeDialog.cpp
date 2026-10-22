#include "ThemeDialog.h"
#include "ui_ThemeDialog.h"
#include "widget/DialogHelper.h"
#include "../model/Theme.h"

namespace dtp {

constexpr int THEME_DATA_ROLE = Qt::UserRole + 1;

ThemeDialog::ThemeDialog(const std::vector<ThemePtr>& themes, QWidget* parent) : QDialog(parent), _ui(new Ui::ThemeDialog) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});

    for (const ThemePtr& t : themes) {
        QListWidgetItem* item = new QListWidgetItem();
        item->setData(THEME_DATA_ROLE, QString::fromStdString(t->id()));
        item->setText(QString::fromStdString(t->name()));
        _ui->themeList->addItem(item);
    }
}

ThemeDialog::~ThemeDialog() {
    delete _ui;
}

// return NO_ID id if no theme is selected
Id ThemeDialog::selectedThemeId() const {
    QList sel = _ui->themeList->selectedItems();
    if (sel.size() == 0) return NO_ID;
    return sel.at(0)->data(THEME_DATA_ROLE).toString().toStdString();
}

}  // namespace dtp
