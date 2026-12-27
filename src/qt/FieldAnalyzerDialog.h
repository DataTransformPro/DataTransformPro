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

    bool hasHeader() const;

   public slots:
    void loadClicked();
    void cancelClicked();
    void rowSelected(const QTableWidgetItem* current, QTableWidgetItem* old);
    void outputTypeUpdated();
    void dateFormatUpdated();
    void delimiterUpdated();
    void toggleColumnNames(int state);

   private:
    void initFields(bool hasHeader);
    // one row per analyzed column; clears the table first
    void fillFieldTable(bool hasHeader);
    void fillFieldData(const QTableWidgetItem* item);
};

}  // namespace dtp

#endif
