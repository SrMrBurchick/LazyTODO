#pragma once

#include <string>
#include <atomic>

#ifndef __FILE_NAME__
#define __FILE_NAME__ __FILE__
#endif

enum ELogLevel {
    INFO = 0,
    WARNING,
    CRITICAL
};

enum ELogType {
	Console = 0,
	File
};

#define LOG_INFO(format, ...) Logger::log(ELogLevel::INFO, "[%s:%s:%d] " format, __FILE_NAME__, __FUNCTION__, __LINE__, ##__VA_ARGS__);
#define LOG_WARNING(format, ...) Logger::log(ELogLevel::WARNING, "[%s:%s:%d] " format, __FILE_NAME__, __FUNCTION__, __LINE__, ##__VA_ARGS__);
#define LOG_CRITICAL(format, ...) Logger::log(ELogLevel::CRITICAL, "[%s:%s:%d] " format, __FILE_NAME__, __FUNCTION__, __LINE__, ##__VA_ARGS__);

class Logger {
public:
    template <typename... Args>
    static void log(const ELogLevel Level, const char* format, Args&&... args);

    // Format log message with timestamp and variadic parameters
    template <typename... Args>
    static std::string formatLogMessage(const ELogLevel Level, const char* format, Args&&... args);

	static void SetLogType(ELogType Type, const char* Path = nullptr);
	static void Close();

private:
    static const char* LogLevelToString(const ELogLevel Level);
	static Logger* GetInstance();

private:
    Logger();
    ~Logger();

private:
	static Logger* LoggerInst;

private:
	std::atomic<ELogType> LogType = ELogType::Console;
	std::string LogFilePath;
};

#include "Logger.inl"
