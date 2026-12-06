#include "Core/Domain/Workpace.h"
#include "Core/System/Error.h"
#include <algorithm>

CWorkspace::CWorkspace()
{
	
}

CWorkspace::~CWorkspace()
{
	if (OnBeginDestroy) {
		OnBeginDestroy();
	}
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
		auto It = std::ranges::find_if(this->Projects, [&Project](const std::shared_ptr<CProject>& Elem) {
			return Elem->Id == Project.Id;
		});

		if (It == this->Projects.end()) {
			this->Projects.push_back(std::make_shared<CProject>(Project));
		}
	}
	return {};
}

TResult<void> CWorkspace::LoadTasks(const std::vector<CTask>& Tasks)
{
	for (const auto& Task : Tasks)  {
		if (Task.ProjectId > 0) {
			auto TargetProject = FindProject(Task.ProjectId);

			if (!TargetProject) {
				return TError(SError{
					.Code = EErrorCode::NotFound,
					.Message = "Unknown project id"
				});
			}

			auto& ProjectTasks = TargetProject.value()->Tasks;
			auto TaskIt = std::ranges::find_if(ProjectTasks, [&Task](const std::shared_ptr<CTask>& Elem) {
				return Elem->Id == Task.Id;
			});

			if (TaskIt == ProjectTasks.end()) {
				ProjectTasks.push_back(std::make_shared<CTask>(Task));
			}
		
		} else {
			auto TaskIt = std::ranges::find_if(StandaloneTasks, [&Task](const std::shared_ptr<CTask>& Elem) {
				return Elem->Id == Task.Id;
			});

			if (TaskIt == StandaloneTasks.end()) {
				StandaloneTasks.push_back(std::make_shared<CTask>(Task));
			}
		} 
	}

	return {};
}

TResult<void> CWorkspace::LoadSubTasks(const std::vector<CSubTask>& SubTasks)
{
	for (const auto& SubTask : SubTasks)  {
		auto TargetTask = FindTask(SubTask.ParentTaskId);
		if (TargetTask) {
			auto& TaskSubTasks = TargetTask.value()->SubTasks;
			auto SubtaskIt = std::ranges::find_if(TaskSubTasks, [&SubTask](const std::shared_ptr<CSubTask>& Elem) {
				return Elem->Id == SubTask.Id;
			});

			if (SubtaskIt == TaskSubTasks.end()) {
				TaskSubTasks.push_back(std::make_shared<CSubTask>(SubTask));
			}
		} else {
            return TError(SError{
                .Code = EErrorCode::NotFound,
                .Message = "Unknown parent task id"
            });
		}
	}

	return {};
}

TResult<void> CWorkspace::AddProject(CProject& Entity)
{
	auto Result = FindProject(Entity.Id);
	if (!Result) {
		Projects.push_back(std::make_shared<CProject>(Entity));
	} else {
		return TError(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Project already exists"
		});
	}

	return {};
}

TResult<void> CWorkspace::AddTask(CTask& Entity)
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

			TargetProject.value()->Tasks.push_back(std::make_shared<CTask>(Entity));
		} else {
			StandaloneTasks.push_back(std::make_shared<CTask>(Entity));
		}
	} else {
		return TError(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Task already exists"
		});
	}

	return {};
}

TResult<void> CWorkspace::AddSubTask(CSubTask& Entity)
{
	auto Result = FindTask(Entity.ParentTaskId);

	if (!Result) {
		return TError(SError {
			.Code = EErrorCode::NotFound,
			.Message = "Task not found"
		});
	}

	auto& SubTasks = Result.value()->SubTasks;
	auto SubTask = std::ranges::find_if(SubTasks, [&Entity](const std::shared_ptr<CSubTask>& SubTask) {
		return SubTask->Id == Entity.Id;
	});

	if (SubTask == SubTasks.end()) {
		SubTasks.push_back(std::make_shared<CSubTask>(Entity));
	} else {
		return TError(SError {
			.Code = EErrorCode::AlreadyExists,
			.Message = "Subtask already exists"
		});
	}
	
	return {};
}

TResult<void> CWorkspace::Delete(const SEntityRef& Entity)
{
	return {};
}

