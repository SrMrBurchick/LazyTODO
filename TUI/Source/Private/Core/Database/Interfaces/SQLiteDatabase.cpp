#include "Core/Database/Interfaces/SQLiteDatabase.h"
#include "Core/System/Logger.h"
#include "SQLQueries.hpp"
#include "App/Base/SubTask.h"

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

int SQLiteDatabase::ParseProjects(void* Context, int ColumnCount, char** Values, char** ColumnNames)
{
	if (Context == nullptr) {
		LOG_WARNING("Failed to parse projects, invalid param");
		return -1;
	}

	auto* Projects = static_cast<std::vector<Project>*>(Context);

    Project Item{};

    for (int i = 0; i < ColumnCount; ++i)
	{
		const std::string_view Column = ColumnNames[i];
		const char* Value = Values[i];

		if (!Value) {
			continue;
		}

		if (Column == "id") {
			Item.Id = std::stoi(Value);
		} else if (Column == "title") {
			Item.Name = Value;
		} else if (Column == "description") {
			Item.Description = Value;
		}
	}

	Projects->push_back(std::move(Item));

    return 0;
}

Task SQLiteDatabase::ParseTask(sqlite3_stmt* Statement)
{
	if (Statement == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return {};
	}

    Task Item{};
	const int ColumnCount = sqlite3_column_count(Statement);

	for (int i = 0; i < ColumnCount; ++i) {
		const std::string_view Column = sqlite3_column_name(Statement, i);
        if (sqlite3_column_type(Statement, i) == SQLITE_NULL) {
            continue;
        }

		if (Column == "id") {
			Item.Id = sqlite3_column_int64(Statement, i);
		} else if (Column == "title") {
			Item.Name = reinterpret_cast<const char*>(sqlite3_column_text(Statement, i));
		} else if (Column == "description") {
			Item.Description = reinterpret_cast<const char*>(sqlite3_column_text(Statement, i));
		} else if (Column == "state") {
			Item.State = (EEntityState)sqlite3_column_int64(Statement, i);
		} else if (Column == "projectId") {
			Item.ProjectId = sqlite3_column_int64(Statement, i);
		}
	}

	return Item;
}

SubTask SQLiteDatabase::ParseSubTask(sqlite3_stmt* Statement)
{
	if (Statement == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return {};
	}

    SubTask Item{};
	const int ColumnCount = sqlite3_column_count(Statement);

	for (int i = 0; i < ColumnCount; ++i) {
		const std::string_view Column = sqlite3_column_name(Statement, i);
        if (sqlite3_column_type(Statement, i) == SQLITE_NULL) {
            continue;
        }

		if (Column == "id") {
			Item.Id = sqlite3_column_int64(Statement, i);
		} else if (Column == "title") {
			Item.Name = reinterpret_cast<const char*>(sqlite3_column_text(Statement, i));
		} else if (Column == "description") {
			Item.Description = reinterpret_cast<const char*>(sqlite3_column_text(Statement, i));
		} else if (Column == "state") {
			Item.State = (EEntityState)sqlite3_column_int64(Statement, i);
		} else if (Column == "projectId") {
			Item.ParentTaskId = sqlite3_column_int64(Statement, i);
		}
	}

	return Item;
}


int SQLiteDatabase::ParseTasks(void* Context, int ColumnCount, char** Values, char** ColumnNames)
{
	if (Context == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return -1;
	}

	auto* Tasks = static_cast<std::vector<Task>*>(Context);

    Task Item{};

    for (int i = 0; i < ColumnCount; ++i)
	{
		const std::string_view Column = ColumnNames[i];
		const char* Value = Values[i];

		if (!Value) {
			continue;
		}
	}

	Tasks->push_back(std::move(Item));

	return 0;
}

Project SQLiteDatabase::GetProject(int Id) const
{
	return {};
}

Task SQLiteDatabase::GetTask(int Id, int ProjectId) const
{
	return {};
}

SubTask SQLiteDatabase::GetSubTask(int Id, int ParentTaskId) const
{
	return {};
}

std::vector<Project> SQLiteDatabase::GetProjects() const
{
	std::vector<Project> Projects;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetProjects.data();
	if (sqlite3_exec(Connection, Query, &SQLiteDatabase::ParseProjects, &Projects, &ErrorMessage) != SQLITE_OK ) {
		LOG_WARNING("Failed to execute querie: %s", ErrorMessage);
		return {};
	}

	for (auto& Elem : Projects) {
		Elem.Tasks = GetTasks(Elem.Id);
	}

	return Projects;
}

std::vector<Task> SQLiteDatabase::GetStandaloneTasks() const
{
	std::vector<Task> Tasks;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetStandaloneTasks.data();

	if (sqlite3_exec(Connection, Query, &SQLiteDatabase::ParseTasks, &Tasks, &ErrorMessage) != SQLITE_OK ) {
		LOG_WARNING("Failed to execute querie: %s", ErrorMessage);
		return {};
	}

	for (auto& Elem : Tasks) {
		Elem.SubTasks = GetSubTasks(Elem.Id);
	}

	return Tasks;
}

std::vector<Task> SQLiteDatabase::GetTasks(int ProjectId) const
{
	std::vector<Task> Tasks;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetProjectTasks;
	sqlite3_stmt* Statement = nullptr;
	if (sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr)) {
		LOG_WARNING("Failed to create SQLITE request: %s", sqlite3_errmsg(Connection));
		return {};
	}

	if (sqlite3_bind_int64(Statement, sqlite3_bind_parameter_index(Statement, ":projectId"), ProjectId) != SQLITE_OK) {
		LOG_WARNING("Failed to create SQLITE request: %s", sqlite3_errmsg(Connection));
		sqlite3_finalize(Statement);
		return {};
	}

	int Result = SQLITE_ERROR;
	while ((Result = sqlite3_step(Statement)) == SQLITE_ROW) {
		Tasks.push_back(ParseTask(Statement));
	}

	sqlite3_finalize(Statement);

	if (Result != SQLITE_DONE) {
		LOG_WARNING("Failed to get tasks: %s", sqlite3_errmsg(Connection));
		return {};
	}

	for (auto& Elem : Tasks) {
		Elem.SubTasks = GetSubTasks(Elem.Id);
	}

	return Tasks;
}

std::vector<SubTask> SQLiteDatabase::GetSubTasks(int ParentTaskId) const
{
	std::vector<SubTask> SubTasks;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetSubtasks;
	sqlite3_stmt* Statement = nullptr;
	if (sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr)) {
		LOG_WARNING("Failed to create SQLITE request: %s", sqlite3_errmsg(Connection));
		return {};
	}

	if (sqlite3_bind_int64(Statement, sqlite3_bind_parameter_index(Statement, ":taskId"), ParentTaskId) != SQLITE_OK) {
		LOG_WARNING("Failed to create SQLITE request: %s", sqlite3_errmsg(Connection));
		sqlite3_finalize(Statement);
		return {};
	}

	int Result = SQLITE_ERROR;
	while ((Result = sqlite3_step(Statement)) == SQLITE_ROW) {
		SubTasks.push_back(ParseSubTask(Statement));
	}

	sqlite3_finalize(Statement);

	if (Result != SQLITE_DONE) {
		LOG_WARNING("Failed to get tasks: %s", sqlite3_errmsg(Connection));
		return {};
	}

	return SubTasks;
}

bool SQLiteDatabase::Update(const Entity& InEntity)
{
	std::string_view Query;
	switch (InEntity.GetType()) {
		case EEntityType::Project:
			Query = SQL::Scripts::Sqlite::Procedures::Projects::Update;
			break;
		case EEntityType::Task:
			Query = SQL::Scripts::Sqlite::Procedures::Tasks::Update;
			break;
		case EEntityType::SubTask:
			Query = SQL::Scripts::Sqlite::Procedures::Subtasks::Update;
			break;
		default:
			return false;
	}
	sqlite3_stmt* Statement = nullptr;
	sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":targetId"),
		InEntity.Id
	);
	sqlite3_bind_text(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":newTitle"),
		InEntity.Name.c_str(),
		-1,
		SQLITE_TRANSIENT
	);
	sqlite3_bind_text(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":newDescription"),
		InEntity.Description.c_str(),
		-1,
		SQLITE_TRANSIENT
	);

	if (sqlite3_step(Statement) != SQLITE_DONE) {
		LOG_CRITICAL("%s", sqlite3_errmsg(Connection));
		return false;
	}

	return true;
}

bool SQLiteDatabase::Add(const Entity& InEntity)
{
	std::string_view Query;
	switch (InEntity.GetType()) {
		case EEntityType::Project:
			Query = SQL::Scripts::Sqlite::Procedures::Projects::Create;
			break;
		case EEntityType::Task:
			Query = SQL::Scripts::Sqlite::Procedures::Tasks::Create;
			break;
		case EEntityType::SubTask:
			Query = SQL::Scripts::Sqlite::Procedures::Subtasks::Create;
			break;
		default:
			return false;
	}

	sqlite3_stmt* Statement = nullptr;
	sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr);
	sqlite3_bind_text(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":title"),
		InEntity.Name.c_str(),
		-1,
		SQLITE_TRANSIENT
	);
	sqlite3_bind_text(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":description"),
		InEntity.Description.c_str(),
		-1,
		SQLITE_TRANSIENT
	);

	switch (InEntity.GetType()) {
		case EEntityType::Task:
			sqlite3_bind_int64(
				Statement,
				sqlite3_bind_parameter_index(Statement, ":state"),
				(int)InEntity.State
			);

			if (static_cast<const Task&>(InEntity).ProjectId > 0) {
				sqlite3_bind_int64(
					Statement,
					sqlite3_bind_parameter_index(Statement, ":projectId"),
					static_cast<const Task&>(InEntity).ProjectId
				);
			}
			break;
		case EEntityType::SubTask:
			sqlite3_bind_int64(
				Statement,
				sqlite3_bind_parameter_index(Statement, ":state"),
				(int)InEntity.State
			);
			sqlite3_bind_int64(
				Statement,
				sqlite3_bind_parameter_index(Statement, ":parentTaskId"),
				static_cast<const SubTask&>(InEntity).ParentTaskId
			);
			break;
		default:
			break;
	}


	if (sqlite3_step(Statement) != SQLITE_DONE) {
		LOG_CRITICAL("%s", sqlite3_errmsg(Connection));
		return false;
	}

	return true;
}

bool SQLiteDatabase::Delete(const Entity& InEntity)
{
	std::string_view Query;
	switch (InEntity.GetType()) {
		case EEntityType::Project:
			Query = SQL::Scripts::Sqlite::Procedures::Projects::Delete;
			break;
		case EEntityType::Task:
			Query = SQL::Scripts::Sqlite::Procedures::Tasks::Delete;
			break;
		case EEntityType::SubTask:
			Query = SQL::Scripts::Sqlite::Procedures::Subtasks::Delete;
			break;
		default:
			return false;
	}

	sqlite3_stmt* Statement = nullptr;
	sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":targetId"),
		InEntity.Id
	);

	if (sqlite3_step(Statement) != SQLITE_DONE) {
		LOG_CRITICAL("%s", sqlite3_errmsg(Connection));
		return false;
	}

	return true;
}
