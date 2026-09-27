#ifndef APPLICATIONHELPER_H
#define APPLICATIONHELPER_H
#include <QApplication>

namespace dtp {

std::shared_ptr<QApplication> createTestApplicationShared();

}  // namespace dtp

#endif
