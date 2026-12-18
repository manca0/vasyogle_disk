#include "logger.h"

#include <syslog.h>

namespace vasyoogle::logging {

Logger::Logger() {
    ::openlog("vasyoogle-disk", LOG_PID | LOG_NDELAY, LOG_USER);
}

Logger::~Logger() {
    ::closelog();
}

void Logger::Info(const std::string& message) const {
    ::syslog(LOG_INFO, "%s", message.c_str());
}

void Logger::Warning(const std::string& message) const {
    ::syslog(LOG_WARNING, "%s", message.c_str());
}

void Logger::Error(const std::string& message) const {
    ::syslog(LOG_ERR, "%s", message.c_str());
}

}  // namespace vasyoogle::logging
