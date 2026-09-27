#ifndef DTP_FIELDDELIMITERDIALOG_H
#define DTP_FIELDDELIMITERDIALOG_H

#include "core/Global.h"

#include <QDialog>

QT_BEGIN_NAMESPACE

namespace Ui {
class FieldDelimiterDialog;
}

QT_END_NAMESPACE

namespace dtp {

class FieldDelimiterDialog : public QDialog {
    Q_OBJECT
    Ui::FieldDelimiterDialog* _ui;
    std::string _delimiter;

   public:
    explicit FieldDelimiterDialog(QWidget* parent, const std::vector<std::string>& candidates);

    ~FieldDelimiterDialog() override;

    std::string delimiter() const {
        return _delimiter;
    }

   public slots:
    void delimiterUpdated(size32 index);

   public:
    FieldDelimiterDialog(const FieldDelimiterDialog&) = delete;

    FieldDelimiterDialog(FieldDelimiterDialog&&) = delete;

    FieldDelimiterDialog& operator=(const FieldDelimiterDialog&) = delete;

    FieldDelimiterDialog& operator=(FieldDelimiterDialog&&) = delete;
};

}  // namespace dtp

#endif
