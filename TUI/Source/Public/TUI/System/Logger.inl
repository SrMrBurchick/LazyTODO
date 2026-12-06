#pragma once
#include <cstdio>
#include <ctime>
#include <format>
#include <cstdlib>
#include <string>
#include <utility>
#include <fstream>
#include <iostream>

template <typename... Args>
void Logger::log(const ELogLevel Level, const char* format, Args&&... args)
{
    std::string LogMessage = formatLogMessage(Level, format, std::forward<Args>(args)...);
    if (LogMessage.empty()) {
        return;
    }


	if (auto Instance = GetInstance()) {
		if (Instance->LogType == ELogType::File) {
			if (!Instance->LogFilePath.empty()) {
				std::ofstream LogFile(Instance->LogFilePath.c_str(), std::fstream::in | std::fstream::out | std::fstream::app);
				LogFile << LogMessage << std::endl;
				LogFile.close();
				return;
			}
		}
	}

	std::cout << LogMessage << std::endl;
}

template <typename... T>
std::string printf_format(const char* pattern, T&&... values)
{
    char* buffer = nullptr;

    const int length = ::asprintf(
        &buffer,
        pattern,
        std::forward<T>(values)...
    );

    if (length < 0) {
        return {};
    }

    std::string result(buffer, static_cast<size_t>(length));
    std::free(buffer);

    return result;
}

// Format log message with timestamp and variadic parameters
template <typename... Args>
std::string Logger::formatLogMessage(const ELogLevel Level, const char* format, Args&&... args)
{
    std::string LogMessage;

    if (auto LevelString = LogLevelToString(Level)) {
        LogMessage += std::format("[{}]", LevelString);
    } else {
        return LogMessage;
    }

    std::time_t now = std::time(nullptr);
    std::tm dateTime{};

    if (localtime_r(&now, &dateTime)) {
        char timestamp[32];

        if (std::strftime(
            timestamp,
            sizeof(timestamp),
            "%Y-%m-%d %H:%M:%S",
            &dateTime
        ) != 0) {
            LogMessage += std::format(" [{}]", timestamp);
        }
    }

    LogMessage += std::format("{}", printf_format(format, std::forward<Args>(args)...));

    return LogMessage;
}
