#ifndef DTP_COMBOHELPER_H
#define DTP_COMBOHELPER_H

#include <QComboBox>
#include <QString>
#include <QVariant>
#include <functional>
#include <memory>
#include <utility>

namespace dtp {

class DataFrameSpec;
class FieldSpec;

namespace combo {

// given the raw text the user typed, returns the {displayText, itemData} pair to insert.
using CustomItemBuilder = std::function<std::pair<QString, QVariant>(const QString& text)>;

// when the user finishes editing the combo box, add their newly entered text as a new item,
// tagging it with customTag (nothing is added if the text is empty or already present)
void addCustomItemHandler(const QWidget* parent, QComboBox* combo, const QVariant& customTag = QVariant());

// same, but a builder computes the item's display text and stored data from the raw typed
// text (e.g. wrapping it in a domain-specific "custom value" type) - nothing is added if the
// text is empty or an item with that display text is already present. The combo's current text
// is set back to the raw typed text afterwards, not the display text.
void addCustomItemHandler(const QWidget* parent, QComboBox* combo, const CustomItemBuilder& builder);

// make combo just wide enough to fit its contents
void resizeToFitContents(QComboBox* combo);

// add one item per field in spec: field name as text, field Id as data. Nothing is selected.
void populateFieldCombo(QComboBox* combo, const DataFrameSpec& spec);

void selectItem(QComboBox* combo, const QString& item);

// select the item whose data is field's Id (see populateFieldCombo). no-op if field is null or not in combo
void selectField(QComboBox* combo, const std::shared_ptr<FieldSpec>& field);
}  // namespace combo

}  // namespace dtp

#endif
