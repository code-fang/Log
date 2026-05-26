#pragma once

#include "logger.hpp"

namespace bitlog {

Logger::ptr getLogger(const std::string &name) {
    return bitlog::LoggerManager::getInstance().getLogger(name);
}

Logger::ptr rootLogger(const std::string &name) {
    return bitlog::LoggerManager::getInstance().rootLogger();
}

#define debug(fmt, ...) debug(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define info(fmt, ...) info(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define warn(fmt, ...) warn(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define error(fmt, ...) error(__FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define fatal(fmt, ...) fatal(__FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define DEBUG(fmt, ...) bitlog::rootLogger()->debug(fmt, ##__VA_ARGS__)
#define INFO(fmt, ...) bitlog::rootLogger()->info(fmt, ##__VA_ARGS__)
#define WARN(fmt, ...) bitlog::rootLogger()->warn(fmt, ##__VA_ARGS__)
#define ERROR(fmt, ...) bitlog::rootLogger()->error(fmt, ##__VA_ARGS__)
#define FATAL(fmt, ...) bitlog::rootLogger()->fatal(fmt, ##__VA_ARGS__)

} // namespace bitlog