#include "PluginLibrary.h"

#include "core/ContainerHelper.h"
#include "io/Directory.h"
#include <QPluginLoader>
#include <QLibrary>
#include <QDir>
#include <QJsonObject>
#include <QJsonArray>
#include <QCoreApplication>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include "dtp/PluginInterface.h"
#include "dtp/WidgetPluginInterface.h"
#include "dtp/KernelDensityPluginInterface.h"
#include <type_traits>
#include <utility>

using namespace api;

namespace dtp {

static auto logger = spdlog::basic_logger_mt("PluginLibrary", LOG_FILE());

// The helpers below have internal linkage: each translation unit that defines them gets its own private copy,
//  and the symbols aren't exported for other .cpp files to link against or accidentally collide with
namespace {

// Tries `object` against each interface type in Variant's alternative list in turn,
// matching Qt's runtime IID for that type against `iid`. PluginEntry::PluginHandle
// (declared in PluginEntry.h) is the single source of truth for which interfaces
// exist - add a new interface there and this dispatch picks it up automatically,
// with no second list of types to keep in sync here.
template <typename Variant, std::size_t... Is>
Variant metaCastImpl(QObject* object, const QString& iid, std::index_sequence<Is...>) {
    Variant result;
    auto tryAlternative = [&]<std::size_t I>() {
        using T = std::remove_pointer_t<std::variant_alternative_t<I, Variant>>;
        if (iid == qobject_interface_iid<T*>()) {
            result = Variant{qobject_cast<T*>(object)};
        }
    };
    (tryAlternative.template operator()<Is>(), ...);
    return result;
}

// qobject_cast needs the interface type at compile time, but the IID we get back
// from a plugin's metadata is only known at runtime - so dispatch on the string
// and hand back a variant holding the pointer at whichever concrete interface
// level actually matched, rather than slicing it down to the common
// PluginInterface* base.
PluginEntry::PluginHandle metaCast(QObject* object, const QString& iid) {
    using Handle = PluginEntry::PluginHandle;
    return metaCastImpl<Handle>(object, iid, std::make_index_sequence<std::variant_size_v<Handle>>{});
}

// All PluginHandle alternatives derive from PluginInterface, so this recovers
// the common base regardless of which concrete interface meta_cast matched -
// enough to call the shared virtuals (pluginName/pluginDescription/version).
PluginInterface* asPluginInterface(const PluginEntry::PluginHandle& handle) {
    return std::visit([](auto* ptr) -> PluginInterface* { return ptr; }, handle);
}

}  // namespace

PluginLibrary::PluginLibrary(QString path) : _path(std::move(path)) {
}

PluginLibrary::~PluginLibrary() {
    for (const PluginEntry& entry : _plugins) {
        // a plugin can implement WidgetPluginInterface as a secondary interface (e.g. the KDE
        // plugin), so probe the root object rather than the handle's primary interface
        auto* widgetPlugin = qobject_cast<WidgetPluginInterface*>(entry.object);
        if (widgetPlugin == nullptr) continue;
        try {
            widgetPlugin->destroyWidgets();
        } catch (const std::exception& e) {
            logger->error("Failed to destroy widgets of plugin {}: {}", entry.name.toStdString(), e.what());
        } catch (...) {
            logger->error("Failed to destroy widgets of plugin {}", entry.name.toStdString());
        }
    }
}

bool PluginLibrary::load() {
    return loadFrom(_path);
}

bool PluginLibrary::loadFrom(const QString& path) {
    try {
        const std::size_t alreadyLoaded = _plugins.size();
        QDir pluginsDir(path);

        logger->info("Loading plugins from {}", pluginsDir.absolutePath().toStdString());

        for (const QString& fileName : pluginsDir.entryList(QDir::Files)) {
            if (!QLibrary::isLibrary(fileName)) {
                logger->error("Not a plugin - {}", fileName.toStdString());
                continue;
            }

            QPluginLoader loader(pluginsDir.absoluteFilePath(fileName));
            QObject* pluginObject = loader.instance();

            // Custom keys from Q_PLUGIN_METADATA's FILE json land nested under
            // "MetaData", not at the top level of loader.metaData().
            QJsonObject customData = loader.metaData().value("MetaData").toObject();
            QString key = customData.value("KeyInterface").toString();
            QJsonArray interfaces = customData.value("ImplementedInterfaces").toArray();

            PluginEntry::PluginHandle handle = metaCast(pluginObject, key);
            if (PluginInterface* plugin = asPluginInterface(handle)) {
                PluginEntry pe;
                pe.name = plugin->pluginName();
                pe.description = plugin->pluginDescription();
                pe.iid = key;
                for (const auto& iface : interfaces) {
                    pe.implementedInterfaces.push_back(iface.toString());
                }
                pe.version = plugin->version();
                pe.handle = handle;
                pe.object = pluginObject;
                _plugins.push_back(pe);

                logger->info("Loaded plugin {} version {}", pe.name.toStdString(), pe.version.toString().toStdString());
            } else {
                logger->error("Failed to load plugin {} with interface {}: {}", fileName.toStdString(), key.toStdString(), loader.errorString().toStdString());
            }
        }

        logger->info("Loaded {} plugins successfully", _plugins.size() - alreadyLoaded);
        return true;
    } catch (const std::exception& e) {
        logger->error("Failed to load plugins: {}", e.what());
    }
    return false;
}

void PluginLibrary::addPlugin(const PluginEntry& entry) {
    dtp::addUnique<PluginEntry>(_plugins, entry);
}

const std::vector<PluginEntry>& PluginLibrary::plugins() const {
    return _plugins;
}

const QString& PluginLibrary::path() const {
    return _path;
}

const QString& PluginLibrary::pluginPath() {
    static const QString path = QCoreApplication::applicationDirPath() + "/plugins";
    return path;
}

const QString& PluginLibrary::userPluginPath() {
    static const QString path = QString::fromStdString((std::filesystem::path(homeDirectory()) / DIR_DTP / USER_PLUGINS_DIR).string());
    return path;
}

}  // namespace dtp
