#pragma once

#include <string>
#include "Core/System/Database/Types.h"
#include "Core/System/Connection/Types.h"

struct SNewConnectionDraft {
	EConnectionType Type = EConnectionType::Local;
	EDatabaseType LocalDatabaseType = EDatabaseType::SQLite;
	std::string LocalPath;
	std::string RemoteUrl;
	int RemotePort = 0;
	std::string User;
	std::string Password;
};
