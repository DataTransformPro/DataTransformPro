#include "ApplicationHelper.h"

static char* argv[] = {const_cast<char*>("test_app"), nullptr};
static int argc = 1;

std::shared_ptr<QApplication> createTestApplicationShared() {
    return std::make_shared<QApplication>(argc, argv);
}