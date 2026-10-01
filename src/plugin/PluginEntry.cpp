#include "PluginEntry.h"

namespace dtp {

// handle and object are deliberately excluded: it holds the interface pointer from a specific
// QPluginLoader::instance() call, which differs after a reload even for the same
// plugin. Comparing only metadata lets a reloaded plugin dedupe against its old entry.
bool PluginEntry::operator==(const PluginEntry& rhs) const {
    return version.major == rhs.version.major && version.minor == rhs.version.minor && version.patch == rhs.version.patch && iid == rhs.iid &&
           name == rhs.name && description == rhs.description && implementedInterfaces == rhs.implementedInterfaces;
}

}  // namespace dtp
