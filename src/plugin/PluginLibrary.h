#ifndef DTP_PLUGINLIBRARY_H
#define DTP_PLUGINLIBRARY_H
#include "PluginEntry.h"

#include <QString>

namespace dtp {

class PluginLibrary {
    std::vector<PluginEntry> _plugins;

   public:
    PluginLibrary();
    // Deletes every widget created by a WidgetPluginInterface plugin (destroyWidgets()), since
    // their code lives in the plugin and must not outlive it.
    ~PluginLibrary();

    bool load();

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

    static const QString& pluginPath();

    // Not copyable or movable: the destructor destroys plugin widgets, so exactly one library
    // must own a given set of plugins (a defaulted move assignment would silently drop the
    // target's plugins without destroying their widgets). Share via PluginLibraryPtr instead.
    PluginLibrary(const PluginLibrary&) = delete;
    PluginLibrary(PluginLibrary&&) = delete;
    PluginLibrary& operator=(const PluginLibrary&) = delete;
    PluginLibrary& operator=(PluginLibrary&&) = delete;
};

using PluginLibraryPtr = std::shared_ptr<PluginLibrary>;

}  // namespace dtp

#endif
