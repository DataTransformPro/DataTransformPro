#include "SampleReportPlugin.h"
#include "SamplePluginInfo.h"

namespace dtp::sample {

QString SampleReportPlugin::pluginName() const {
    return sample::pluginName();
}

QString SampleReportPlugin::pluginDescription() const {
    return sample::pluginDescription();
}

api::PluginVersion SampleReportPlugin::version() const {
    return pluginVersion();
}

bool SampleReportPlugin::activateLicense(const QString& pastedLicenseText) {
    return !pastedLicenseText.isEmpty();
}

api::LicenseStatus SampleReportPlugin::licenseStatus() const {
    return sample::licenseStatus();
}

QDate SampleReportPlugin::licenseExpiryDate() const {
    return sample::licenseExpiryDate();
}

void SampleReportPlugin::createReport(const api::FileReport& fileReport, QTextDocument& document) {
    QString html = QStringLiteral("<h1>%1</h1><p>%2</p><p>%3 rows, %4 columns</p><ul>")
                       .arg(pluginName().toHtmlEscaped(), fileReport.path.toHtmlEscaped())
                       .arg(fileReport.rows)
                       .arg(fileReport.columns);
    for (const auto& column : fileReport.data) {
        html += QStringLiteral("<li>%1 (%2)</li>").arg(column.name.toHtmlEscaped(), column.type.toHtmlEscaped());
    }
    html += QStringLiteral("</ul>");
    document.setHtml(html);
}

}  // namespace dtp::sample
