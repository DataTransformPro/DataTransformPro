#ifndef DTP_DIALOGHELPER_H
#define DTP_DIALOGHELPER_H

#include <QDialog>
#include <QFrame>
#include <QPushButton>
#include <initializer_list>

namespace dtp {

namespace dialog {

// gap between the bottom button frame and the dialog's left, right and bottom edges
constexpr int DIALOG_EDGE_MARGIN = 5;
// gap between neighbouring buttons in the button frame
constexpr int BUTTON_SPACING = 5;
// buttons are never narrower than this, even if their text is short
constexpr int BUTTON_MIN_WIDTH = 60;

// apply the standard bottom-button-frame layout: the dialog's top-level layout gets
// DIALOG_EDGE_MARGIN on the left/right/bottom (top margin untouched), the frame's layout gets
// BUTTON_SPACING between items, and every button gets the same fixed width - the widest
// button's natural width, but at least BUTTON_MIN_WIDTH - so no button text is clipped
void applyButtonFrameLayout(const QWidget* dialog, const QFrame* buttonFrame, std::initializer_list<QPushButton*> buttons);

// modal Yes/No question: replace the existing mapping of outputField? true if the user selects Yes
bool askReplaceMapping(QWidget* parent, const QString& outputField);
}  // namespace dialog

}  // namespace dtp

#endif
