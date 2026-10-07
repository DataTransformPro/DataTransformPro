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

 void showWarningDialog(const std::string& title, const std::string& message, const std::shared_ptr<spdlog::logger>& logger) {
    if (logger) {
        logger->warn("{}", message);
    }
    QMessageBox::warning(nullptr, QString::fromUtf8("Warning - ") + QString::fromStdString(title), QString::fromStdString(message));
}

void showErrorDialog(const std::exception& ex, const std::string& title, const std::string& message, const std::shared_ptr<spdlog::logger>& logger) {
    logAndShow("Exception caught " + title + ": " + ex.what() + ", Further details: " + message, title,
               std::string(ex.what()) + " " + message, logger);
}

void showUnexpectedErrorDialog(const std::string& title, const std::string& message, const std::shared_ptr<spdlog::logger>& logger) {
    logAndShow("Unknown exception caught " + title + ". Further details: " + message, title, message, logger);
}

}  // namespace dtp
