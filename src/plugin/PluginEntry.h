#ifndef DTP_PLUGINENTRY_H
#define DTP_PLUGINENTRY_H
#include "dtp/model/PluginVersion.h"
#include "dtp/PluginInterface.h"
#include "dtp/WidgetPluginInterface.h"
#include "dtp/KernelDensityPluginInterface.h"
#include "dtp/ReportPluginInterface.h"
#include "dtp/ScriptPluginInterface.h"

#include <QString>
#include <QStringList>
#include <variant>

namespace dtp {

struct PluginEntry {
    // Add all new plugin interfaces here. There will a few of these

    // Holds the pointer at whichever interface level meta_cast actually matched,
    // so callers can std::get<T*> the concrete interface (e.g. KernelDensityPluginInterface*)
    // instead of only ever seeing the common PluginInterface* base.
    using PluginHandle = std::variant<api::PluginInterface*, api::WidgetPluginInterface*, api::KernelDensityPluginInterface*, api::ReportPluginInterface*,
                                      api::ScriptPluginInterface*>;

    QString iid;                        // most-derived interface implemented
    QStringList implementedInterfaces;  // every interface implemented, most-derived first
    QString name;
    QString description;
    api::PluginVersion version = {0, 0, 0};
    PluginHandle handle;
    // The plugin's root object (owned by QPluginLoader), kept so the host can qobject_cast
    // to a secondary interface the plugin also implements, e.g. WidgetPluginInterface.
    QObject* object = nullptr;

    PluginEntry() = default;

    bool operator==(const PluginEntry& rhs) const;
};

}  // namespace dtp

#endif
