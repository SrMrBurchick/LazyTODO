#pragma once

#include <string>
#include "Core/System/Database/Types.h"

enum class ENewConnectionType {
	Local,
	Remote
};

struct SNewConnectionDraft {
	ENewConnectionType Type = ENewConnectionType::Local;
	EDatabaseType LocalDatabaseType = EDatabaseType::SQLite;
	std::string LocalPath;
	std::string RemoteUrl;
	int RemotePort = 0;
	std::string User;
	std::string Password;
};
