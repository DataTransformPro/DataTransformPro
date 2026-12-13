// You may need to build the project (run Qt uic code generator) to get "ui_ReorderStepDialog.h" resolved

#include "ReorderStepDialog.h"
#include "ui_ReorderStepDialog.h"
#include "widget/FieldIcon.h"

#include <algorithm>
#include <vector>

namespace dtp {
namespace {
// each list item stores the position of its input field
constexpr int InputPositionRole = Qt::UserRole;

int inputPosition(const QListWidgetItem* item) {
    return item->data(InputPositionRole).toInt();
}
}  // namespace

/**
 * the input list shows the input fields not in the output, the output list shows the output fields in output order
 */
ReorderStepDialog::ReorderStepDialog(ReorderStepPtr reorderStep, QWidget* parent)
    : QDialog(parent), _reorderStep(std::move(reorderStep)), _ui(new Ui::ReorderStepDialog) {
    _ui->setupUi(this);
    _ui->inputFields->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _ui->outputFields->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _ui->inputFields->setIconSize(fieldIconSize);
    _ui->outputFields->setIconSize(fieldIconSize);

    _ui->inputFields->setObjectName("fieldList");
    _ui->outputFields->setObjectName("fieldList");

    connect(_ui->allRightButton, &QPushButton::clicked, this, [this] { moveAllRight(); });
    connect(_ui->allLeftButton, &QPushButton::clicked, this, [this] { moveAllLeft(); });
    connect(_ui->singleRightButton, &QPushButton::clicked, this, [this] { moveSelectedRight(); });
    connect(_ui->singleLeftButton, &QPushButton::clicked, this, [this] { moveSelectedLeft(); });
    initializeFields();
}

ReorderStepDialog::~ReorderStepDialog() {
    delete _ui;
}

void ReorderStepDialog::accept() {
    applyOrder();
    QDialog::accept();
}

/**
 * the output list shows the saved output fields in output order. The input list shows the other input fields
 */
void ReorderStepDialog::initializeFields() const {
    if (_reorderStep == nullptr) {
        return;
    }
    const size32 inputCount = _reorderStep->inputSize();
    const std::vector<size32>& order = _reorderStep->inputPositions();
    std::vector<bool> used(inputCount, false);

    for (size32 i = 0; i < order.size(); i++) {
        if (order[i] >= inputCount) {
            continue;
        }
        used[order[i]] = true;
        const FieldSpecPtr& field = _reorderStep->outputField(i);
        auto* item = new QListWidgetItem(fieldIcon(field->type()), QString::fromStdString(field->name()));
        item->setData(InputPositionRole, static_cast<int>(order[i]));
        _ui->outputFields->addItem(item);
    }

    for (size32 i = 0; i < inputCount; i++) {
        if (used[i]) {
            continue;
        }
        const FieldSpecPtr& field = _reorderStep->inputField(i);
        auto* item = new QListWidgetItem(fieldIcon(field->type()), QString::fromStdString(field->name()));
        item->setData(InputPositionRole, static_cast<int>(i));
        _ui->inputFields->addItem(item);
    }
}

void ReorderStepDialog::moveAllRight() const {
    while (_ui->inputFields->count() > 0) {
        _ui->outputFields->addItem(_ui->inputFields->takeItem(0));
    }
}

void ReorderStepDialog::moveAllLeft() const {
    while (_ui->outputFields->count() > 0) {
        insertInputItem(_ui->outputFields->takeItem(0));
    }
}

/**
 * appends the selected input fields to the output, in input field order
 */
void ReorderStepDialog::moveSelectedRight() const {
    QList<QListWidgetItem*> selected = _ui->inputFields->selectedItems();
    std::ranges::sort(selected, {}, inputPosition);
    for (QListWidgetItem* item : selected) {
        _ui->outputFields->addItem(_ui->inputFields->takeItem(_ui->inputFields->row(item)));
    }
}

void ReorderStepDialog::moveSelectedLeft() const {
    for (QListWidgetItem* item : _ui->outputFields->selectedItems()) {
        insertInputItem(_ui->outputFields->takeItem(_ui->outputFields->row(item)));
    }
}

void ReorderStepDialog::insertInputItem(QListWidgetItem* item) const {
    if (item == nullptr) {
        return;
    }
    item->setSelected(false);
    const int position = inputPosition(item);
    int row = 0;
    while (row < _ui->inputFields->count() && inputPosition(_ui->inputFields->item(row)) < position) {
        row++;
    }
    _ui->inputFields->insertItem(row, item);
}

/**
 * ReorderStep::addOutputField maps a new output field to the input at the same position, so the
 * step first gets one output field per input field, then moves the listed fields to the front,
 * then removes the fields that are not listed. Existing output fields are kept, so their ids do not change.
 */
void ReorderStepDialog::applyOrder() const {
    if (_reorderStep == nullptr) {
        return;
    }
    const size32 inputCount = _reorderStep->inputSize();
    const std::vector<size32>& order = _reorderStep->inputPositions();

    // output field for each input position
    std::vector<FieldSpecPtr> fields(inputCount);
    for (size32 i = 0; i < order.size(); i++) {
        if (order[i] < inputCount && fields[order[i]] == nullptr) {
            fields[order[i]] = _reorderStep->outputField(i);
        }
    }
    for (size32 i = 0; i < inputCount; i++) {
        if (fields[i] == nullptr) {
            fields[i] = _reorderStep->inputField(i);
        }
    }

    _reorderStep->clearOutputFields();
    for (const FieldSpecPtr& field : fields) {
        _reorderStep->addOutputField(field);
    }

    const auto outputCount = static_cast<size32>(_ui->outputFields->count());
    for (size32 row = 0; row < outputCount; row++) {
        const auto position = static_cast<size32>(inputPosition(_ui->outputFields->item(static_cast<int>(row))));
        _reorderStep->moveField(fields[position]->id(), row);
    }
    while (_reorderStep->outputSize() > outputCount) {
        // copy, as the id belongs to the field being removed
        const Id id = _reorderStep->outputField(outputCount)->id();
        _reorderStep->removeOutputField(id);
    }
}
}  // namespace dtp
