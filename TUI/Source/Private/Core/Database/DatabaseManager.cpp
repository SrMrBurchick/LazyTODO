#include "Core/Database/DatabaseManager.h"
#include "Core/Database/Interfaces/SQLiteDatabase.h"
#include "Core/System/Logger.h"
#include <iostream>
#include <cstring>
#include <fstream>

DatabaseManager::~DatabaseManager() {
	Deinitialize();
}

void DatabaseManager::Initialize()
{
	
}

void DatabaseManager::Deinitialize()
{
	for (auto& Item : Connections) {
		Item.second->Disconnect();
		delete Item.second;
	}

	Connections.clear();
}

IDatabase* DatabaseManager::CreateNewConnection(EDatabaseType Type, const char* Path)
{
	if (FILE* File = fopen(Path, "r")) {
		fclose(File);
		IDatabase* Database = nullptr;
		DatabaseConnectionParams Params = {
			.Path = Path
		};
		switch(Type) {
		case EDatabaseType::SQLite:
			Database = new SQLiteDatabase();
			break;
		default:
			LOG_WARNING("Unknown database type %d", Type);
		}

		if (!Database) {
			LOG_WARNING("Failed to create database!");
			return nullptr;
		}


		if (!Database->Connect(Params)) {
			LOG_WARNING("Failed to connect database!");
		} else {
			if (Connections.find(Type) != Connections.end()) {
				LOG_WARNING("TODO: Not supported multiple databasese per one usage!!");
				delete Database;
				return nullptr;
			}

			Connections.insert(std::make_pair(Type, Database));
			return Database;
		}
		
	} else {
		LOG_WARNING("File %s, not found!", Path);
	}

	return nullptr;
}

void DatabaseManager::CloseConnection(EDatabaseType Type)
{
	
}

const IDatabase* DatabaseManager::GetConnection(EDatabaseType Type) const
{
	auto Elem = Connections.find(Type);
	if (Elem != Connections.end()) {
		return Elem->second;
	}

	return nullptr;
}
