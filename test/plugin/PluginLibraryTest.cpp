#include <catch2/catch_test_macros.hpp>
#include "io/Directory.h"
#include "plugin/PluginLibrary.h"

#include "helper/ApplicationHelper.h"
#include "helper/SamplePluginHelper.h"

#include <QPointer>
#include <QTextDocument>

using namespace dtp;
using namespace api;

class QtFixture {
   protected:
    QtFixture() {
        // So plugin path is resolved correctly to application's run directory
        app = createTestApplicationShared();
    }

    ~QtFixture() {
    }

    std::shared_ptr<QApplication> app;
};

static LicenseStatus licenseOf(const PluginEntry* entry) {
    REQUIRE(entry != nullptr);
    return std::visit([](auto* plugin) { return plugin->licenseStatus(); }, entry->handle);
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary constructor initializes empty plugin list", "[PluginLibrary]") {
    PluginLibrary library;
    REQUIRE(library.plugins().empty());
    REQUIRE(library.path() == PluginLibrary::pluginPath());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary pluginPath returns valid path", "[PluginLibrary]") {
    QString path = PluginLibrary::pluginPath();
    REQUIRE(!path.isEmpty());
    REQUIRE(path.contains("plugins"));
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary userPluginPath is in the settings folder", "[PluginLibrary]") {
    const std::filesystem::path path(PluginLibrary::userPluginPath().toStdString());
    REQUIRE(path == std::filesystem::path(homeDirectory()) / DIR_DTP / USER_PLUGINS_DIR);
    REQUIRE(PluginLibrary::userPluginPath() != PluginLibrary::pluginPath());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary constructor stores the given path without loading", "[PluginLibrary]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.path() == samplePluginPath());
    REQUIRE(library.plugins().empty());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary load of a missing directory yields no plugins", "[PluginLibrary]") {
    PluginLibrary library(samplePluginPath() + "/doesNotExist");
    REQUIRE(library.load());
    REQUIRE(library.plugins().empty());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary lookups on an empty library find nothing", "[PluginLibrary]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.plugin<ReportPluginInterface>() == nullptr);
    REQUIRE(library.pluginsMatching<ReportPluginInterface>().empty());
    REQUIRE(library.pluginAs<KernelDensityPluginInterface, WidgetPluginInterface>() == nullptr);
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary addPlugin ignores duplicates", "[PluginLibrary]") {
    PluginLibrary library(samplePluginPath());
    PluginEntry entry;
    entry.name = "Manual";
    entry.iid = "org.epistatic.ManualInterface/1.0";
    entry.version = PluginVersion(1, 0, 0);

    library.addPlugin(entry);
    library.addPlugin(entry);
    REQUIRE(library.plugins().size() == 1);
}

#ifdef DTP_OSX
TEST_CASE_METHOD(QtFixture, "PluginLibrary load processes sample plugin directory", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    // sample_unknown_interface is rejected, the rest load
    REQUIRE(library.plugins().size() == samplePluginCount);
    REQUIRE(findSamplePlugin(library, "Sample Unknown Interface") == nullptr);

    for (const auto& entry : library.plugins()) {
        REQUIRE(!entry.name.isEmpty());
        REQUIRE(!entry.description.isEmpty());
        REQUIRE(entry.object != nullptr);
        REQUIRE(entry.implementedInterfaces.contains(entry.iid));
        REQUIRE(entry.implementedInterfaces.contains(qobject_interface_iid<PluginInterface*>()));
    }

    SECTION("metadata comes from the plugin and its json") {
        const PluginEntry* alpha = findSamplePlugin(library, "Sample Report Alpha");
        REQUIRE(alpha != nullptr);
        REQUIRE(alpha->description == "Sample report plugin with a valid license");
        REQUIRE(alpha->version == PluginVersion(1, 0, 0));
        REQUIRE(alpha->iid == qobject_interface_iid<ReportPluginInterface*>());
        REQUIRE(alpha->implementedInterfaces.size() == 2);

        const PluginEntry* kde = findSamplePlugin(library, "Sample Kernel Density");
        REQUIRE(kde != nullptr);
        REQUIRE(kde->version == PluginVersion(3, 0, 0));
        REQUIRE(kde->iid == qobject_interface_iid<KernelDensityPluginInterface*>());
        REQUIRE(kde->implementedInterfaces.size() == 3);

        const PluginEntry* widget = findSamplePlugin(library, "Sample Widget");
        REQUIRE(widget != nullptr);
        REQUIRE(widget->iid == qobject_interface_iid<WidgetPluginInterface*>());

        const PluginEntry* script = findSamplePlugin(library, "Sample Script");
        REQUIRE(script != nullptr);
        REQUIRE(script->version == PluginVersion(1, 1, 0));
        REQUIRE(script->iid == qobject_interface_iid<ScriptPluginInterface*>());
        REQUIRE(script->implementedInterfaces.size() == 2);
    }

    SECTION("handle holds the plugin's most-derived interface") {
        const PluginEntry* beta = findSamplePlugin(library, "Sample Report Beta");
        REQUIRE(beta != nullptr);
        REQUIRE(std::get_if<ReportPluginInterface*>(&beta->handle) != nullptr);

        const PluginEntry* kde = findSamplePlugin(library, "Sample Kernel Density");
        REQUIRE(kde != nullptr);
        REQUIRE(std::get_if<KernelDensityPluginInterface*>(&kde->handle) != nullptr);

        const PluginEntry* widget = findSamplePlugin(library, "Sample Widget");
        REQUIRE(widget != nullptr);
        REQUIRE(std::get_if<WidgetPluginInterface*>(&widget->handle) != nullptr);

        const PluginEntry* script = findSamplePlugin(library, "Sample Script");
        REQUIRE(script != nullptr);
        REQUIRE(std::get_if<ScriptPluginInterface*>(&script->handle) != nullptr);
    }

    SECTION("license states come from each plugin") {
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Report Alpha")) == LicenseStatus::Valid);
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Report Beta")) == LicenseStatus::Expired);
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Report Gamma")) == LicenseStatus::Unlicensed);
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Kernel Density")) == LicenseStatus::Invalid);
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Widget")) == LicenseStatus::Valid);
        REQUIRE(licenseOf(findSamplePlugin(library, "Sample Script")) == LicenseStatus::Valid);
    }

    SECTION("addPlugin appends an entry not loaded from disk") {
        PluginEntry entry;
        entry.name = "Manual";
        entry.iid = "org.epistatic.ManualInterface/1.0";
        library.addPlugin(entry);
        REQUIRE(library.plugins().size() == samplePluginCount + 1);
    }
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary loadFrom adds a second directory", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath() + "/doesNotExist");
    REQUIRE(library.load());
    REQUIRE(library.plugins().empty());

    REQUIRE(library.loadFrom(samplePluginPath()));
    REQUIRE(library.plugins().size() == samplePluginCount);

    // a missing user directory keeps the plugins that are already loaded
    REQUIRE(library.loadFrom(samplePluginPath() + "/doesNotExist"));
    REQUIRE(library.plugins().size() == samplePluginCount);
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary plugin returns first plugin implementing interface", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    // plugins load in file name order, so alpha is the first report plugin
    auto* report = library.plugin<ReportPluginInterface>();
    REQUIRE(report != nullptr);
    REQUIRE(report->pluginName() == "Sample Report Alpha");

    auto* kde = library.plugin<KernelDensityPluginInterface>();
    REQUIRE(kde != nullptr);
    REQUIRE(kde->pluginName() == "Sample Kernel Density");

    // matches the primary interface only: the KDE plugin's widget interface is secondary
    auto* widget = library.plugin<WidgetPluginInterface>();
    REQUIRE(widget != nullptr);
    REQUIRE(widget->pluginName() == "Sample Widget");
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary pluginsMatching returns all implementing plugins", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    SECTION("report plugins in load order") {
        const auto reports = library.pluginsMatching<ReportPluginInterface>();
        REQUIRE(reports.size() == 3);
        REQUIRE(reports[0]->pluginName() == "Sample Report Alpha");
        REQUIRE(reports[1]->pluginName() == "Sample Report Beta");
        REQUIRE(reports[2]->pluginName() == "Sample Report Gamma");
        // first match agrees with plugin<T>()
        REQUIRE(reports.front() == library.plugin<ReportPluginInterface>());
    }

    SECTION("script plugins") {
        const auto scripts = library.pluginsMatching<ScriptPluginInterface>();
        REQUIRE(scripts.size() == 1);
        REQUIRE(scripts[0]->pluginName() == "Sample Script");
    }

    SECTION("secondary interfaces match too") {
        // sample_kernel_density via its secondary interface, sample_widget via its primary one
        const auto widgets = library.pluginsMatching<WidgetPluginInterface>();
        REQUIRE(widgets.size() == 2);
        REQUIRE(widgets[0]->pluginName() == "Sample Kernel Density");
        REQUIRE(widgets[1]->pluginName() == "Sample Widget");
    }

    SECTION("base interface matches every plugin") {
        REQUIRE(library.pluginsMatching<PluginInterface>().size() == samplePluginCount);
    }
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary pluginAs returns a secondary interface", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    auto* widgetPlugin = library.pluginAs<KernelDensityPluginInterface, WidgetPluginInterface>();
    REQUIRE(widgetPlugin != nullptr);
    REQUIRE(widgetPlugin->pluginName() == "Sample Kernel Density");

    // sample_widget doesn't list KernelDensityPluginInterface in Q_INTERFACES
    REQUIRE(library.pluginAs<WidgetPluginInterface, KernelDensityPluginInterface>() == nullptr);
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary destructor destroys plugin widgets", "[PluginLibrary][SamplePlugins]") {
    QPointer<QWidget> kdeWidget;
    QPointer<QWidget> plainWidget;
    {
        PluginLibrary library(samplePluginPath());
        REQUIRE(library.load());

        auto* kdeWidgetPlugin = library.pluginAs<KernelDensityPluginInterface, WidgetPluginInterface>();
        REQUIRE(kdeWidgetPlugin != nullptr);
        kdeWidget = kdeWidgetPlugin->createWidget();
        REQUIRE(kdeWidget != nullptr);
        REQUIRE(kdeWidget->parent() == nullptr);

        auto* widgetPlugin = library.plugin<WidgetPluginInterface>();
        REQUIRE(widgetPlugin != nullptr);
        plainWidget = widgetPlugin->createWidget();
        REQUIRE(plainWidget != nullptr);
    }
    REQUIRE(kdeWidget.isNull());
    REQUIRE(plainWidget.isNull());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary report plugin fills the document", "[PluginLibrary][SamplePlugins]") {
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    FileReport report;
    report.path = "sample.csv";
    report.rows = 10;
    report.columns = 1;
    report.data.push_back(ColumnReport{"Age", 0, "Integer", {}});

    auto* plugin = library.plugin<ReportPluginInterface>();
    REQUIRE(plugin != nullptr);
    QTextDocument document;
    plugin->createReport(report, document);
    REQUIRE(document.toPlainText().contains("sample.csv"));
    REQUIRE(document.toPlainText().contains("Age"));
}
#endif
