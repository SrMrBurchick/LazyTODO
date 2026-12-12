#include "TUI/Database/SQLiteDatabase.h"
#include "TUI/System/Logger.h"
#include "SQLQueries.hpp"
#include <memory>



bool CSQLiteDatabase::IsConnectedTo(const SDatabaseConnectionParams& Params) const
{
	return ConnectionParams == Params;
}

TResult<void> CSQLiteDatabase::InitializeSchema()
{
    char* ErrorMessage = nullptr;

    const auto& TablesSchema = SQL::Scripts::Sqlite::Definitions::Tables;
    if (sqlite3_exec(Connection, TablesSchema.data(), nullptr, nullptr, &ErrorMessage) != SQLITE_OK) {
        std::string Error = ErrorMessage ? ErrorMessage : sqlite3_errmsg(Connection);
        if (ErrorMessage) {
            sqlite3_free(ErrorMessage);
        }

        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = std::format(
                "Failed to initialize database tables schema. {}",
                Error
            )
        });
    }

	const auto& ViewsSchema = SQL::Scripts::Sqlite::Definitions::Views;
    if (sqlite3_exec(Connection, ViewsSchema.data(), nullptr, nullptr, &ErrorMessage) != SQLITE_OK) {
        std::string Error = ErrorMessage ? ErrorMessage : sqlite3_errmsg(Connection);
        if (ErrorMessage) {
            sqlite3_free(ErrorMessage);
        }

        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = std::format(
                "Failed to initialize database views schema. {}",
                Error
            )
        });
    }

	return {};
}

TResult<void> CSQLiteDatabase::Connect(const SDatabaseConnectionParams& Params)
{
	if (Params.Params.Type == EConnectionType::Remote) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Wrong connection type"
		});
	}

	auto LocalParams = std::get<SLocalParams>(Params.Params.Params);
	if (sqlite3_open(LocalParams.Path.c_str(), &Connection) != SQLITE_OK) {
		std::string Error = sqlite3_errmsg(Connection);
		LOG_CRITICAL("Faield to open SQLITE database. Reason: %s", Error.c_str());
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = Error
		});
	}

    char* ErrorMessage = nullptr;
    if (sqlite3_exec(Connection, "PRAGMA foreign_keys = ON;", nullptr, nullptr, &ErrorMessage) != SQLITE_OK) {
        std::string Error = ErrorMessage ? ErrorMessage : "Failed to enable foreign keys";
        sqlite3_free(ErrorMessage);

        sqlite3_close(Connection);
        Connection = nullptr;

        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = Error
        });
    }

	auto Result = InitializeSchema();
	if (!Result) {
		return Result;
	}

	ConnectionParams = Params;

	return {};
}

TResult<void> CSQLiteDatabase::Disconnect()
{
	if (!Connection) {
		if (sqlite3_close(Connection) != SQLITE_OK) {
			std::string Error = sqlite3_errmsg(Connection);
			LOG_CRITICAL("Failed to close sqlite connection. Reason: %s", Error.c_str());
			return TError(SError{
				.Code = EErrorCode::DatabaseError,
				.Message = Error
			});
		}
	}

	return {};
}

CSQLiteDatabase::~CSQLiteDatabase()
{
	Disconnect();
}

int CSQLiteDatabase::ParseProjects(void* Context, int ColumnCount, char** Values, char** ColumnNames)
{
	if (Context == nullptr) {
		LOG_WARNING("Failed to parse projects, invalid param");
		return -1;
	}

	auto* Projects = static_cast<std::vector<CProject>*>(Context);

    CProject Item{};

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

CTask CSQLiteDatabase::ParseTask(sqlite3_stmt* Statement)
{
	if (Statement == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return {};
	}

    CTask Item{};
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

CSubTask CSQLiteDatabase::ParseSubTask(sqlite3_stmt* Statement)
{
	if (Statement == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return {};
	}

    CSubTask Item{};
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
		} else if (Column == "parentTaskId") {
			Item.ParentTaskId = sqlite3_column_int64(Statement, i);
		}
	}

	return Item;
}


int CSQLiteDatabase::ParseTasks(void* Context, int ColumnCount, char** Values, char** ColumnNames)
{
	if (Context == nullptr) {
		LOG_WARNING("Failed to parse task, invalid param");
		return -1;
	}

	auto* Tasks = static_cast<std::vector<CTask>*>(Context);

    CTask Item{};

	for (int i = 0; i < ColumnCount; ++i) {
		const std::string_view Column = ColumnNames[i];
		const char* Value = Values[i];

		if (!Value) {
			continue;
		}

		if (Column == "id") {
			Item.Id = std::atoi(Value);
		} else if (Column == "title") {
			Item.Name = Value;
		} else if (Column == "description") {
			Item.Description = Value;
		} else if (Column == "state") {
			Item.State = (EEntityState)std::atoi(Value);
		} else if (Column == "projectId") {
			Item.ProjectId = std::atoi(Value);
		}
	}

	Tasks->push_back(std::move(Item));

	return 0;
}

CProject CSQLiteDatabase::GetProject(int Id) const
{
	return {};
}

CTask CSQLiteDatabase::GetTask(int Id, int ProjectId) const
{
	return {};
}

CSubTask CSQLiteDatabase::GetSubTask(int Id, int ParentTaskId) const
{
	return {};
}

std::vector<CProject> CSQLiteDatabase::GetProjects() const
{
	std::vector<CProject> Projects;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetProjects.data();
	if (sqlite3_exec(Connection, Query, &CSQLiteDatabase::ParseProjects, &Projects, &ErrorMessage) != SQLITE_OK ) {
		LOG_WARNING("Failed to execute querie: %s", ErrorMessage);
		return {};
	}

	return Projects;
}

std::vector<CTask> CSQLiteDatabase::GetStandaloneTasks() const
{
	std::vector<CTask> Tasks;
    char* ErrorMessage = nullptr;

    constexpr auto Query = SQL::Scripts::Sqlite::Views::ViewGetStandaloneTasks.data();

	if (sqlite3_exec(Connection, Query, &CSQLiteDatabase::ParseTasks, &Tasks, &ErrorMessage) != SQLITE_OK ) {
		LOG_WARNING("Failed to execute querie: %s", ErrorMessage);
		return {};
	}

	return Tasks;
}

std::vector<CTask> CSQLiteDatabase::GetTasks(int ProjectId) const
{
	std::vector<CTask> Tasks;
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

	return Tasks;
}

std::vector<CSubTask> CSQLiteDatabase::GetSubTasks(int ParentTaskId) const
{
	std::vector<CSubTask> SubTasks;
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

TResult<void> CSQLiteDatabase::Update(const CEntity& InEntity)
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
			return TError(SError{
				.Code = EErrorCode::InvalidData,
				.Message = "Unknown entity type"
			});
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
		std::string Error = sqlite3_errmsg(Connection);
		LOG_CRITICAL("%s", Error.c_str());
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = Error
		});
	}

	sqlite3_finalize(Statement);

	switch (InEntity.GetType()) {
	case EEntityType::Task:
		Query = SQL::Scripts::Sqlite::Procedures::Tasks::UpdateState;
		break;
	case EEntityType::SubTask:
		Query = SQL::Scripts::Sqlite::Procedures::Subtasks::UpdateState;
		break;
	default:
		return {};
	}

	Statement = nullptr;
	sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":targetId"),
		InEntity.Id
	);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":newState"),
		(int)InEntity.State
	);

	if (sqlite3_step(Statement) != SQLITE_DONE) {
		std::string Error = sqlite3_errmsg(Connection);
		LOG_CRITICAL("%s", Error.c_str());
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = Error
		});
	}

	sqlite3_finalize(Statement);

	return {};
}

TResult<int64_t> CSQLiteDatabase::Add(const CEntity& InEntity)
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
			return TError(SError{
				.Code = EErrorCode::InvalidData,
				.Message = "Unknown entity type"
			});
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

			if (static_cast<const CTask&>(InEntity).ProjectId > 0) {
				sqlite3_bind_int64(
					Statement,
					sqlite3_bind_parameter_index(Statement, ":projectId"),
					static_cast<const CTask&>(InEntity).ProjectId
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
				static_cast<const CSubTask&>(InEntity).ParentTaskId
			);
			break;
		default:
			break;
	}


	if (sqlite3_step(Statement) != SQLITE_DONE) {
		std::string Error = sqlite3_errmsg(Connection);
		LOG_CRITICAL("%s", Error.c_str());
		return TError(SError {
			.Code = EErrorCode::DatabaseError,
			.Message = Error
		});
	}

	sqlite3_finalize(Statement);

	return {sqlite3_last_insert_rowid(Connection)};
}

TResult<void> CSQLiteDatabase::Delete(const SEntityRef& InEntity)
{
    std::string_view Query;

    switch (InEntity.Type) {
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
            return TError(SError{
                .Code = EErrorCode::InvalidData,
                .Message = "Unknown entity type"
            });
    }


    auto MakeError = [](const std::string& InMessage) -> TResult<void> {
        LOG_CRITICAL("%s", InMessage.c_str());

        return TError(SError{
            .Code = EErrorCode::DatabaseError,
            .Message = InMessage
        });
    };

    if (sqlite3_exec(Connection, "SAVEPOINT DeleteEntity;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        return MakeError(sqlite3_errmsg(Connection));
    }

    auto Rollback = [&]() {
        if (sqlite3_exec( Connection, "ROLLBACK TO SAVEPOINT DeleteEntity;", nullptr, nullptr, nullptr) != SQLITE_OK) {
            LOG_CRITICAL("%s", sqlite3_errmsg(Connection));
            return;
        }

        if (sqlite3_exec( Connection, "RELEASE SAVEPOINT DeleteEntity;", nullptr, nullptr, nullptr) != SQLITE_OK) {
            LOG_CRITICAL("%s", sqlite3_errmsg(Connection));
        }
    };

    auto ExecuteScript = [&]() -> TResult<void> {
        const char* Current = Query.data();
        const char* End = Current + Query.size();

        while (Current < End) {
            sqlite3_stmt* RawStatement = nullptr;
            const char* Tail = nullptr;

            const int PrepareResult = sqlite3_prepare_v2(
                Connection,
                Current,
                static_cast<int>(End - Current),
                &RawStatement,
                &Tail
            );

            std::unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)> Statement(RawStatement, sqlite3_finalize);

            if (PrepareResult != SQLITE_OK) {
                return MakeError(sqlite3_errmsg(Connection));
            }

            Current = Tail;

            // Skip whitespace and SQL comments.
            if (!Statement) {
                continue;
            }

            const int ParameterIndex = sqlite3_bind_parameter_index(Statement.get(), ":targetId");

            if (ParameterIndex == 0) {
                return MakeError("Missing :targetId parameter");
            }

            if (sqlite3_bind_int64(Statement.get(), ParameterIndex, InEntity.Id) != SQLITE_OK) {
                return MakeError(sqlite3_errmsg(Connection));
            }

            if (sqlite3_step(Statement.get()) != SQLITE_DONE) {
                return MakeError(sqlite3_errmsg(Connection));
            }
        }

        return {};
    };

    auto Result = ExecuteScript();

    if (!Result) {
        Rollback();
        return Result;
    }

    if (sqlite3_exec(Connection, "RELEASE SAVEPOINT DeleteEntity;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        std::string Error = sqlite3_errmsg(Connection);
        Rollback();
        return MakeError(Error);
    }

    return {};
}

TResult<void> CSQLiteDatabase::Move(const SEntityRef& EntityRef, const int NewId)
{
    std::string_view Query;

    switch (EntityRef.Type) {
        case EEntityType::Task:
            Query = SQL::Scripts::Sqlite::Procedures::Tasks::Move;
            break;
        case EEntityType::SubTask:
            Query = SQL::Scripts::Sqlite::Procedures::Subtasks::Move;
            break;
        default:
            return TError(SError{
                .Code = EErrorCode::InvalidData,
                .Message = "Unknown entity type"
            });
    }

	sqlite3_stmt* Statement = nullptr;
	sqlite3_prepare(Connection, Query.data(), Query.size(), &Statement, nullptr);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":targetId"),
		EntityRef.Id
	);
	sqlite3_bind_int64(
		Statement,
		sqlite3_bind_parameter_index(Statement, ":newId"),
		NewId
	);

	if (sqlite3_step(Statement) != SQLITE_DONE) {
		std::string Error = sqlite3_errmsg(Connection);
		LOG_CRITICAL("%s", Error.c_str());
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = Error
		});
	}

	return {};
}
