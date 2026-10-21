#include "ApplicationHelper.h"

#include <QLoggingCategory>

namespace dtp {

static char* argv[] = {const_cast<char*>("test_app"), nullptr};
static int argc = 1;

std::shared_ptr<QApplication> createTestApplicationShared() {
#ifdef DTP_WINDOWS
    // Qt's Windows platform plugin doesn't unregister its theme-observer window class when a QApplication
    // is destroyed, so each later instance warns "Class already exists" - harmless, silence it
    QLoggingCategory::setFilterRules(QStringLiteral("qt.qpa.windowclass.warning=false"));
#endif
    return std::make_shared<QApplication>(argc, argv);
}

}  // namespace dtp
