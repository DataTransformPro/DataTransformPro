#ifndef DTP_DATATRANSFORMPRO_H
#define DTP_DATATRANSFORMPRO_H

#include <QTableWidget>

#include <memory>

#include "../qt/KernelDataMessage.h"
#include "controller/FileController.h"
#include "controller/GroupController.h"
#include "controller/ReportController.h"
#include "controller/ScriptController.h"

QT_BEGIN_NAMESPACE

namespace Ui {
class DataTransformPro;
}

QT_END_NAMESPACE

// plugin-api interfaces live in namespace api (separate repo)
namespace api {
class KernelDensityPluginInterface;
}  // namespace api

namespace dtp {

class DataframeStatsCache;
using DataframeStatsCachePtr = std::shared_ptr<DataframeStatsCache>;

class ApplicationConfiguration;
using ApplicationConfigurationPtr = std::shared_ptr<ApplicationConfiguration>;

class Theme;
using ThemePtr = std::shared_ptr<Theme>;

class DataTransformPro : public QMainWindow, public ISubscriber {
    Q_OBJECT

    std::unique_ptr<Ui::DataTransformPro> _ui;
    FileController _fileController;
    GroupController _groupController;
    ReportController _reportController;
    ScriptController _scriptController;
    std::shared_ptr<QApplication> _app;
    DataframeStatsCachePtr _statsCache;
    ApplicationConfigurationPtr _config;
    PluginLibraryPtr _pluginLibrary;
    api::KernelDensityPluginInterface* _kdePlugin;

   public:
    void handleMessage(Message& msg) override;

    explicit DataTransformPro(const std::shared_ptr<QApplication>& application, QWidget* parent = nullptr);

    ~DataTransformPro() override;

    Ui::DataTransformPro* getUi() const;

    const FileController& fileController() const;

   public slots:
    void loadWorkspace();

    void newWorkspace();

    void loadFile() const;

    void shutdown() const;

    void selectTreeItem() const;

    void selectTab(int sel) const;

    void closeTab(int index) const;

    void restoreTabs() const;

    void loadConfig(const std::string& dir);

    void showPreferences() const;

    void showPlugins();

    void selectTheme();

    void showLog();

    void showVersion();

    void showAboutQt();

   private:
    void updateDensityPlot(const KernelDataMessage& kde) const;

    void updateTheme(const Id& themeId) const;

    void clearDensityPlot() const;

    void loadPlugins();

    void loadStyleSheet(const std::string& resourcePath) const;

    void initializeDensityPlot();

    void handleUpdatedTheme(const ThemePtr& m) const;
};

}  // namespace dtp

#endif
