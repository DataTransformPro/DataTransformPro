#include <filesystem>
#include <iostream>
#include <memory>
#include <qapplication.h>
#include <QTabWidget>
#include "default/DefaultPreference.h"
#include "model/convert/InputConversion.h"
#include "model/dataframe/DataFrameLoader.h"
#include "model/transform/ReorderStep.h"
#include "model/transform/Transform.h"
#include "qt/TransformBuildTab.h"
#include "qt/model/TransformQtModel.h"
#include "system/CrashHelper.h"
#include "DialogRunnerHelper.h"

using namespace dtp;

namespace {
// data/gen3_200.csv: "id","counter","name","date","rbc","color" header
DataFrameMetadataPtr gen3Metadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setHeader(true);
    meta->setDelimiter(",");
    meta->setColumnType(0, integerColumn);    // id
    meta->setColumnType(1, integerColumn);    // counter
    meta->setColumnType(2, characterColumn);  // name
    meta->setColumnType(3, dateColumn);       // date
    meta->setColumnType(4, realColumn);       // rbc
    meta->setColumnType(5, categoryColumn);   // color
    return meta;
}
}  // namespace

// shows 2 TransformBuildTabs in a QTabWidget as a standalone window (each tab is a QFrame, not a QDialog)
int main(int argc, char* argv[]) {
    installCrashHandler();
    QApplication app(argc, argv);

    loadStyleSheet(app, ":/image/dark.qss");

    const std::filesystem::path gen3Path = std::filesystem::path(REPO_DIR) / "data" / "gen3_200.csv";
    DataFrameLoader loader(gen3Path, gen3Metadata(), defaultPreferences(), std::make_shared<InputConversion>());
    loader.spawn(NO_ID);
    loader.dataThread()->wait();
    if (loader.loadFailed()) {
        std::cerr << "Failed to load " << gen3Path << std::endl;
        return 1;
    }

    // input and output are the same file: this harness must not call Transform::execute(), as it overwrites the output
    const DataFramePtr gen3 = loader.dataFrame();
    const TransformPtr transform = std::make_shared<Transform>("my transform", defaultPreferences());
    transform->setName("gen3_200");
    transform->addStep(std::make_shared<ReorderStep>("Reorder Fields", transform->pipeline(), makeDataFrameSpec(gen3), makeDataFrameSpec(gen3)));
    TransformQtModel model(transform);

    // declared after tabs and model: each tab is destroyed first, and removes itself from tabs
    QTabWidget tabs;
    TransformBuildTab first;
    first.setTransform(transform, &model);
    TransformBuildTab second;
    tabs.addTab(&first, first.windowIcon(), "Transform 1");
    tabs.addTab(&second, second.windowIcon(), "Transform 2");
    tabs.setWindowTitle("Transform Build Tab");
    tabs.resize(1000, 700);
    tabs.show();

    return app.exec();
}
