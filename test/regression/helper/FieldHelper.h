#ifndef FIELDHELPER_H
#define FIELDHELPER_H
#include <QLabel>
#include <QLineEdit>

std::string asString(QLabel* w);

int asInt(QLabel* w);

double asDouble(QLabel* w);

void setTextKeyPress(QLineEdit* w, const char* text, Qt::Key key);

// loop and wait for events if necessary
bool waitForEvents(QLabel* w, const ::std::string& expectedValue);

#endif