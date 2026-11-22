#pragma once
#include <string>
#include <map>
#include "Core/Database/DatabaseManager.h"

enum class EAppMode {
	CLI = 0,
	TUI
};

class Config {
public:
	~Config();

	static void Init();
	static bool Open(const char* Path);
	static void Close();
	static void Save();

	static std::map<EDatabaseType, DatabaseConnectionParams>& GetConfiguredDatabases();
	static void AddNewConnection(EDatabaseType Type, DatabaseConnectionParams Params);
	static bool IsInitialized() { return GetInstance()->bInitialized; }

private:
	Config();
	static Config* GetInstance();
	bool Parse(const char* Path);
	
private:
	std::string Path = DEFAULT_CONFIG;

	/** Key - Database type, Value - database path */
	std::map<EDatabaseType, DatabaseConnectionParams> Databases;

	bool bInitialized = false;

private:
	static Config* Instance;
};
