// You may need to build the project (run Qt uic code generator) to get "ui_PreferenceDialog.h" resolved

#include "PreferenceDialog.h"

#include <algorithm>

#include <QLabel>
#include <QLineEdit>
#include <qplaintextedit.h>

#include "ui_PreferenceDialog.h"
#include "widget/DialogHelper.h"
#include "core/Preference.h"
#include "tree/TreeHelper.h"
#include "widget/ComboHelper.h"
#include <QCheckBox>
#include <QColorDialog>
#include <QFontComboBox>
#include <QGridLayout>
#include <QPushButton>

namespace dtp {

static constexpr int COMBO_MIN_HEIGHT = 26;
static constexpr std::string_view TAB_DESCRIPTION = "TAB";
static constexpr int FONT_SIZE_MIN = 5;
static constexpr int FONT_SIZE_MAX = 20;

// Which preference page a tree item shows. Stored on each item (Qt::UserRole) so that
// preferenceSelected() dispatches on this, not on the item's user-visible text.
enum class PreferencePage { None = 0, Delimiter, Dates, Quotes, Show, Fonts, Colours };

// The one place the tree labels (from PreferenceDialog.ui) are tied to pages.
static constexpr std::pair<std::string_view, PreferencePage> PAGE_LABELS[] = {
    {"Delimiter", PreferencePage::Delimiter}, {"Dates", PreferencePage::Dates}, {"Quotes", PreferencePage::Quotes},
    {"Show", PreferencePage::Show},           {"Fonts", PreferencePage::Fonts}, {"Colours", PreferencePage::Colours},
};

// One row on the Fonts page: family and size preferences edited together.
struct FontRow {
    std::string_view label;
    std::string_view familyField;
    std::string_view sizeField;
    bool fixedWidth;
};

static constexpr FontRow FONT_ROWS[] = {
    {"Application", PREF_FIELD_FONT_GLOBAL, PREF_FIELD_FONT_GLOBAL_SIZE, false},
    {"Column", PREF_FIELD_FONT_COLUMN, PREF_FIELD_FONT_COLUMN_SIZE, false},
    {"Column Header", PREF_FIELD_FONT_COLUMN_HEADER, PREF_FIELD_FONT_COLUMN_HEADER_SIZE, false},
    {"Script", PREF_FIELD_FONT_SCRIPT, PREF_FIELD_FONT_SCRIPT_SIZE, true},
    {"Report", PREF_FIELD_FONT_REPORT, PREF_FIELD_FONT_REPORT_SIZE, false},
};

// One row on the Colours page: a column type colour preference.
struct ColourRow {
    std::string_view label;
    std::string_view field;
};

static constexpr ColourRow COLOUR_ROWS[] = {
    {"Boolean", PREF_FIELD_COLOUR_BOOL},      {"Integer", PREF_FIELD_COLOUR_INT},       {"Real", PREF_FIELD_COLOUR_REAL},
    {"String", PREF_FIELD_COLOUR_STRING},     {"Category", PREF_FIELD_COLOUR_CATEGORY}, {"Date", PREF_FIELD_COLOUR_DATE},
    {"Row Number", PREF_FIELD_COLOUR_ROWNUM},
};

// Colour swatch buttons keep their colour (#rrggbb) in this property; the stylesheet only shows it.
static constexpr const char* COLOUR_PROPERTY = "colour";

static void setButtonColour(QPushButton* button, const QColor& colour) {
    button->setProperty(COLOUR_PROPERTY, colour.name());
    button->setText(colour.name());
    button->setStyleSheet(
        QString("QPushButton { background-color: %1; color: %2; }").arg(colour.name(), colour.lightness() > 128 ? QString("black") : QString("white")));
}

// Wraps valueWidget in a labelled row (label + value + trailing stretch), tags it with
// identifier for showPreferenceWidget's sibling show/hide lookup, and inserts it into
// targetLayout just before the trailing stretch item.
static QWidget* buildPreferenceRow(const QString& labelText, QWidget* valueWidget, const QString& identifier, QVBoxLayout* targetLayout) {
    QHBoxLayout* rowLayout = new QHBoxLayout();
    rowLayout->setContentsMargins(0, 0, 0, 4);  // leave room below the combo for its native bottom border
    rowLayout->setAlignment(Qt::AlignLeft);

    QLabel* nameLabel = new QLabel(labelText);
    rowLayout->addWidget(nameLabel);

    rowLayout->addWidget(valueWidget);
    rowLayout->addStretch();  // keep value widget next to label instead of expanding across the row

    QWidget* rowWidget = new QWidget();
    rowWidget->setAccessibleIdentifier(identifier);
    rowWidget->setLayout(rowLayout);
    targetLayout->insertWidget(targetLayout->count() - 1, rowWidget);  // before the trailing stretch
    return rowWidget;
}

PreferenceDialog::PreferenceDialog(const UserPreferenceListPtr& prefs, QWidget* parent)
    : QDialog(parent), _preferenceList(prefs), _ui(new Ui::PreferenceDialog) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    QFrame* frame = _ui->propertyFrame;
    QVBoxLayout* layout = new QVBoxLayout(frame);
    layout->addStretch();  // keeps fields stuck to the top; every show*Fields widget is
    // inserted before this so it always stays the last item

    // prevent Enter pressed in a field (e.g. the editable delimiter combo) from
    // triggering saveButton's autoDefault click and closing the dialog
    _ui->saveButton->setAutoDefault(false);
    _ui->cancelButton->setAutoDefault(false);

    for (const auto& [label, page] : PAGE_LABELS) {
        QTreeWidgetItem* item = tree::findItem(_ui->preferenceTree, std::string(label));
        assert(item != nullptr && "preference tree label changed - update PAGE_LABELS");
        if (item != nullptr) item->setData(0, Qt::UserRole, static_cast<int>(page));
    }
}

PreferenceDialog::~PreferenceDialog() {
    delete _ui;
}

/**
 * @brief Accepts and commits the current changes made in the preference dialog.
 * Save user preferences
 *
 */
void PreferenceDialog::accept() {
    commitComboPreference(_dateFieldsWidget, PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT);
    commitComboPreference(_delimiterFieldsWidget, PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM);
    commitCheckboxPreference(_quoteFieldsWidget, PREF_CAT_DATA_PROCESS, PREF_FIELD_STRIP_QUOTES);
    commitCheckboxPreference(_displayFieldsWidget, PREF_CAT_DISPLAY, PREF_FIELD_SHOW_QUOTES);
    for (const FontRow& row : FONT_ROWS) {
        commitFontPreference(_fontFieldsWidget, row.familyField, row.sizeField);
    }
    for (const ColourRow& row : COLOUR_ROWS) {
        commitColourPreference(_colourFieldsWidget, row.field);
    }
    QDialog::accept();
}

/**
 *  Save user selection to preference list
 * @param fieldsWidget
 * @param category
 * @param field
 */
void PreferenceDialog::commitComboPreference(const QWidget* fieldsWidget, std::string_view category, std::string_view field) {
    if (fieldsWidget == nullptr) return;

    const QList<QComboBox*> match = fieldsWidget->findChildren<QComboBox*>();
    assert(match.size() == 1 && "fieldsWidget should only have one combo");
    if (match.isEmpty()) return;
    const QComboBox* combo = match.at(0);
    UserPreferencePtr pref = _preferenceList->preference(category, field);
    if (pref == nullptr) return;
    const QVariant data = combo->currentData();
    // editable text that maps to no item has no item data; use the typed text instead
    const QString unmapped = data.isValid() ? data.value<DisplayValue>().value : combo->currentText();

    QString value = unmapped;
    if (value == TAB_DESCRIPTION) value = "\t";  // hack for now
    const std::string newVal = value.toStdString();

    const std::string oldVal = pref->value();
    if (oldVal != newVal) {
        _updatedPreferences.emplace_back(pref);
    }
    pref->setValue(newVal);

    for (size32 i = 0; i < combo->count(); i++) {
        QVariant v = combo->itemData(i);
        DisplayValue dVal = v.value<DisplayValue>();
        if (dVal.isCustom) {
            pref->setCustomValue(dVal.value.toStdString());
        }
    }
}

/**
 *  Save user selection to preference list
 * @param fieldsWidget
 * @param category
 * @param field
 */
void PreferenceDialog::commitCheckboxPreference(const QWidget* fieldsWidget, std::string_view category, std::string_view field) {
    if (fieldsWidget == nullptr) return;

    QList<QCheckBox*> match = fieldsWidget->findChildren<QCheckBox*>();
    assert(match.size() == 1 && "fieldsWidget should only have one checkbox");
    if (match.isEmpty()) return;
    const QCheckBox* checkbox = match.at(0);
    UserPreferencePtr pref = _preferenceList->preference(category, field);
    if (pref == nullptr) return;
    bool oldVal = pref->valueAsBoolean();
    bool newVal = checkbox->isChecked();
    pref->setValue(newVal);
    if (oldVal != newVal) {
        _updatedPreferences.emplace_back(pref);
    }
}

/**
 *  Save font family and size to preference list. Widgets are found by objectName,
 *  which showFontFields() sets to the preference field name.
 * @param fieldsWidget
 * @param familyField
 * @param sizeField
 */
void PreferenceDialog::commitFontPreference(const QWidget* fieldsWidget, std::string_view familyField, std::string_view sizeField) {
    if (fieldsWidget == nullptr) return;

    const QFontComboBox* combo = fieldsWidget->findChild<QFontComboBox*>(QString::fromUtf8(familyField));
    UserPreferencePtr familyPref = _preferenceList->preference(PREF_CAT_DISPLAY, familyField);
    if (combo != nullptr && familyPref != nullptr) {
        const std::string newVal = combo->currentFont().family().toStdString();
        if (familyPref->value() != newVal) {
            familyPref->setValue(newVal);
            _updatedPreferences.emplace_back(familyPref);
        }
    }

    const QComboBox* sizeCombo = fieldsWidget->findChild<QComboBox*>(QString::fromUtf8(sizeField));
    UserPreferencePtr sizePref = _preferenceList->preference(PREF_CAT_DISPLAY, sizeField);
    if (sizeCombo != nullptr && sizePref != nullptr) {
        const int newVal = sizeCombo->currentData().toInt();
        if (sizePref->valueAsInt() != newVal) {
            sizePref->setValue(newVal);
            _updatedPreferences.emplace_back(sizePref);
        }
    }
}

/**
 *  Save a colour to preference list. The button is found by objectName,
 *  which showColourFields() sets to the preference field name.
 * @param fieldsWidget
 * @param field
 */
void PreferenceDialog::commitColourPreference(const QWidget* fieldsWidget, std::string_view field) {
    if (fieldsWidget == nullptr) return;

    const QPushButton* button = fieldsWidget->findChild<QPushButton*>(QString::fromUtf8(field));
    UserPreferencePtr pref = _preferenceList->preference(PREF_CAT_DISPLAY, field);
    if (button == nullptr || pref == nullptr) return;

    const std::string newVal = button->property(COLOUR_PROPERTY).toString().toStdString();
    if (pref->value() != newVal) {
        pref->setValue(newVal);
        _updatedPreferences.emplace_back(pref);
    }
}

void PreferenceDialog::preferenceSelected() {
    QTreeWidgetItem* item = _ui->preferenceTree->currentItem();
    if (item) {
        switch (static_cast<PreferencePage>(item->data(0, Qt::UserRole).toInt())) {
            case PreferencePage::Delimiter:
                showDelimiterFields();
                break;
            case PreferencePage::Dates:
                showDateFields();
                break;
            case PreferencePage::Quotes:
                showQuoteFields();
                break;
            case PreferencePage::Show:
                showDisplayFields();
                break;
            case PreferencePage::Fonts:
                showFontFields();
                break;
            case PreferencePage::Colours:
                showColourFields();
                break;
            case PreferencePage::None:
                break;  // group node such as "Data Processing" - nothing to show
        }
    }
}

/**
 * Builds (once) and shows a labelled combo-box preference row, populated with options
 * plus any custom values already saved for the preference. Reused across every
 * combo-based preference field so any structural change is made in one place.
 * @param cachedWidget
 * @param label
 * @param category
 * @param field
 * @param options
 * @return  nullptr if no relevant preference exists
 */
QWidget* PreferenceDialog::buildOrShowComboRow(QWidget*& cachedWidget, const QString& label, std::string_view category, std::string_view field,
                                               const std::vector<DisplayValue>& options) {
    QFrame* frame = _ui->propertyFrame;
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(frame->layout());

    // build the row once and reuse it on every subsequent selection instead
    // of tearing it down and recreating it
    if (cachedWidget == nullptr) {
        if (layout == nullptr) return nullptr;

        const UserPreferencePtr pref = _preferenceList->preference(category, field);

        if (pref == nullptr) return nullptr;

        QComboBox* combo = new QComboBox();
        combo->setMinimumHeight(COMBO_MIN_HEIGHT);

        for (const DisplayValue& option : options) {
            combo->addItem(option.toString(), QVariant::fromValue(option));
        }
        // add custom values saved previously by the user
        for (const auto& customValue : pref->customValues()) {
            auto dv = DisplayValue("Custom", QString::fromStdString(customValue), true);
            combo->addItem(dv.toString(), QVariant::fromValue(dv));
        }

        combo->setEditable(true);
        // insert custom entries ourselves (below) so they're added consistently whether
        // the user presses Enter or simply moves focus away (Tab, click elsewhere, etc.)
        combo->setInsertPolicy(QComboBox::NoInsert);
        combo::addCustomItemHandler(this, combo, [](const QString& text) {
            const auto dv = DisplayValue("Custom", text, true);
            return std::make_pair(dv.toString(), QVariant::fromValue(dv));
        });
        QString savedValue = QString::fromStdString(pref->value());
        if (savedValue == "\t") savedValue = QString::fromUtf8(TAB_DESCRIPTION);  // inverse of the commit-time mapping
        // match the stored value exactly - a substring match on the label would pick e.g.
        // "Date (dd-MM-yyyy)" for "dd-MM-yy", and accept() would then overwrite the saved value
        int item = -1;
        for (int i = 0; i < combo->count(); ++i) {
            if (combo->itemData(i).value<DisplayValue>().value == savedValue) {
                item = i;
                break;
            }
        }
        // a saved value that isn't listed is kept as a custom entry rather than replaced
        if (item == -1 && !savedValue.isEmpty()) {
            const auto dv = DisplayValue("Custom", savedValue, true);
            combo->addItem(dv.toString(), QVariant::fromValue(dv));
            item = combo->count() - 1;
        }
        combo->setCurrentIndex(item != -1 ? item : 0);

        // constrain width to the longest item so the combo doesn't stretch across the row
        combo::resizeToFitContents(combo);

        cachedWidget = buildPreferenceRow(label, combo, QString::fromUtf8(field), layout);
    }
    showPreferenceWidget(cachedWidget);
    return cachedWidget;
}

// Builds (once) and shows a labelled checkbox preference row. Reused across every
// checkbox-based preference field so any structural change is made in one place.
// Returns nullptr if no relevant preference exists.
QWidget* PreferenceDialog::buildOrShowCheckboxRow(QWidget*& cachedWidget, const QString& label, std::string_view category, std::string_view field) {
    QFrame* frame = _ui->propertyFrame;
    QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(frame->layout());

    // build the row once and reuse it on every subsequent selection instead
    // of tearing it down and recreating it
    if (cachedWidget == nullptr) {
        if (layout == nullptr) return nullptr;

        const UserPreferencePtr pref = _preferenceList->preference(category, field);

        if (pref == nullptr) return nullptr;

        QCheckBox* checkbox = new QCheckBox();
        checkbox->setMinimumHeight(COMBO_MIN_HEIGHT);
        checkbox->setChecked(pref->valueAsBoolean());

        cachedWidget = buildPreferenceRow(label, checkbox, QString::fromUtf8(field), layout);
    }
    showPreferenceWidget(cachedWidget);
    return cachedWidget;
}

void PreferenceDialog::showDelimiterFields() {
    const std::vector<DisplayValue> options = {
        DisplayValue("Comma", ","), DisplayValue("Tab", QString::fromUtf8(TAB_DESCRIPTION)), DisplayValue("Colon", ":"), DisplayValue("Semicolon", ";"), DisplayValue("Pipe", "|"),
    };
    buildOrShowComboRow(_delimiterFieldsWidget, "Field Delimiter", PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM, options);
}

void PreferenceDialog::showDateFields() {
    const std::vector<DisplayValue> options = {
        DisplayValue("Date", "dd-MM-yyyy"),
        DisplayValue("Date", "MM-dd-yyyy"),
        DisplayValue("Date", "dd/MM/yyyy"),
        DisplayValue("Date", "MM/dd/yyyy"),
        DisplayValue("ISO 8601", "yyyy-MM-ddTHH:mm:ss"),
        DisplayValue("US Datetime", "MM/dd/yyyy hh:mm ap"),
        DisplayValue("European Datetime", "dd.MM.yyyy HH:mm:ss"),
        DisplayValue("Datetime", "dd-MM-yyyy hh:mm:ss"),
        DisplayValue("Datetime", "MM-dd-yyyy hh:mm:ss"),
        DisplayValue("Datetime", "dd/MM/yyyy hh:mm:ss"),
        DisplayValue("Datetime", "MM/dd/yyyy hh:mm:ss"),
        DisplayValue("Date", "yyyyMMdd"),
        DisplayValue("Date", "yyyyddMM"),
        DisplayValue("Date", "ddMMyyyy"),
        DisplayValue("Date", "MMddyyyy"),
        DisplayValue("Time", "HH:mm:ss.zzz"),
    };
    buildOrShowComboRow(_dateFieldsWidget, "Date Format", PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT, options);
}

void PreferenceDialog::showQuoteFields() {
    buildOrShowCheckboxRow(_quoteFieldsWidget, "Strip Quotes When Loading Data", PREF_CAT_DATA_PROCESS, PREF_FIELD_STRIP_QUOTES);
}

// all display fields
void PreferenceDialog::showDisplayFields() {
    buildOrShowCheckboxRow(_displayFieldsWidget, "Show quotes in strings", PREF_CAT_DISPLAY, PREF_FIELD_SHOW_QUOTES);
}

// one panel holding a family combo + size combo per font preference
void PreferenceDialog::showFontFields() {
    if (_fontFieldsWidget == nullptr) {
        QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(_ui->propertyFrame->layout());
        if (layout == nullptr) return;

        QGridLayout* grid = new QGridLayout();
        grid->setContentsMargins(0, 0, 0, 4);
        grid->setColumnStretch(3, 1);  // keep widgets next to labels instead of expanding across the row

        int gridRow = 0;
        for (const FontRow& row : FONT_ROWS) {
            const UserPreferencePtr familyPref = _preferenceList->preference(PREF_CAT_DISPLAY, row.familyField);
            const UserPreferencePtr sizePref = _preferenceList->preference(PREF_CAT_DISPLAY, row.sizeField);
            if (familyPref == nullptr || sizePref == nullptr) continue;

            QFontComboBox* combo = new QFontComboBox();
            combo->setObjectName(QString::fromUtf8(row.familyField));
            combo->setMinimumHeight(COMBO_MIN_HEIGHT);
            if (row.fixedWidth) combo->setFontFilters(QFontComboBox::MonospacedFonts);
            combo->setCurrentFont(QFont(QString::fromStdString(familyPref->value())));

            QComboBox* sizeCombo = new QComboBox();
            sizeCombo->setObjectName(QString::fromUtf8(row.sizeField));
            sizeCombo->setMinimumHeight(COMBO_MIN_HEIGHT);
            for (int size = FONT_SIZE_MIN; size <= FONT_SIZE_MAX; ++size) {
                sizeCombo->addItem(QString::number(size), size);
            }
            // a saved size outside the offered range selects the nearest offered size
            const int savedSize = std::clamp(sizePref->valueAsInt(), FONT_SIZE_MIN, FONT_SIZE_MAX);
            sizeCombo->setCurrentIndex(sizeCombo->findData(savedSize));

            grid->addWidget(new QLabel(QString::fromUtf8(row.label)), gridRow, 0);
            grid->addWidget(combo, gridRow, 1);
            grid->addWidget(sizeCombo, gridRow, 2);
            gridRow++;
        }

        _fontFieldsWidget = new QWidget();
        _fontFieldsWidget->setAccessibleIdentifier("fonts");
        _fontFieldsWidget->setLayout(grid);
        layout->insertWidget(layout->count() - 1, _fontFieldsWidget);  // before the trailing stretch
    }
    showPreferenceWidget(_fontFieldsWidget);
}

// one panel holding a colour swatch button per column type colour preference
void PreferenceDialog::showColourFields() {
    if (_colourFieldsWidget == nullptr) {
        QVBoxLayout* layout = qobject_cast<QVBoxLayout*>(_ui->propertyFrame->layout());
        if (layout == nullptr) return;

        QGridLayout* grid = new QGridLayout();
        grid->setContentsMargins(0, 0, 0, 4);
        grid->setColumnStretch(2, 1);  // keep buttons next to labels instead of expanding across the row

        int gridRow = 0;
        for (const ColourRow& row : COLOUR_ROWS) {
            const UserPreferencePtr pref = _preferenceList->preference(PREF_CAT_DISPLAY, row.field);
            if (pref == nullptr) continue;

            QPushButton* button = new QPushButton();
            button->setObjectName(QString::fromUtf8(row.field));
            button->setMinimumHeight(COMBO_MIN_HEIGHT);
            button->setAutoDefault(false);  // Enter must not pick a colour (see saveButton in ctor)
            setButtonColour(button, QColor(QString::fromStdString(pref->value())));
            connect(button, &QPushButton::clicked, this, [this, button, label = QString::fromUtf8(row.label)]() {
                const QColor chosen = QColorDialog::getColor(QColor(button->property(COLOUR_PROPERTY).toString()), this, label + " colour");
                if (chosen.isValid()) setButtonColour(button, chosen);  // invalid == user cancelled
            });

            grid->addWidget(new QLabel(QString::fromUtf8(row.label)), gridRow, 0);
            grid->addWidget(button, gridRow, 1);
            gridRow++;
        }

        _colourFieldsWidget = new QWidget();
        _colourFieldsWidget->setAccessibleIdentifier("colours");
        _colourFieldsWidget->setLayout(grid);
        layout->insertWidget(layout->count() - 1, _colourFieldsWidget);  // before the trailing stretch
    }
    showPreferenceWidget(_colourFieldsWidget);
}

void PreferenceDialog::showPreferenceWidget(QWidget* widget) {
    assert(widget != nullptr && "preference fields widget is null - should always exist");

    QString id = widget->accessibleIdentifier();
    for (QObject* sibling : widget->parentWidget()->children()) {
        QWidget* siblingWidget = qobject_cast<QWidget*>(sibling);
        if (siblingWidget == nullptr) continue;
        if (id == siblingWidget->accessibleIdentifier()) {
            siblingWidget->show();
        } else
            siblingWidget->hide();
    }
}

PreferenceDialog::DisplayValue::DisplayValue(const QString& descriptor, const QString& value, bool custom)
    : descriptor(descriptor), value(value), isCustom(custom) {
}

QString PreferenceDialog::DisplayValue::toString() const {
    return descriptor + " (" + value + ")";
}

UserPreferenceListPtr PreferenceDialog::preferences() const {
    return _preferenceList;
}

const std::vector<UserPreferencePtr>& PreferenceDialog::updatedPreferences() const {
    return _updatedPreferences;
}

}  // namespace dtp
