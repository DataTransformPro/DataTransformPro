#ifndef DTP_PLUGINENTRY_H
#define DTP_PLUGINENTRY_H
#include "dtp/PluginVersion.h"
#include "dtp/PluginInterface.h"
#include "dtp/WidgetPluginInterface.h"
#include "dtp/KernelDensityPluginInterface.h"

#include <QString>
#include <QStringList>
#include <variant>

namespace dtp {

struct PluginEntry {
    // Add all new plugin interfaces here. There will a few of these

    // Holds the pointer at whichever interface level meta_cast actually matched,
    // so callers can std::get<T*> the concrete interface (e.g. KernelDensityPluginInterface*)
    // instead of only ever seeing the common PluginInterface* base.
    using PluginHandle = std::variant<PluginInterface*, WidgetPluginInterface*, KernelDensityPluginInterface*>;

    QString iid;                        // most-derived interface implemented
    QStringList implementedInterfaces;  // every interface implemented, most-derived first
    QString name;
    QString description;
    PluginVersion version = {0, 0, 0};
    PluginHandle handle;

    PluginEntry() = default;

    bool operator==(const PluginEntry& rhs) const;
};

}  // namespace dtp

#endif
