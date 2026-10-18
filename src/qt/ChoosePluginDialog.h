#ifndef DTP_CHOOSEPLUGINDIALOG_H
#define DTP_CHOOSEPLUGINDIALOG_H

#include "dtp/PluginInterface.h"
#include "dtp/ReportPluginInterface.h"

#include <QDialog>
#include <QStringListModel>
#include <concepts>
#include <cstddef>
#include <optional>
#include <vector>

QT_BEGIN_NAMESPACE

namespace Ui {
class ChoosePluginDialog;
}

QT_END_NAMESPACE

namespace dtp {

// Lets the user pick a single plugin from those supporting one interface (e.g. api::ReportPluginInterface).
// OK is only enabled once a plugin is selected. For report plugins, the selected plugin's output for a
// dummy file report is previewed in the sample pane.
class ChoosePluginDialog : public QDialog {
    Q_OBJECT

   public:
    template <typename T>
        requires std::derived_from<T, api::PluginInterface>
    explicit ChoosePluginDialog(const std::vector<T*>& plugins, QWidget* parent = nullptr)
        : ChoosePluginDialog(std::vector<api::PluginInterface*>(plugins.begin(), plugins.end()), parent) {
        // T is only known here: keep the typed pointers so the preview needs no cast across the plugin boundary
        if constexpr (std::derived_from<T, api::ReportPluginInterface>) {
            _reportPlugins.assign(plugins.begin(), plugins.end());
        }
    }

    ~ChoosePluginDialog() override;

    // Index into the plugins passed to the constructor, or std::nullopt if nothing is selected.
    // Index the caller's own std::vector<T*> with it to get the typed plugin.
    std::optional<std::size_t> selectedIndex() const;

    ChoosePluginDialog(const ChoosePluginDialog&) = delete;

    ChoosePluginDialog(ChoosePluginDialog&&) = delete;

    ChoosePluginDialog& operator=(const ChoosePluginDialog&) = delete;

    ChoosePluginDialog& operator=(ChoosePluginDialog&&) = delete;

   private:
    ChoosePluginDialog(std::vector<api::PluginInterface*> plugins, QWidget* parent);

    void selectionChanged();

    // Renders the report plugin at `index` (if any) for a dummy file report into the sample pane
    void showSample(std::optional<std::size_t> index);

    Ui::ChoosePluginDialog* _ui;
    std::vector<api::PluginInterface*> _plugins;
    // parallel to _plugins when the dialog was built from report plugins, otherwise empty
    std::vector<api::ReportPluginInterface*> _reportPlugins;
    QStringListModel _model;
};
}  // namespace dtp

#endif  // DTP_CHOOSEPLUGINDIALOG_H
