#ifndef DTP_SAMPLEKERNELDENSITYPLUGIN_H
#define DTP_SAMPLEKERNELDENSITYPLUGIN_H
#include "dtp/KernelDensityPluginInterface.h"
#include "dtp/WidgetPluginInterface.h"
#include "dtp/Version.h"

#include <QObject>
#include <QPointer>
#include <vector>

namespace dtp::sample {

// Dummy KDE plugin with a secondary WidgetPluginInterface, mirroring the real kernel density
// plugin's shape. Plot calls are no-ops apart from counting the points received.
class SampleKernelDensityPlugin : public QObject, public api::KernelDensityPluginInterface, public api::WidgetPluginInterface {
    Q_OBJECT
    Q_INTERFACES(api::PluginInterface api::WidgetPluginInterface api::KernelDensityPluginInterface)
    Q_PLUGIN_METADATA(IID DTP_PLUGIN_INTERFACE("org.epistatic.KernelDensityPluginInterface") FILE "SamplePlugin.json")

    std::vector<QPointer<QWidget>> _widgets;
    qsizetype _pointCount = 0;

   public:
    SampleKernelDensityPlugin() = default;

    ~SampleKernelDensityPlugin() override;

    QString pluginName() const override;

    QString pluginDescription() const override;

    api::PluginVersion version() const override;

    bool activateLicense(const QString& pastedLicenseText) override;

    api::LicenseStatus licenseStatus() const override;

    QDate licenseExpiryDate() const override;

    void setTitle(const QString& title) override;

    void clearPlot() override;

    void setPen(const QColor& penColor) override;

    void setBrush(const QColor& brushColor) override;

    void setAxisPen(const QColor& penColor) override;

    void addData(const QVector<api::DensityPoint>& data) override;

    QWidget* createWidget() override;

    void destroyWidgets() override;
};

}  // namespace dtp::sample

#endif  // DTP_SAMPLEKERNELDENSITYPLUGIN_H
