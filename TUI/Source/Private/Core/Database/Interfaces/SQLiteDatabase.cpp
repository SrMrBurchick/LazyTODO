#include "Core/Database/Interfaces/SQLiteDatabase.h"
#include "Core/System/Logger.h"
#include "SQLQueries.hpp"

bool SQLiteDatabase::Connect(const DatabaseConnectionParams& Params)
{
	if (sqlite3_open(Params.Path.c_str(), &Connection) != SQLITE_OK) {
		LOG_CRITICAL("Faield to open SQLITE database. Reason: %s", sqlite3_errmsg(Connection));
		return false;
	}

	return true;
}

void SQLiteDatabase::Disconnect()
{
	if (!Connection) {
		if (sqlite3_close(Connection) != SQLITE_OK) {
			LOG_CRITICAL("Failed to close sqlite connection. Reason: %s", sqlite3_errmsg(Connection));
		}
	}
}

SQLiteDatabase::~SQLiteDatabase()
{
	Disconnect();
}


std::vector<Project> SQLiteDatabase::GetProjects()
{
    auto Callback = [](void* Context, int ColumnCount, char** Values, char** ColumnNames) -> int
    {
        // auto* Projects = static_cast<std::vector<Project>*>(Context);

        // Project Item{};

        for (int i = 0; i < ColumnCount; ++i)
        {
            const std::string_view Column = ColumnNames[i];
            const char* Value = Values[i];

            if (!Value) {
                continue;
			}

			LOG_INFO("TOBI: Pizda: %s: %s", Column.data(), Value);

            // if (Column == "id")
            //     Item.Id = std::stoi(Value);
            // else if (Column == "title")
            //     Item.Title = Value;
            // else if (Column == "description")
            //     Item.Description = Value;
        }

        // Projects->push_back(std::move(Item));

        return 0;
    };

    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetProjects.data();
	if (sqlite3_exec(Connection, Query, Callback, nullptr, &ErrorMessage) != SQLITE_OK ) {
		LOG_WARNING("Failed to execute querie: %s", ErrorMessage);
	}

	return {};
}

std::vector<Task> SQLiteDatabase::GetStandaloneTasks()
{
	return {};
}

