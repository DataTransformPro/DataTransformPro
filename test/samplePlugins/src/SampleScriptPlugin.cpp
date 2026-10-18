#include "SampleScriptPlugin.h"
#include "SamplePluginInfo.h"

namespace dtp::sample {

QString SampleScriptPlugin::pluginName() const {
    return sample::pluginName();
}

QString SampleScriptPlugin::pluginDescription() const {
    return sample::pluginDescription();
}

api::PluginVersion SampleScriptPlugin::version() const {
    return pluginVersion();
}

bool SampleScriptPlugin::activateLicense(const QString& pastedLicenseText) {
    return !pastedLicenseText.isEmpty();
}

api::LicenseStatus SampleScriptPlugin::licenseStatus() const {
    return sample::licenseStatus();
}

QDate SampleScriptPlugin::licenseExpiryDate() const {
    return sample::licenseExpiryDate();
}

api::PluginResult SampleScriptPlugin::createScript(const api::ScriptSpec& spec, const api::FileReport& fileReport, QTextDocument& document) {
    QString text = QStringLiteral("# %1\n# dataframe: %2\n# file: %3\n# delimiter: '%4'\n# %5 rows, %6 columns\n")
                       .arg(pluginName(), spec.dataframe, spec.filePath, spec.delimiter)
                       .arg(fileReport.rows)
                       .arg(fileReport.columns);
    for (const auto& column : fileReport.data) {
        text += QStringLiteral("# column %1 (%2)\n").arg(column.name, column.type);
    }
    document.setPlainText(text);
    return {.success = true, .plugin = pluginName(), .version = version()};
}

}  // namespace dtp::sample
