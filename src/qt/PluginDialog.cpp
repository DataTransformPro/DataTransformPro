#include "PluginDialog.h"

#include <cassert>

#include "ui_PluginDialog.h"
#include "widget/DialogHelper.h"

namespace dtp {

PluginDialog::PluginDialog(const PluginLibraryPtr& pluginLibrary, QWidget* parent) : QDialog(parent), _ui(new Ui::PluginDialog), _pluginLibrary(pluginLibrary) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->okButton});
    loadLibrary();
    _ui->pluginTable->resizeColumnsToContents();
    _ui->pluginTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    _ui->pluginTable->verticalHeader()->setVisible(false);
}

PluginDialog::~PluginDialog() {
    delete _ui;
}

void PluginDialog::loadLibrary() {
    assert(_pluginLibrary);
    if (_pluginLibrary == nullptr) return;  // asserts are compiled out in release
    int row = 0;
    for (const auto& plugin : _pluginLibrary->plugins()) {
        _ui->pluginTable->insertRow(row);
        _ui->pluginTable->setItem(row, 0, new QTableWidgetItem(plugin.name));
        auto* versionItem = new QTableWidgetItem(plugin.version.toString());
        versionItem->setTextAlignment(Qt::AlignCenter);
        _ui->pluginTable->setItem(row, 1, versionItem);
        _ui->pluginTable->setItem(row, 2, new QTableWidgetItem(plugin.description));
        bool isLoaded = std::visit([](auto* interfacePtr) { return interfacePtr != nullptr; }, plugin.handle);
        auto* loadedItem = new QTableWidgetItem(isLoaded ? "Yes" : "No");
        loadedItem->setTextAlignment(Qt::AlignCenter);
        _ui->pluginTable->setItem(row, 3, loadedItem);
        row++;
    }
}

}  // namespace dtp
