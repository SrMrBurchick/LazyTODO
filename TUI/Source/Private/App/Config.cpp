#include "App/Config.h"
#include "nlohmann/json.hpp"
#include <fstream>
#include "Core/System/Logger.h"

using nlohmann::json;
const char* DATABASES_FIELD = "Databases";
const char* DATABASE_TYPE_FIELD = "Type";
const char* DATABASE_PARAMS_FIELD = "Params";
const char* DATABASE_PARAMS_PATH_FIELD = "Path";

Config* Config::Instance = nullptr;

Config::Config()
{
	
}

Config::~Config()
{
	
}

void Config::Init()
{
	if (auto Instance = GetInstance()) {
		Instance->bInitialized = Instance->Open(Instance->Path.c_str());
	}
}

void Config::Close()
{
	if (Instance) {
		delete Instance;
	}
}

Config* Config::GetInstance()
{
	if (!Instance) {
		Instance = new Config();
	}

	return Instance;
}

bool Config::Open(const char* Path)
{
	if (!Path) {
		return false;
	}

	return GetInstance()->Parse(Path);
}


void Config::AddNewConnection(EDatabaseType Type, DatabaseConnectionParams Params)
{
	GetInstance()->Databases.insert(std::make_pair(Type, Params));
}

std::map<EDatabaseType, DatabaseConnectionParams>& Config::GetConfiguredDatabases()
{
	return GetInstance()->Databases;
}

bool Config::Parse(const char* InPath)
{
	std::ifstream f(InPath);
	if (!f.is_open()) {
		return false;
	}
	json Content = json::parse(f);
	if (Content.is_null()) {
		return false;
	}

	Path = InPath;

	if (Content[DATABASES_FIELD].is_array()) {
		for (const auto& Elem : Content[DATABASES_FIELD]) {
			EDatabaseType Type = Elem[DATABASE_TYPE_FIELD].get<EDatabaseType>();
			DatabaseConnectionParams Params;
			if (!Elem.contains(DATABASE_PARAMS_FIELD)) {
				continue;
			}
			const auto& JsonParams = Elem[DATABASE_PARAMS_FIELD];
			if (JsonParams.contains(DATABASE_PARAMS_PATH_FIELD)) {
				Params.Path = JsonParams[DATABASE_PARAMS_PATH_FIELD].get<std::string>();
			}

			Databases.insert(std::make_pair(Type, Params));
		}
	}

	return true;
}

void Config::Save()
{
	json NewConfig = json::object();
	NewConfig[DATABASES_FIELD] = json::array();
	for (auto Connection : GetInstance()->Databases) {
		json NewElement = json::object();
		NewElement[DATABASE_TYPE_FIELD] = Connection.first;
		NewElement[DATABASE_PARAMS_FIELD] = json::object();
		NewElement[DATABASE_PARAMS_FIELD][DATABASE_PARAMS_PATH_FIELD] = Connection.second.Path;
		NewConfig[DATABASES_FIELD].push_back(NewElement);
	}

	std::ofstream f(GetInstance()->Path);
	f << std::setw(4) << NewConfig << std::endl;
}
