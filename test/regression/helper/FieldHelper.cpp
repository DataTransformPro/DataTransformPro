#include "FieldHelper.h"

#include <QApplication>
#include <qeventloop.h>
#include <qtestkeyboard.h>

std::string asString(QLabel* w) {
    return w->text().toStdString();
}

int asInt(QLabel* w) {
    return w->text().toInt();
}

double asDouble(QLabel* w) {
    return w->text().toDouble();
}

// loop and wait for events if necessary
// a hack, but it works
// after some time this will return and the tests may fail for a legitimate reason
bool waitForEvents(QLabel* w, const std::string& expectedValue) {
    short count = 5;
    while (count-- > 0 && w->text() != expectedValue) {
        QApplication::processEvents(QEventLoop::AllEvents, 50);
    }
    if (w->text() != expectedValue) return false;
    return true;
}

void setTextKeyPress(QLineEdit* w, const char* text, Qt::Key key) {
    w->setText(QString::fromUtf8(text));
    QTest::keyClick(w, key);
    QApplication::processEvents();
}