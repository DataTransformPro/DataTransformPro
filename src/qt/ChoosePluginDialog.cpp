#include "ChoosePluginDialog.h"

#include "ui_ChoosePluginDialog.h"

#include <utility>

#include <QItemSelectionModel>

namespace dtp {
ChoosePluginDialog::ChoosePluginDialog(std::vector<api::PluginInterface*> plugins, QWidget* parent)
    : QDialog(parent), _ui(new Ui::ChoosePluginDialog), _plugins(std::move(plugins)) {
    _ui->setupUi(this);

    QStringList names;
    for (const auto* plugin : _plugins) {
        names << (plugin != nullptr ? plugin->pluginName() : tr("(not loaded)"));
    }
    _model.setStringList(names);

    _ui->pluginListView->setModel(&_model);
    _ui->pluginListView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _ui->pluginListView->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(_ui->pluginListView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &ChoosePluginDialog::selectionChanged);

    _ui->descriptionLabel->clear();
    _ui->okButton->setEnabled(false);
}

ChoosePluginDialog::~ChoosePluginDialog() {
    delete _ui;
}

std::optional<std::size_t> ChoosePluginDialog::selectedIndex() const {
    const QModelIndexList selected = _ui->pluginListView->selectionModel()->selectedIndexes();
    if (selected.isEmpty()) return std::nullopt;

    const int row = selected.first().row();
    if (row < 0 || static_cast<std::size_t>(row) >= _plugins.size()) return std::nullopt;
    if (_plugins[row] == nullptr) return std::nullopt;
    return static_cast<std::size_t>(row);
}

void ChoosePluginDialog::selectionChanged() {
    const std::optional<std::size_t> index = selectedIndex();
    _ui->okButton->setEnabled(index.has_value());
    _ui->descriptionLabel->setText(index ? _plugins[*index]->pluginDescription() : QString());
}
}  // namespace dtp
