#ifndef DTP_ERRORDIALOG_H
#define DTP_ERRORDIALOG_H
#include "spdlog/logger.h"

#include <exception>
#include <string>

void showErrorDialog(const std::exception& ex, const std::string& titleDetail, const std::string& errorMessage, const std::shared_ptr<spdlog::logger>& logger);

void showUnexpectedErrorDialog(const std::string& titleDetail, const std::string& errorMessage, const std::shared_ptr<spdlog::logger>& logger);

#endif
