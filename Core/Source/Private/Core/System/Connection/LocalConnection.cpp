#include "Core/System/Connection/LocalConnection.h"
#include <format>
#include "Core/Domain/Workpace.h"

CLocalConnection::CLocalConnection(const SConnection& Connection)
	: IConnection(Connection, EConnectionType::Local)
{
	
}

CLocalConnection::~CLocalConnection()
{
	
}

TResult<void> CLocalConnection::Connect()
{
	return {};
}

TResult<void> CLocalConnection::Disconnect()
{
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
	return {};
}

TResult<void> CLocalConnection::Delete(const SEntityRef& EntityRef)
{
	return {};
}

TResult<void> CLocalConnection::LoadWorkspace(CWorkspace& Workspace)
{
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

	return {};
}


TResult<void> CLocalConnection::ConnectDatabase(std::weak_ptr<IDatabase>& DatabasePtr)
{
	Database = DatabasePtr;
	return {};
}
