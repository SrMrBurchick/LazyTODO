#include "Core/System/Logger.h"

Logger* Logger::LoggerInst = nullptr;

Logger::Logger()
{
}

Logger::~Logger()
{
}

void Logger::SetLogType(ELogType Type, const char* Path)
{
	if (auto Instance = GetInstance()) {
		Instance->LogType = Type;
		Instance->LogType.notify_all();

		if (Path) {
			Instance->LogFilePath = Path;
		}
	}
}

void Logger::Close()
{
	if (LoggerInst) {
		delete LoggerInst;
		LoggerInst = nullptr;
	}
}

const char *Logger::LogLevelToString(const ELogLevel Level) {
	switch (Level) {
	case ELogLevel::INFO:
		return "INFO";
	case ELogLevel::WARNING:
		return "WARNING";
	case ELogLevel::CRITICAL:
		return "CRITICAL";
	default:
		break;
	}
	return nullptr;
}

Logger *Logger::GetInstance()
{
	if (!LoggerInst) {
		LoggerInst = new Logger();
	}
	
	return LoggerInst;
}
