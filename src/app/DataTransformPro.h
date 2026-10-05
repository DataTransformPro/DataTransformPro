#ifndef DTP_DATATRANSFORMPRO_H
#define DTP_DATATRANSFORMPRO_H

#include <QTableWidget>

#include <memory>

#include "../qt/KernelDataMessage.h"
#include "controller/FileController.h"
#include "controller/GroupController.h"
#include "controller/ReportController.h"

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

class PluginLibrary;
using PluginLibraryPtr = std::shared_ptr<PluginLibrary>;

class Theme;
using ThemePtr = std::shared_ptr<Theme>;

class DataTransformPro : public QMainWindow, public ISubscriber {
    Q_OBJECT

    std::unique_ptr<Ui::DataTransformPro> _ui;
    FileController _fileController;
    GroupController _groupController;
    ReportController _reportController;
    std::shared_ptr<QApplication> _app;
    DataframeStatsCachePtr _statsCache;
    ApplicationConfigurationPtr _config;
    PluginLibraryPtr _pluginLibrary;
    api::KernelDensityPluginInterface* _kdePlugin;

   public:
    void handleMessage(Message* msg) override;

    explicit DataTransformPro(const std::shared_ptr<QApplication>& application, QWidget* parent = nullptr);

    ~DataTransformPro() override;

    Ui::DataTransformPro* getUi() const;

   public slots:
    void loadWorkspace();

    void newWorkspace();

    void loadFile() const;

    void shutdown() const;

    void selectDataFrame() const;

    void selectDataFrameTab(int sel) const;

    void loadConfig(const std::string& dir);

    void showPreferences() const;

    void showPlugins();

    void selectTheme();

   private:
    void setPropertyTableColumnNames() const;

    // clears/resizes the property table, writes the shared "Column"/"Rows" rows, and sets
    // row to the next free row - shared by every updatePropertyTable(...) overload below
    QTableWidget* beginPropertyTable(const std::string& columnName, size32 column, size32 n, size32 totalRows, size32& row) const;

    // writes the shared "Missing (NA)"/"Missing (NA) %" rows, returns the next free row
    static size32 addMissingValueRows(QTableWidget* table, size32 row, size32 naCount, size32 n);

    void updatePropertyTable(const NumericStatisticsPtr& stats) const;

    void updatePropertyTable(const StringStatisticsPtr& stats) const;

    void updatePropertyTable(const CategoryStatisticsPtr& stats) const;

    void updatePropertyTable(const DateStatisticsPtr& stats) const;

    void updateDensityPlot(const KernelDataMessage* kde) const;

    void updateTheme(const Id& themeId) const;

    void clearDensityPlot() const;

    void loadPlugins();

    void loadStyleSheet(const std::string& resourcePath) const;

    void initializeDensityPlot();

    void handleUpdatedTheme(const ThemePtr& m) const;

    static size32 addPropertyRow(const std::string& name, const std::string& value, size32 row, QTableWidget* table);

    static size32 addPropertyHeaderRow(const std::string& name, const std::string& value, size32 row, QTableWidget* table, const QFont& font);

    static size32 addIntegerPropertyRow(const std::string& name, size32 value, size32 row, QTableWidget* table);

    static size32 addDoublePropertyRow(const std::string& name, double value, size32 row, QTableWidget* table);

    static size32 addPropertyRow(const QString& name, const QString& value, size32 row, QTableWidget* table);
};

}  // namespace dtp

#endif
