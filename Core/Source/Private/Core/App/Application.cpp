#include "Core/App/Application.h"
#include <format>

CApplication::CApplication()
{
	
}

CApplication::~CApplication()
{
}

TResult<void> CApplication::AddProject(CProject& Project)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	auto Result = ActiveConnection.value()->Add(Project);
	if (!Result) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = Result.error().Message
		});
	}

	if (Result.value() < 0) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to create project"
		});
	}

	Project.Id = Result.value();

	return Workspace.AddProject(Project);
}

TResult<void> CApplication::AddTask(CTask& Task)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	auto Result = ActiveConnection.value()->Add(Task);
	if (!Result) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = Result.error().Message
		});
	}

	if (Result.value() < 0) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to create task"
		});
	}

	Task.Id = Result.value();

	return Workspace.AddTask(Task);
}

TResult<void> CApplication::AddSubTask(CSubTask& SubTask)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	auto Result = ActiveConnection.value()->Add(SubTask);
	if (!Result) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = Result.error().Message
		});
	}

	if (Result.value() < 0) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to create subtask"
		});
	}

	SubTask.Id = Result.value();

	return Workspace.AddSubTask(SubTask);
}

TResult<void> CApplication::AddEntity(CEntity* Entity)
{
	if (!Entity) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid entity"
		});
	}

	switch(Entity->GetType()) {
	case EEntityType::Project:
		return AddProject(static_cast<CProject&>(*Entity));
	case EEntityType::Task:
		return AddTask(static_cast<CTask&>(*Entity));
	case EEntityType::SubTask:
		return AddSubTask(static_cast<CSubTask&>(*Entity));
	default:
		break;
	};

	return TError(SError{
		.Code = EErrorCode::InvalidData,
		.Message = "Invalid entity"
	});
}

TResult<void> CApplication::Delete(const SEntityRef& Ref)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	auto Result = ActiveConnection.value()->Delete(Ref);
	if (!Result) {
		return Result;
	}

	return Workspace.Delete(Ref);
}

TResult<void> CApplication::MoveTask(const int TaskId, const int ProjectId)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	SEntityRef Ref {
		.Id = TaskId,
		.Type = EEntityType::Task
	};

	auto Result = ActiveConnection.value()->Move(Ref, ProjectId);
	if (!Result) {
		return Result;
	}

	Result = Workspace.MoveTask(TaskId, ProjectId);
	if (!Result) {
		return Result;
	}

	return {};
}

TResult<void> CApplication::MoveSubTask(const int SubTaskId, const int ParentTaskId)
{
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	SEntityRef Ref {
		.Id = SubTaskId,
		.Type = EEntityType::SubTask
	};

	auto Result = ActiveConnection.value()->Move(Ref, ParentTaskId);
	if (!Result) {
		return Result;
	}

	Result = Workspace.MoveSubTask(SubTaskId, ParentTaskId);
	if (!Result) {
		return Result;
	}

	return {};
}

TResult<void> CApplication::Initialize()
{
	auto Result = InitializePlatform();
	if (!Result) {
		return Result;
	}

	{
		auto ConfigResult = Config.Load();
		if (!ConfigResult) {
			return TError(ConfigResult.error());
		}
	
	}
	auto ConfigResult = Config.GetConfiguredConnections();
	if (!ConfigResult) {
		return TError(ConfigResult.error());
	}

	auto ConnectionResult = ConnectionsManager.Initialize(ConfigResult.value(), &DatabaseManager);
	if (!ConnectionResult) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Failed to initialize connection manager"
		});
	}

	auto ComponentResult = SavingComponent.Initialize();
	if (!ComponentResult) {
		return ComponentResult;
	}

	return {};
}

TResult<void> CApplication::Save()
{
	auto ConfigResult = Config.Save();
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	if (!ActiveConnection.value()) {
		return {};
	}

	return SavingComponent.SaveChanges(Workspace, ActiveConnection.value());
}


TResult<void> CApplication::AddConnection(const SConnection& NewConnection)
{
	auto Result = ConnectionsManager.AddConnection(NewConnection);
	if (!Result) {
		return Result;
	}

	Result = Config.AddNewConnection(NewConnection);
	if (!Result) {
		return Result;
	}
	
	return {};
}

TResult<void> CApplication::Connect(const SConnection& NewConnection)
{
	auto ConnectionResult = ConnectionsManager.Connect(NewConnection);
	if (!ConnectionResult) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = std::format("Failed to connect! {}", ConnectionResult.error().Message)
		});
	}

	if (!ConnectionResult.value()) {
		return TError(SError {
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Failed to create connection"
		});
	}

	Config.LastActiveConnection = NewConnection;

	return {};
}

TResult<void> CApplication::LoadActiveConnectionWorkspace()
{
	auto ConnectionResult = ConnectionsManager.GetActiveConnection();
	if (!ConnectionResult) {
		return TError(ConnectionResult.error());
	}

	if (!ConnectionResult.value()) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid connection"
		});
	}

	return ConnectionResult.value()->LoadWorkspace(Workspace);
}

TResult<void> CApplication::CheckHealth()
{
	SavingComponent.SearchForDirtyEntities(Workspace);
	return {};
}

TResult<void> CApplication::ExportWorkspace(const char *Path)
{
	if (!WorkspaceSerializer) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Workspace serializer not initialized"
		});
	}

	return WorkspaceSerializer->Serialize(Workspace, Path);
}

TResult<void> CApplication::ExportWorkspaceProjects(const char *Path, std::vector<int> Projects)
{
	if (!WorkspaceSerializer) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Workspace serializer not initialized"
		});
	}

	CWorkspace WorkspaceToExport;
	for (auto ProjectId : Projects) {
		auto ProjectResult = Workspace.FindProject(ProjectId);
		if (ProjectResult) {
			WorkspaceToExport.Projects.push_back(ProjectResult.value());
		} else {
			return TError(SError {
				.Code = EErrorCode::InvalidData,
				.Message = "Invalid project"
			});
		}
	}

	return WorkspaceSerializer->Serialize(WorkspaceToExport, Path);
}

TResult<void> CApplication::ExportEntity(const SEntityRef &Ref, const char *Path) { return {}; }

TResult<void> CApplication::ImportWorkspace(CWorkspace& ImportedWorkspace, const char* Path)
{
	if (!WorkspaceSerializer) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Workspace serializer not initialized"
		});
	}

	return WorkspaceSerializer->Deserialize(ImportedWorkspace, Path);
}
