#include "SampleKernelDensityPlugin.h"
#include "SamplePluginInfo.h"

#include <QLabel>
#include <memory>

namespace dtp::sample {

SampleKernelDensityPlugin::~SampleKernelDensityPlugin() {
    destroyWidgets();
}

QString SampleKernelDensityPlugin::pluginName() const {
    return sample::pluginName();
}

QString SampleKernelDensityPlugin::pluginDescription() const {
    return sample::pluginDescription();
}

api::PluginVersion SampleKernelDensityPlugin::version() const {
    return pluginVersion();
}

bool SampleKernelDensityPlugin::activateLicense(const QString& pastedLicenseText) {
    return !pastedLicenseText.isEmpty();
}

api::LicenseStatus SampleKernelDensityPlugin::licenseStatus() const {
    return sample::licenseStatus();
}

QDate SampleKernelDensityPlugin::licenseExpiryDate() const {
    return sample::licenseExpiryDate();
}

void SampleKernelDensityPlugin::setTitle(const QString&) {
}

void SampleKernelDensityPlugin::clearPlot() {
    _pointCount = 0;
}

void SampleKernelDensityPlugin::setPen(const QColor&) {
}

void SampleKernelDensityPlugin::setBrush(const QColor&) {
}

void SampleKernelDensityPlugin::setAxisPen(const QColor&) {
}

void SampleKernelDensityPlugin::addData(const QVector<api::DensityPoint>& data) {
    _pointCount += data.size();
}

QWidget* SampleKernelDensityPlugin::createWidget() {
    // the application takes ownership of the parentless widget (see WidgetPluginInterface)
    auto label = std::make_unique<QLabel>(pluginName());
    _widgets.emplace_back(label.get());
    return label.release();
}

void SampleKernelDensityPlugin::destroyWidgets() {
    for (QPointer<QWidget>& widget : _widgets) {
        delete widget.data();  // QPointer is null if the application already deleted it
    }
    _widgets.clear();
}

}  // namespace dtp::sample
