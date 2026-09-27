
#ifndef DTP_PLUGINDIALOG_H
#define DTP_PLUGINDIALOG_H

#include "plugin/PluginLibrary.h"

#include <QDialog>

QT_BEGIN_NAMESPACE

namespace Ui {
class PluginDialog;
}

QT_END_NAMESPACE

namespace dtp {

class PluginDialog : public QDialog {
    Q_OBJECT
    Ui::PluginDialog* _ui;
    PluginLibraryPtr _pluginLibrary;

   public:
    explicit PluginDialog(const PluginLibraryPtr& pluginLibrary, QWidget* parent = nullptr);
    ~PluginDialog() override;

   private:
    void loadLibrary();
};

}  // namespace dtp

#endif
