#pragma once
#include <cstdio>
#include <ctime>
#include <format>
#include <cstdlib>
#include <string>
#include <utility>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <vector>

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
				std::ofstream LogFile(std::filesystem::path(std::u8string(Instance->LogFilePath.begin(), Instance->LogFilePath.end())), std::fstream::in | std::fstream::out | std::fstream::app);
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
    const int length = std::snprintf(nullptr, 0, pattern, values...);
    if (length < 0) return {};
    std::vector<char> buffer(static_cast<std::size_t>(length) + 1);
    std::snprintf(buffer.data(), buffer.size(), pattern, values...);
    return std::string(buffer.data(), static_cast<std::size_t>(length));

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

#ifdef _WIN32
    const bool HasTime = localtime_s(&dateTime, &now) == 0;
#else
    const bool HasTime = localtime_r(&now, &dateTime) != nullptr;
#endif
    if (HasTime) {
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
