#ifndef DTP_FIELDANALYZERDIALOG_H
#define DTP_FIELDANALYZERDIALOG_H

#include <QDialog>

#include "DataFrameTab.h"
#include "controller/DelimiterAnalyzer.h"
#include "model/convert/InputConversion.h"

QT_BEGIN_NAMESPACE

namespace Ui {
class FieldAnalyzerDialog;
}

QT_END_NAMESPACE

namespace dtp {

class FieldAnalyzerDialog : public QDialog {
    Q_OBJECT

    Ui::FieldAnalyzerDialog* _ui;
    DelimiterAnalyzerPtr _analyzer;
    std::unordered_map<int, std::string> _selectedDateFormat;  // column -> date format selected

   public:
    explicit FieldAnalyzerDialog(const DelimiterAnalyzerPtr& analyzer, QWidget* parent = nullptr);
    ~FieldAnalyzerDialog() override;

    InputConversionPtr results() const;
    std::string delimiter() const;

    std::vector<ColumnType> outputTypes() const;

   public slots:
    void loadClicked();
    void cancelClicked();
    void rowSelected(const QTableWidgetItem* current, QTableWidgetItem* old) const;
    void outputTypeUpdated() const;
    void dateFormatUpdated();
    void delimiterUpdated() const;
    void toggleColumnNames(int state) const;

   private:
    void initFields(bool hasHeader) const;
    void fillFieldData(const QTableWidgetItem* item) const;
};

}  // namespace dtp

#endif
