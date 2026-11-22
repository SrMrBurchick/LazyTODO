#pragma once
#include <string>

enum class EAppMode {
	CLI = 0,
	TUI
};

class Config {
public:
	static void Open(const char* Path);

private:
	Config();
	static Config* GetInstance();
	
private:
	std::string Path = DEFAULT_CONFIG;
	static Config* Instance;
};
