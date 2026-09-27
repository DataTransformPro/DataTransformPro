
#ifndef DTP_THEMEDIALOG_H
#define DTP_THEMEDIALOG_H

#include <QDialog>
#include "../model/Theme.h"

QT_BEGIN_NAMESPACE

namespace Ui {
class ThemeDialog;
}

QT_END_NAMESPACE

namespace dtp {

class ThemeDialog : public QDialog {
    Q_OBJECT

   public:
    explicit ThemeDialog(const std::vector<ThemePtr>& themes, QWidget* parent = nullptr);
    ~ThemeDialog() override;

    Id selectedThemeId() const;

   private:
    Ui::ThemeDialog* _ui;
};

}  // namespace dtp

#endif
