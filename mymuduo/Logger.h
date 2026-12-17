#pragma once

#include <string>

#include "noncopyable.h"

#define LOG_DEBUG(format, ...) \
    do { \
        Logger& logger = Logger::instance(); \
        logger.setLogLevel(INFO); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, format, ##__VA_ARGS__); \
        logger.log(DEBUG, buf); \
    } while (0)
#define LOG_INFO(format, ...) \
    do { \
        Logger& logger = Logger::instance(); \
        logger.setLogLevel(INFO); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, format, ##__VA_ARGS__); \
        logger.log(INFO, buf); \
    } while (0)
#define LOG_ERROR(format, ...) \
    do { \
        Logger& logger = Logger::instance(); \
        logger.setLogLevel(INFO); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, format, ##__VA_ARGS__); \
        logger.log(ERROR, buf); \
    } while (0)
#define LOG_FATAL(format, ...) \
    do { \
        Logger& logger = Logger::instance(); \
        logger.setLogLevel(INFO); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, format, ##__VA_ARGS__); \
        logger.log(FATAL, buf); \
        exit(1); \
    } while (0)

enum LogLevel {
    DEBUG,
    INFO,
    ERROR,
    FATAL
};

class Logger : noncopyable {
public:
    static Logger& instance();

    void setLogLevel(LogLevel level);

    void log(LogLevel level, std::string msg);
    void log(std::string msg);

private:

    LogLevel logLevel_;

};
