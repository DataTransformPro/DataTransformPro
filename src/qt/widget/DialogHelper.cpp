#include "DialogHelper.h"

#include <algorithm>

#include <QLayout>

namespace dtp {

namespace dialog {

void applyButtonFrameLayout(const QWidget* dialog, const QFrame* buttonFrame, std::initializer_list<QPushButton*> buttons) {
    if (dialog != nullptr && dialog->layout() != nullptr) {
        const QMargins margins = dialog->layout()->contentsMargins();
        dialog->layout()->setContentsMargins(DIALOG_EDGE_MARGIN, margins.top(), DIALOG_EDGE_MARGIN, DIALOG_EDGE_MARGIN);
    }
    if (buttonFrame != nullptr && buttonFrame->layout() != nullptr) {
        buttonFrame->layout()->setSpacing(BUTTON_SPACING);
    }

    int width = BUTTON_MIN_WIDTH;
    for (const QPushButton* button : buttons) {
        if (button != nullptr) {
            width = std::max(width, button->sizeHint().width());
        }
    }
    for (QPushButton* button : buttons) {
        if (button != nullptr) {
            button->setFixedWidth(width);
        }
    }
}

}  // namespace dialog

}  // namespace dtp
