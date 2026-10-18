#ifndef DTP_SAMPLEPLUGINHELPER_H
#define DTP_SAMPLEPLUGINHELPER_H
#include "plugin/PluginLibrary.h"

#include <QString>

namespace dtp {

// Dummy plugins built by the SamplePlugins target (test/samplePlugins/src) into
// test/samplePlugins/ - macOS only. load() visits them in file name order:
//   sample_kernel_density     KDE + Widget  3.0.0   Invalid
//   sample_report_alpha       Report        1.0.0   Valid
//   sample_report_beta        Report        2.3.1   Expired
//   sample_report_gamma       Report        0.9.12  Unlicensed
//   sample_script             Script        1.1.0   Valid
//   sample_unknown_interface  (rejected: unknown KeyInterface)
//   sample_widget             Widget        1.2.0   Valid
inline const QString& samplePluginPath() {
    static const QString path = QStringLiteral(REPO_DIR "/test/samplePlugins");
    return path;
}

inline constexpr std::size_t samplePluginCount = 6;

// Entry with the given plugin name, or nullptr if the library didn't load it.
inline const PluginEntry* findSamplePlugin(const PluginLibrary& library, const QString& name) {
    for (const auto& entry : library.plugins()) {
        if (entry.name == name) {
            return &entry;
        }
    }
    return nullptr;
}

}  // namespace dtp

#endif  // DTP_SAMPLEPLUGINHELPER_H
