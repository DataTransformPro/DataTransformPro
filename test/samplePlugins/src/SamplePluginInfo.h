#ifndef DTP_SAMPLEPLUGININFO_H
#define DTP_SAMPLEPLUGININFO_H
#include "dtp/PluginInterface.h"

#include <QString>

// Identity of a sample plugin, injected per target by test/samplePlugins/CMakeLists.txt
// (add_sample_plugin), so one source file builds several distinct dummy plugins.
#if !defined(SAMPLE_PLUGIN_NAME) || !defined(SAMPLE_PLUGIN_DESCRIPTION) || !defined(SAMPLE_PLUGIN_VERSION_MAJOR) || !defined(SAMPLE_PLUGIN_VERSION_MINOR) || \
    !defined(SAMPLE_PLUGIN_VERSION_PATCH) || !defined(SAMPLE_PLUGIN_LICENSE)
#error "sample plugins must be built via add_sample_plugin() in test/samplePlugins/CMakeLists.txt"
#endif

namespace dtp::sample {

inline QString pluginName() {
    return QStringLiteral(SAMPLE_PLUGIN_NAME);
}

inline QString pluginDescription() {
    return QStringLiteral(SAMPLE_PLUGIN_DESCRIPTION);
}

inline api::PluginVersion pluginVersion() {
    return {SAMPLE_PLUGIN_VERSION_MAJOR, SAMPLE_PLUGIN_VERSION_MINOR, SAMPLE_PLUGIN_VERSION_PATCH};
}

inline api::LicenseStatus licenseStatus() {
    return api::LicenseStatus::SAMPLE_PLUGIN_LICENSE;
}

// expired plugins report a date in the past, everything else a far-future one
inline QDate licenseExpiryDate() {
    if (licenseStatus() == api::LicenseStatus::Expired) {
        return QDate::currentDate().addDays(-30);
    }
    return QDate::currentDate().addYears(100);
}

}  // namespace dtp::sample

#endif  // DTP_SAMPLEPLUGININFO_H
