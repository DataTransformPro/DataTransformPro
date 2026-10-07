#include "ChoosePluginDialog.h"

#include "ui_ChoosePluginDialog.h"
#include "dtp/model/FileReport.h"

#include <utility>

#include <QItemSelectionModel>
#include <QTextDocument>

namespace dtp {

namespace {

// Small made-up data set for previewing a report plugin's output
api::FileReport sampleFileReport() {
    api::FileReport report;
    report.path = QStringLiteral("sample.csv");
    report.rows = 1000;

    api::ColumnReport age{QStringLiteral("Age"), 0, QStringLiteral("Integer"), {}};
    age.data.insert(QStringLiteral("min"), QStringLiteral("18"));
    age.data.insert(QStringLiteral("max"), QStringLiteral("87"));
    age.data.insert(QStringLiteral("mean"), QStringLiteral("42.6"));
    age.data.insert(QStringLiteral("median"), QStringLiteral("44.2"));

    api::ColumnReport risk{QStringLiteral("Risk"), 0, QStringLiteral("Real"), {}};
    risk.data.insert(QStringLiteral("min"), QStringLiteral("0.12"));
    risk.data.insert(QStringLiteral("max"), QStringLiteral("1.32"));
    risk.data.insert(QStringLiteral("mean"), QStringLiteral("0.8"));
    risk.data.insert(QStringLiteral("median"), QStringLiteral("0.76"));

    api::ColumnReport city{QStringLiteral("City"), 1, QStringLiteral("Category"), {}};
    city.data.insert(QStringLiteral("categories"), QStringLiteral("12"));
    city.data.insert(QStringLiteral("most common"), QStringLiteral("Melbourne"));

    api::ColumnReport joined{QStringLiteral("Joined"), 2, QStringLiteral("Date"), {}};
    joined.data.insert(QStringLiteral("earliest"), QStringLiteral("2019-03-01"));
    joined.data.insert(QStringLiteral("latest"), QStringLiteral("2026-09-30"));

    report.data = {age, risk, city, joined};
    report.columns = static_cast<unsigned>(report.data.size());
    return report;
}

}  // namespace

ChoosePluginDialog::ChoosePluginDialog(std::vector<api::PluginInterface*> plugins, QWidget* parent)
    : QDialog(parent), _ui(new Ui::ChoosePluginDialog), _plugins(std::move(plugins)) {
    _ui->setupUi(this);

    QStringList names;
    for (const auto* plugin : _plugins) {
        names << (plugin != nullptr ? tr("%1 (v%2)").arg(plugin->pluginName(), plugin->version().toString()) : tr("(not loaded)"));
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
    showSample(index);
}

void ChoosePluginDialog::showSample(const std::optional<std::size_t> index) {
    _ui->sampleDisplay->clear();
    if (!index || *index >= _reportPlugins.size()) return;

    api::ReportPluginInterface* report = _reportPlugins[*index];
    if (report == nullptr) return;

    QTextDocument document;
    try {
        report->createReport(sampleFileReport(), document);
    } catch (const std::exception& e) {
        _ui->sampleDisplay->setText(tr("Sample report failed: %1").arg(QString::fromUtf8(e.what()).toHtmlEscaped()));
        return;
    }
    _ui->sampleDisplay->setText(document.toHtml());
}
}  // namespace dtp
