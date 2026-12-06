#include "Core/App/Application.h"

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

	if (!ActiveConnection.value()->Add(Project)) {
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Failed to create project"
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

TResult<void> CApplication::Delete(SEntityRef& Ref)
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
	auto ActiveConnection = ConnectionsManager.GetActiveConnection();
	if (!ActiveConnection) {
		return TError(SError{
			.Code = EErrorCode::ConnectionFailed,
			.Message = "Connection is not initialized"
		});
	}

	return SavingComponent.SaveChanges(Workspace, ActiveConnection.value());
}
