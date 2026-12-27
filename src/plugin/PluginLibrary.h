#ifndef DTP_PLUGINLIBRARY_H
#define DTP_PLUGINLIBRARY_H
#include "PluginEntry.h"

#include <QString>
#include <vector>

namespace dtp {

class PluginLibrary {
    std::vector<PluginEntry> _plugins;
    QString _path;

   public:
    // Loads plugins from `path`; defaults to pluginPath(), next to the executable.
    explicit PluginLibrary(QString path = pluginPath());
    // Deletes every widget created by a WidgetPluginInterface plugin (destroyWidgets()), since
    // their code lives in the plugin and must not outlive it.
    ~PluginLibrary();

    // Loads the plugins in path()
    bool load();

    // Loads the plugins in `path` after those already loaded; a missing directory has none.
    bool loadFrom(const QString& path);

    // Returns the first loaded plugin implementing interface T (e.g.
    // library.plugin<KernelDensityPluginInterface>()), or nullptr if none does.
    // Defined here rather than in PluginLibrary.cpp because a template member
    // function's definition must be visible at every instantiation site.
    template <typename T>
    T* plugin() const {
        for (const auto& entry : _plugins) {
            if (auto* iface = std::get_if<T*>(&entry.handle)) {
                return *iface;
            }
        }
        return nullptr;
    }

    // Returns every loaded plugin implementing interface T (e.g.
    // library.pluginsMatching<ReportPluginInterface>()), in load order; empty if none does.
    // Matches T as either the plugin's primary interface or a secondary one listed in its
    // Q_INTERFACES (the same qobject_cast check pluginAs() uses).
    template <typename T>
    std::vector<T*> pluginsMatching() const {
        std::vector<T*> matches;
        for (const auto& entry : _plugins) {
            if (auto* iface = std::get_if<T*>(&entry.handle)) {
                matches.push_back(*iface);
            } else if (auto* secondary = qobject_cast<T*>(entry.object)) {
                matches.push_back(secondary);
            }
        }
        return matches;
    }

    // Returns secondary interface As of the first loaded plugin whose primary interface is T
    // (e.g. pluginAs<KernelDensityPluginInterface, WidgetPluginInterface>()), or nullptr if
    // no such plugin exists or it doesn't list As in its Q_INTERFACES.
    template <typename T, typename As>
    As* pluginAs() const {
        for (const auto& entry : _plugins) {
            if (std::get_if<T*>(&entry.handle) != nullptr) {
                return qobject_cast<As*>(entry.object);
            }
        }
        return nullptr;
    }

    const std::vector<PluginEntry>& plugins() const;

    void addPlugin(const PluginEntry& entry);

    // Directory load() scans
    const QString& path() const;

    static const QString& pluginPath();

    // <home>/.DataTransformPro/plugins, for plugins the user adds: an installed macOS app is
    // signed, so nothing can be added to pluginPath() inside it.
    static const QString& userPluginPath();

    PluginLibrary(const PluginLibrary&) = delete;

    PluginLibrary(PluginLibrary&&) = delete;

    PluginLibrary& operator=(const PluginLibrary&) = delete;

    PluginLibrary& operator=(PluginLibrary&&) = delete;
};

using PluginLibraryPtr = std::shared_ptr<PluginLibrary>;

}  // namespace dtp

#endif
