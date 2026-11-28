#pragma once

#include "App/Config.h"
#include <map>

struct ApplicationParams {
	EAppMode Mode = EAppMode::TUI;
	std::string Command;
	// Argument, Value
	std::map<std::string, std::string> CLIArgs;
};

struct ApplicationContext {
	const class DatabaseManager& DBManager;
};
