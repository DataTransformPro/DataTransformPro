
#ifndef DTP_MAPSTEPDIALOG_H
#define DTP_MAPSTEPDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE

namespace Ui {
class MapStepDialog;
}

QT_END_NAMESPACE

namespace dtp {

class MapStepDialog : public QDialog {
    Q_OBJECT

   public:
    explicit MapStepDialog(QWidget* parent = nullptr);
    ~MapStepDialog() override;

   private:
    Ui::MapStepDialog* ui;
};
}  // namespace dtp

#endif  // DTP_MAPSTEPDIALOG_H
