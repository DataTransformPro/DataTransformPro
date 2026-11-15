#include "AddStringFunctionWidget.h"
#include "qt/widget/ComboHelper.h"
#include "ui_AddStringFunctionWidget.h"
#include "model/transform/DataFrameSpec.h"

#include <QComboBox>
#include <QListWidget>

namespace dtp {
namespace {
// store field Id from the spec in data
void populateFieldList(QListWidget* list, const DataFrameSpec& spec) {
    for (const FieldSpecPtr& field : spec.fields()) {
        auto* item = new QListWidgetItem(QString::fromStdString(field->name()), list);
        item->setData(Qt::UserRole, QString::fromStdString(field->id()));
    }
}
}  // namespace

AddStringFunctionWidget::AddStringFunctionWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _ui(std::make_unique<Ui::AddStringFunctionWidget>()), _input(input), _output(output) {
    _ui->setupUi(this);
    populateFieldWidgets();
}

// out of line so ~unique_ptr<Ui::AddStringFunctionWidget> sees the complete type
AddStringFunctionWidget::~AddStringFunctionWidget() = default;

void AddStringFunctionWidget::populateFieldWidgets() const {
    populateFieldList(_ui->inputList, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
}
}  // namespace dtp
