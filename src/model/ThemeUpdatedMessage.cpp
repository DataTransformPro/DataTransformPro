#include "ThemeUpdatedMessage.h"

#include "Theme.h"

ThemeUpdatedMessage::ThemeUpdatedMessage(const ThemePtr& theme) : _theme(theme) {
    setId(THEME_UPDATED_MESSAGE);
}

const ThemePtr& ThemeUpdatedMessage::theme() const {
    return _theme;
}
