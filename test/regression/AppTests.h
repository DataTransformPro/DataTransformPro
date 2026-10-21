#ifndef APPTESTS_H
#define APPTESTS_H

#include <QApplication>
#include <memory>

int runAppTests(const std::shared_ptr<QApplication>& app, int status, int argc, char* argv[]);

#endif