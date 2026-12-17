#include "Logger.h"
#include "Timestamp.h"

#include <iostream>

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::setLogLevel(LogLevel level) {
    logLevel_ = level;
}

void Logger::log(LogLevel level, std::string msg) {
    switch (level)
    {
    case LogLevel::DEBUG:
        std::cout << "[DEBUG]";
        break;
    case INFO:
        std::cout << "[INFO]";
        break;
    case ERROR:
        std::cout << "[ERROR]";
        break;
    case FATAL:
        std::cout << "[FATAL]";
        break;
    }
    std::cout << Timestamp::now().toString() << " : " << msg << std::endl;
}

void Logger::log(std::string msg) {
    log(logLevel_, msg);
}

