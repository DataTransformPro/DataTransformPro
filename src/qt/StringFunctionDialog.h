
#ifndef DTP_STRINGFUNCTIONDIALOG_H
#define DTP_STRINGFUNCTIONDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE

namespace Ui {
class StringFunctionDialog;
}

QT_END_NAMESPACE

namespace dtp {

class StringFunctionDialog : public QDialog {
    Q_OBJECT

   public:
    explicit StringFunctionDialog(QWidget* parent = nullptr);
    ~StringFunctionDialog() override;

   private:
    Ui::StringFunctionDialog* ui;
};
}  // namespace dtp

#endif  // DTP_STRINGFUNCTIONDIALOG_H
