#pragma once

#include <map>
#include <string>

enum class EAppMode {
	CLI = 0,
	TUI
};


struct SApplicationParams {
	EAppMode Mode = EAppMode::TUI;
	std::string Command;
	// Argument, Value
	std::map<std::string, std::string> CLIArgs;
};

struct SApplicationContext {
	class CApplication& Application;
	class CWorkspaceViewModel& WorkspaceViewModel;
	class CSavingComponentViewModel& SavingComponentViewModel;
};
