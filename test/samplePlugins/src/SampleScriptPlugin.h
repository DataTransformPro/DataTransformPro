#ifndef DTP_SAMPLESCRIPTPLUGIN_H
#define DTP_SAMPLESCRIPTPLUGIN_H
#include "dtp/ScriptPluginInterface.h"
#include "dtp/Version.h"

#include <QObject>

namespace dtp::sample {

// Dummy script plugin for exercising PluginLibrary, the plugin dialogs and ScriptController.
class SampleScriptPlugin : public QObject, public api::ScriptPluginInterface {
    Q_OBJECT
    Q_INTERFACES(api::PluginInterface api::ScriptPluginInterface)
    Q_PLUGIN_METADATA(IID DTP_PLUGIN_INTERFACE("org.epistatic.ScriptPluginInterface") FILE "SamplePlugin.json")

   public:
    SampleScriptPlugin() = default;

    ~SampleScriptPlugin() override = default;

    QString pluginName() const override;

    QString pluginDescription() const override;

    api::PluginVersion version() const override;

    bool activateLicense(const QString& pastedLicenseText) override;

    api::LicenseStatus licenseStatus() const override;

    QDate licenseExpiryDate() const override;

    api::PluginResult createScript(const api::ScriptSpec& spec, const api::FileReport& fileReport, QTextDocument& document) override;
};

}  // namespace dtp::sample

#endif  // DTP_SAMPLESCRIPTPLUGIN_H
