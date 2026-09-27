#include "ErrorDialog.h"

#include <QMessageBox>
#include <iostream>

namespace dtp {

namespace {
void logAndShow(const std::string& logMessage, const std::string& titleDetail, const std::string& dialogText, const std::shared_ptr<spdlog::logger>& logger) {
    if (logger) {
        logger->error("{}", logMessage);
    } else {
        std::cerr << "No logger passed! " << logMessage << std::endl;
    }

    QMessageBox::critical(nullptr, QString::fromUtf8("Error - ") + QString::fromStdString(titleDetail), QString::fromStdString(dialogText));
}
}  // namespace

void showErrorDialog(const std::exception& ex, const std::string& titleDetail, const std::string& errorMessage, const std::shared_ptr<spdlog::logger>& logger) {
    logAndShow("Exception caught " + titleDetail + ": " + ex.what() + ", Further details: " + errorMessage, titleDetail,
               std::string(ex.what()) + " " + errorMessage, logger);
}

void showUnexpectedErrorDialog(const std::string& titleDetail, const std::string& errorMessage, const std::shared_ptr<spdlog::logger>& logger) {
    logAndShow("Unknown exception caught " + titleDetail + ". Further details: " + errorMessage, titleDetail, errorMessage, logger);
}

}  // namespace dtp
