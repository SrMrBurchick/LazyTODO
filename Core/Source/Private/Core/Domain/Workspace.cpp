#include "Core/Domain/Workspace.h"
#include "Core/System/Error.h"
#include <algorithm>
#include <format>

CWorkspace::CWorkspace()
{
	
}

CWorkspace::~CWorkspace()
{
	if (OnBeginDestroy) {
		OnBeginDestroy();
	}
}

void CWorkspace::Clear()
{
	Projects.clear();
	StandaloneTasks.clear();
}

void CWorkspace::Reset()
{
	if (OnReset) {
		OnReset();
	}
}

TResult<std::shared_ptr<CSubTask>> CWorkspace::FindSubTask(int Id)
{
	for (const auto& Project : Projects) {
		for (const auto& Task : Project->Tasks) {
			for (const auto& SubTask : Task->SubTasks) {
				if (SubTask->Id == Id) {
					return SubTask;
				}
			}
		}
	}

	for (const auto& Task : StandaloneTasks) {
		for (const auto& SubTask : Task->SubTasks) {
			if (SubTask->Id == Id) {
				return SubTask;
			}
		}
	}

	return TError(SError {
		.Code = EErrorCode::NotFound,
		.Message = "Subtask not found"
	});
}

TResult<std::shared_ptr<CTask>> CWorkspace::FindTask(int Id)
{
	auto TargetTask = std::ranges::find_if(StandaloneTasks, [Id](const std::shared_ptr<CTask>& Task) {
		return Task->Id == Id;
	});

	if (TargetTask != StandaloneTasks.end()) {
		return *TargetTask;
	}

	for (auto& Project : Projects) {
		auto& ProjectTasks = Project->Tasks;
		TargetTask = std::ranges::find_if(ProjectTasks, [Id](const std::shared_ptr<CTask>& Elem) {
			return Elem->Id == Id;
		});

		if (TargetTask != ProjectTasks.end()) {
			return *TargetTask;
		}
	}

	return TError(SError{
		.Code = EErrorCode::NotFound,
		.Message = "Task Not Found"
	});
}

TResult<std::shared_ptr<CProject>> CWorkspace::FindProject(int Id)
{
	auto TargetProject = std::ranges::find_if(Projects, [Id](const std::shared_ptr<CProject>& Elem) {
		return Elem->Id == Id;
	});

	if (TargetProject != Projects.end()) {
		return *TargetProject;
	}

	return TError(SError{
		.Code = EErrorCode::NotFound,
		.Message = "Project Not Found"
	});
}

TResult<void> CWorkspace::LoadProjects(const std::vector<CProject>& Projects)
{
	for (const auto& Project : Projects) {
		auto Result = AddProject(Project);
		if (!Result) {
			return Result;
		}
	}
	return {};
}

TResult<void> CWorkspace::LoadTasks(const std::vector<CTask>& Tasks)
{
	for (const auto& Task : Tasks)  {
		auto Result = AddTask(Task);
		if (!Result) {
			return Result;
		} 
	}

	return {};
}

TResult<void> CWorkspace::LoadSubTasks(const std::vector<CSubTask>& SubTasks)
{
	for (const auto& SubTask : SubTasks)  {
		if (auto TargetTask = FindTask(SubTask.ParentTaskId)) {
			if (auto Result = TargetTask.value()->AddSubTask(SubTask)) {
				// TODO
			}
		} else {
            return TError(SError{
                .Code = EErrorCode::NotFound,
                .Message = std::format("Unknown parent task id: {}", SubTask.ParentTaskId)
            });
		}
	}

	return {};
}

TResult<void> CWorkspace::MoveTask(const int TaskId, const int ProjectId)
{
	auto TargetTaskResult = FindTask(TaskId);
	if (!TargetTaskResult) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = TargetTaskResult.error().Message
		});
	}

	const int PrevProjectId = TargetTaskResult.value()->ProjectId;
	auto PrevProjectResult = FindProject(PrevProjectId);
	auto TargetProjectResult = FindProject(ProjectId);

	if (PrevProjectId == ProjectId) {
		return {};
	}

	if (PrevProjectId >= 0) {
		if (!PrevProjectResult) {
			return TError(SError {
				.Code = EErrorCode::InvalidData,
				.Message = PrevProjectResult.error().Message
			});
		}

		SEntityRef Ref = {
			.Id = TaskId,
			.Type = EEntityType::Task
		};

		auto Result = PrevProjectResult.value()->DeleteTask(Ref);
		if (!Result) {
			return Result;
		}
	} else {
		auto It = std::ranges::find_if(StandaloneTasks, [TaskId](const std::shared_ptr<CTask>& Elem) {
			return Elem->Id == TaskId;
		});

		if (It != StandaloneTasks.end()) {
			auto RemovedTask = *It;
			StandaloneTasks.erase(It);
			if (OnStandaloneTaskRemoved) {
				OnStandaloneTaskRemoved(RemovedTask);
			}
		}
	}
	
	if (ProjectId >= 0) {
		if (!TargetProjectResult) {
			return TError(SError {
				.Code = EErrorCode::InvalidData,
				.Message = TargetProjectResult.error().Message
			});
		}
	
		return TargetProjectResult.value()->CaptureTask(TargetTaskResult.value());
	} else {
		TargetTaskResult.value()->SetNewProjectId(PrevProjectId);
		StandaloneTasks.push_back(TargetTaskResult.value());
		if (OnStandaloneTaskAdded) {
			OnStandaloneTaskAdded(TargetTaskResult.value());
		}
	}

	return {};
}

TResult<void> CWorkspace::MoveSubTask(const int SubTaskId, const int ParentTaskId)
{
	auto TargetSubTaskResult = FindSubTask(SubTaskId);
	if (!TargetSubTaskResult) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = TargetSubTaskResult.error().Message
		});
	}

	const int PrevTaskId = TargetSubTaskResult.value()->ParentTaskId;
	auto PrevTaskResult = FindTask(PrevTaskId);
	if (!PrevTaskResult) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = PrevTaskResult.error().Message
		});
	}

	auto TargetTaskResult = FindTask(ParentTaskId);
	if (!TargetTaskResult) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = TargetTaskResult.error().Message
		});
	}

	if (PrevTaskId == ParentTaskId) {
		return {};
	}

	SEntityRef Ref {
		.Id = SubTaskId,
		.Type = EEntityType::SubTask
	};
	auto Result = PrevTaskResult.value()->DeleteSubTask(Ref);
	if (!Result) {
		return Result;
	}
	
	return TargetTaskResult.value()->CaptureSubTask(TargetSubTaskResult.value());
}

TResult<void> CWorkspace::AddProject(const CProject& Entity)
{
	auto Result = FindProject(Entity.Id);
	if (!Result) {
		auto NewProject = std::make_shared<CProject>(Entity);
		Projects.push_back(NewProject);
		if (OnProjectAdded) {
			OnProjectAdded(NewProject);
		}
	} else {
		return TError(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Project already exists"
		});
	}

	return {};
}

TResult<void> CWorkspace::AddTask(const CTask& Entity)
{
	auto Result = FindTask(Entity.Id);
	if (!Result) {
		if (Entity.ProjectId > 0) {
			auto TargetProject = FindProject(Entity.ProjectId);
			if (!TargetProject) {
				return TError(SError {
					.Code = EErrorCode::NotFound,
					.Message = "Project not found"
				});
			}

			auto NewTaskResult = TargetProject.value()->AddTask(Entity);
			if (!NewTaskResult) {
				return NewTaskResult;
			}
		} else {
			auto NewStandaloneTask = std::make_shared<CTask>(Entity);
			StandaloneTasks.push_back(NewStandaloneTask);
			if (OnStandaloneTaskAdded) {
				OnStandaloneTaskAdded(NewStandaloneTask);
			}
		}
	} else {
		return TError(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Task already exists"
		});
	}

	return {};
}

TResult<void> CWorkspace::AddSubTask(const CSubTask& Entity)
{
	auto Result = FindTask(Entity.ParentTaskId);

	if (!Result) {
		return TError(SError {
			.Code = EErrorCode::NotFound,
			.Message = "Task not found"
		});
	}

	return Result.value()->AddSubTask(Entity);
}

TResult<void> CWorkspace::Delete(const SEntityRef& Entity)
{
	switch(Entity.Type) {
	case EEntityType::Project:
		{
			auto It = std::ranges::find_if(Projects, [&Entity](const std::shared_ptr<CProject>& Elem) {
				return Elem->Id == Entity.Id;
			});
			if (It != Projects.end()) {
				auto RemovedProject = *It;
				Projects.erase(It);
				if (OnProjectRemoved) {
					OnProjectRemoved(RemovedProject);
				}
			} else {
				return TError(SError {
					.Code = EErrorCode::InvalidData,
					.Message = "Invalid project to remove"
				});
			}
		}
		break;
	case EEntityType::Task:
		if (auto TargetTask = FindTask(Entity.Id)) {
			if (auto TaskProject = FindProject(TargetTask.value()->ProjectId)) {
				if (!TaskProject.value()->DeleteTask(Entity)) {
					return {};
				}
			}

			auto It = std::ranges::find_if(StandaloneTasks, [&Entity](const std::shared_ptr<CTask>& Elem) {
				return Elem->Id == Entity.Id;
			});

			if (It != StandaloneTasks.end()) {
				auto RemovedTask = *It;
				StandaloneTasks.erase(It);
				if (OnStandaloneTaskRemoved) {
					OnStandaloneTaskRemoved(RemovedTask);
				}
				return {};
			}
		}

		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid task to remove"
		});
	case EEntityType::SubTask:
		if (auto TargetSubTask = FindSubTask(Entity.Id)) {
			if (auto ParentTask = FindTask(TargetSubTask.value()->ParentTaskId)) {
				if (!ParentTask.value()->DeleteSubTask(Entity)) {
					return {};
				}
			}
		}

		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid subtask to remove"
		});
	default:
		return TError(SError {
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid entity type to remove"
		});
	}
	return {};
}

