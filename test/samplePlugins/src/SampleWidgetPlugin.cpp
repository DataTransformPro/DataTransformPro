#include "SampleWidgetPlugin.h"
#include "SamplePluginInfo.h"

#include <QLabel>
#include <memory>

namespace dtp::sample {

SampleWidgetPlugin::~SampleWidgetPlugin() {
    destroyWidgets();
}

QString SampleWidgetPlugin::pluginName() const {
    return sample::pluginName();
}

QString SampleWidgetPlugin::pluginDescription() const {
    return sample::pluginDescription();
}

api::PluginVersion SampleWidgetPlugin::version() const {
    return pluginVersion();
}

bool SampleWidgetPlugin::activateLicense(const QString& pastedLicenseText) {
    return !pastedLicenseText.isEmpty();
}

api::LicenseStatus SampleWidgetPlugin::licenseStatus() const {
    return sample::licenseStatus();
}

QDate SampleWidgetPlugin::licenseExpiryDate() const {
    return sample::licenseExpiryDate();
}

QWidget* SampleWidgetPlugin::createWidget() {
    // the application takes ownership of the parentless widget (see WidgetPluginInterface)
    auto label = std::make_unique<QLabel>(pluginName());
    _widgets.emplace_back(label.get());
    return label.release();
}

void SampleWidgetPlugin::destroyWidgets() {
    for (QPointer<QWidget>& widget : _widgets) {
        delete widget.data();  // QPointer is null if the application already deleted it
    }
    _widgets.clear();
}

}  // namespace dtp::sample
