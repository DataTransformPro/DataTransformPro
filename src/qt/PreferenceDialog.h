#ifndef DTP_PREFERENCEDIALOG_H
#define DTP_PREFERENCEDIALOG_H

#include <QDialog>
#include <QTreeWidget>

#include "model/UserPreferenceList.h"

#include <vector>

QT_BEGIN_NAMESPACE

namespace Ui {
class PreferenceDialog;
}

QT_END_NAMESPACE

namespace dtp {

class PreferenceDialog : public QDialog {
    Q_OBJECT
    UserPreferenceListPtr _preferenceList;
    Ui::PreferenceDialog* _ui;
    // the field panels are each built once, then shown/hidden on tree selection
    QWidget* _delimiterFieldsWidget = nullptr;
    QWidget* _dateFieldsWidget = nullptr;
    QWidget* _quoteFieldsWidget = nullptr;
    QWidget* _displayFieldsWidget = nullptr;
    QWidget* _fontFieldsWidget = nullptr;
    QWidget* _colourFieldsWidget = nullptr;
    std::vector<UserPreferencePtr> _updatedPreferences;

   public:
    struct DisplayValue {
        QString descriptor;
        QString value;
        bool isCustom = false;

        DisplayValue() = default;

        DisplayValue(const QString& descriptor, const QString& value, bool custom = false);
        ~DisplayValue() = default;

        QString toString() const;
    };

    explicit PreferenceDialog(const UserPreferenceListPtr& prefs, QWidget* parent = nullptr);
    ~PreferenceDialog() override;

    UserPreferenceListPtr preferences() const;

    const std::vector<UserPreferencePtr>& updatedPreferences() const;

   public slots:
    void preferenceSelected();
    void accept() override;

   private:
    void showDelimiterFields();
    void showDateFields();
    void showQuoteFields();
    void showDisplayFields();
    void showFontFields();
    void showColourFields();

    // shared row builders: each show*Fields() method just supplies its own option
    // data, so any structural change (row layout, custom-value handling, etc) is
    // made once here instead of in every show*Fields() method.
    QWidget* buildOrShowComboRow(QWidget*& cachedWidget, const QString& label, const std::string& category, const std::string& field,
                                 const std::vector<DisplayValue>& options);
    QWidget* buildOrShowCheckboxRow(QWidget*& cachedWidget, const QString& label, const std::string& category, const std::string& field);

    static void showPreferenceWidget(QWidget* widget);

    void commitComboPreference(const QWidget* fieldsWidget, const std::string& category, const std::string& field);
    void commitCheckboxPreference(const QWidget* fieldsWidget, const std::string& category, const std::string& field);
    void commitFontPreference(const QWidget* fieldsWidget, const std::string& familyField, const std::string& sizeField);
    void commitColourPreference(const QWidget* fieldsWidget, const std::string& field);
};

// Enable serialize to QVariant

}  // namespace dtp

Q_DECLARE_METATYPE(dtp::PreferenceDialog::DisplayValue)

#endif
