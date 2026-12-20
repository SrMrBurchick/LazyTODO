#include "Core/System/Connection/LocalConnection.h"
#include <format>
#include "Core/Domain/Workspace.h"
#include "Core/System/Database/DatabaseManager.h"

CLocalConnection::CLocalConnection(const SConnection& Connection, CDatabaseManager* Manager)
: IConnection(Connection, EConnectionType::Local), DatabaseManager(Manager)
{
	
}

CLocalConnection::~CLocalConnection()
{
	
}

TResult<void> CLocalConnection::Connect()
{
	if (!DatabaseManager) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Database manager is not provided"
		});
	}

	auto Result = DatabaseManager->CreateNewConnection(Connection.Database.Type, Connection.Database);
	if (!Result) {
		return TError(Result.error());
	}

	Database = Result.value();

	return {};
}

TResult<void> CLocalConnection::Disconnect()
{
	auto DatabaseInst = Database.lock();
	if (DatabaseInst) {
		DatabaseInst->Disconnect();
	}

	return {};
}

TResult<int> CLocalConnection::Add(const CEntity& Entity)
{
	auto DatabaseInst = Database.lock();
	if (!DatabaseInst) {
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = "Database is not connected"
		});
	}

	return DatabaseInst->Add(Entity);
}

TResult<void> CLocalConnection::Update(const CEntity& Entity)
{
	auto DatabaseInst = Database.lock();
	if (!DatabaseInst) {
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = "Database is not connected"
		});
	}

	return DatabaseInst->Update(Entity);
}

TResult<void> CLocalConnection::Delete(const SEntityRef& EntityRef)
{
	auto DatabaseInst = Database.lock();
	if (!DatabaseInst) {
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = "Database is not connected"
		});
	}

	return DatabaseInst->Delete(EntityRef);
}

TResult<void> CLocalConnection::LoadWorkspace(CWorkspace& Workspace)
{
	Workspace.Clear();
	auto DatabaseInst = Database.lock();
	if (!DatabaseInst) {
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = "Database is not connected"
		});
	}

	auto Projects = DatabaseInst->GetProjects();
	auto StandaloneTasks = DatabaseInst->GetStandaloneTasks();

	if (Workspace.LoadProjects(Projects)) {
		for (const auto& Project : Projects) {
			auto Tasks = DatabaseInst->GetTasks(Project.Id);
			if (Workspace.LoadTasks(Tasks)) {
				for (const auto& Task : Tasks) {
					auto Result = Workspace.LoadSubTasks(DatabaseInst->GetSubTasks(Task.Id));
					if (!Result) {
						return TError(SError{
							.Code = EErrorCode::InvalidData,
							.Message = std::format("Failed to load subtasks, task {}, project {}! Reason: {}",
												Task.Id, Task.ProjectId, Result.error().Message
							)
						});
					}
				}
			} else {
				return TError(SError{
					.Code = EErrorCode::InvalidData,
					.Message = std::format("Failed to load tasks, for project {}", Project.Id)
				});
			}
		}
	} else {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to load projects"
		});
	}

	if (Workspace.LoadTasks(StandaloneTasks)) {
		for (const auto& Task : StandaloneTasks) {
			if (!Workspace.LoadSubTasks(DatabaseInst->GetSubTasks(Task.Id))) {
				return TError(SError{
					.Code = EErrorCode::InvalidData,
					.Message = std::format("Failed to load subtasks, task {}", Task.Id)
				});
			}
		}
	} else {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to load standalone tasks"
		});
	}

	Workspace.Name = std::get<SLocalParams>(Connection.Database.Params.Params).Path;
	Workspace.ActiveDatabaseType = Connection.Database.Type;
	Workspace.ActiveConnectionType = EConnectionType::Local;
	Workspace.ActiveConectionState = EConnectionState::Connected;

	Workspace.Reset();

	return {};
}

TResult<void> CLocalConnection::Move(const SEntityRef& EntityRef, const int NewId)
{
	auto DatabaseInst = Database.lock();
	if (!DatabaseInst) {
		return TError(SError{
			.Code = EErrorCode::DatabaseError,
			.Message = "Database is not connected"
		});
	}

	return DatabaseInst->Move(EntityRef, NewId);
}

TResult<void> CLocalConnection::ConnectDatabase(std::weak_ptr<IDatabase>& DatabasePtr)
{
	Database = DatabasePtr;
	return {};
}
