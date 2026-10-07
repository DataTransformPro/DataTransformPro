#ifndef DTP_SAMPLEWIDGETPLUGIN_H
#define DTP_SAMPLEWIDGETPLUGIN_H
#include "dtp/WidgetPluginInterface.h"
#include "dtp/Version.h"

#include <QObject>
#include <QPointer>
#include <vector>

namespace dtp::sample {

// Dummy widget plugin: createWidget() returns a parentless QLabel showing the plugin name.
class SampleWidgetPlugin : public QObject, public api::WidgetPluginInterface {
    Q_OBJECT
    Q_INTERFACES(api::PluginInterface api::WidgetPluginInterface)
    Q_PLUGIN_METADATA(IID DTP_PLUGIN_INTERFACE("org.epistatic.WidgetPluginInterface") FILE "SamplePlugin.json")

    std::vector<QPointer<QWidget>> _widgets;

   public:
    SampleWidgetPlugin() = default;

    ~SampleWidgetPlugin() override;

    QString pluginName() const override;

    QString pluginDescription() const override;

    api::PluginVersion version() const override;

    bool activateLicense(const QString& pastedLicenseText) override;

    api::LicenseStatus licenseStatus() const override;

    QDate licenseExpiryDate() const override;

    QWidget* createWidget() override;

    void destroyWidgets() override;
};

}  // namespace dtp::sample

#endif  // DTP_SAMPLEWIDGETPLUGIN_H
