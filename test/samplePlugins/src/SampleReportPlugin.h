#ifndef DTP_SAMPLEREPORTPLUGIN_H
#define DTP_SAMPLEREPORTPLUGIN_H
#include "dtp/ReportPluginInterface.h"
#include "dtp/Version.h"

#include <QObject>

namespace dtp::sample {

// Dummy report plugin for exercising PluginLibrary and the plugin dialogs.
class SampleReportPlugin : public QObject, public api::ReportPluginInterface {
    Q_OBJECT
    Q_INTERFACES(api::PluginInterface api::ReportPluginInterface)
    Q_PLUGIN_METADATA(IID DTP_PLUGIN_INTERFACE("org.epistatic.ReportPluginInterface") FILE "SamplePlugin.json")

   public:
    SampleReportPlugin() = default;

    ~SampleReportPlugin() override = default;

    QString pluginName() const override;

    QString pluginDescription() const override;

    api::PluginVersion version() const override;

    bool activateLicense(const QString& pastedLicenseText) override;

    api::LicenseStatus licenseStatus() const override;

    QDate licenseExpiryDate() const override;

    api::PluginResult createReport(const api::FileReport& fileReport, QTextDocument& document) override;
};

}  // namespace dtp::sample

#endif  // DTP_SAMPLEREPORTPLUGIN_H
