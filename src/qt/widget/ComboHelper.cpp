
#include "ComboHelper.h"
#include "model/transform/DataFrameSpec.h"

#include <qfontdatabase.h>
#include <QLineEdit>

namespace dtp {

namespace combo {
/**
 *
 * @param parent
 * @param combo
 * @param customTag user data is a string tag which uniquely identifies a custom item
 */
void addCustomItemHandler(const QWidget* parent, QComboBox* combo, const QVariant& customTag) {
    addCustomItemHandler(parent, combo, [customTag](const QString& text) { return std::make_pair(text, customTag); });
}

void addCustomItemHandler(const QWidget* parent, QComboBox* combo, const CustomItemBuilder& builder) {
    parent->connect(combo->lineEdit(), &QLineEdit::editingFinished, parent, [combo, builder]() {
        const QString text = combo->currentText();
        if (!text.isEmpty()) {
            const auto [displayText, data] = builder(text);
            if (combo->findText(text) == -1 && combo->findText(displayText) == -1) {
                combo->addItem(displayText, data);
                resizeToFitContents(combo);
            }
        }
        combo->setCurrentText(text);
    });
}

void resizeToFitContents(QComboBox* combo) {
    if (combo->count() == 0) return;

    QFont fixedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const QFontMetrics fm(fixedFont);
    int maxItemWidth = 0;
    for (int i = 0; i < combo->count(); ++i) maxItemWidth = (std::max)(maxItemWidth, fm.horizontalAdvance(combo->itemText(i)));
    combo->setMaximumWidth(maxItemWidth + 40);  // padding for dropdown arrow/frame
}

void populateFieldCombo(QComboBox* combo, const DataFrameSpec& spec) {
    for (const FieldSpecPtr& field : spec.fields()) {
        combo->addItem(QString::fromStdString(field->name()), QString::fromStdString(field->id()));
    }
    combo->setCurrentIndex(-1);
}

/**
 * case insensitive match
 * @param combo
 * @param item
 */
void selectItem(QComboBox* combo, const QString& item) {
    int index = combo->findText(item, Qt::MatchFixedString); // Case-insensitive
    if (index != -1) {
        combo->setCurrentIndex(index);
    }
}

void selectField(QComboBox* combo, const FieldSpecPtr& field) {
    if (field == nullptr) {
        return;
    }
    const int index = combo->findData(QString::fromStdString(field->id()));
    if (index != -1) {
        combo->setCurrentIndex(index);
    }
}
}  // namespace combo

}  // namespace dtp
