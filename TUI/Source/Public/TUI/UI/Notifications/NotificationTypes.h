#pragma once

#include <string>

enum class ENotificationType {
	Info,
	Success,
	Warning,
	Error
};

struct SNotification {
	ENotificationType Type = ENotificationType::Info;
	std::string Title;
	std::string Message;
};
