#ifndef LOGGER_H_
#define LOGGER_H_

#include <string>

namespace vasyoogle::logging {

class Logger {
public:
    Logger();
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void Info(const std::string& message) const;
    void Warning(const std::string& message) const;
    void Error(const std::string& message) const;
};

}  // namespace vasyoogle::logging

#endif  // LOGGER_H_
