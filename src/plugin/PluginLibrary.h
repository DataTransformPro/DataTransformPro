#ifndef DTP_PLUGINLIBRARY_H
#define DTP_PLUGINLIBRARY_H
#include "PluginEntry.h"

#include <QString>

namespace dtp {

class PluginLibrary {
    std::vector<PluginEntry> _plugins;

   public:
    PluginLibrary();
    ~PluginLibrary() = default;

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

    const std::vector<PluginEntry>& plugins() const;

    void addPlugin(const PluginEntry& entry);

    static const QString& pluginPath();

    // Not copyable (plugin ownership shouldn't be duplicated), but movable - _plugins is a
    // plain std::vector<PluginEntry> with no move-blocking members, so both move ctor and
    // move assignment are safe to allow; keep them consistent rather than defaulting one and
    // deleting the other.
    PluginLibrary(const PluginLibrary&) = delete;
    PluginLibrary(PluginLibrary&&) noexcept = default;
    PluginLibrary& operator=(const PluginLibrary&) = delete;
    PluginLibrary& operator=(PluginLibrary&&) noexcept = default;
};

using PluginLibraryPtr = std::shared_ptr<PluginLibrary>;

}  // namespace dtp

#endif
