#include "Core/Domain/Project.h"

CProject::CProject()
	: CEntity(EEntityType::Project)
{
	
}

CProject::~CProject()
{
	
}

TResult<void> CProject::AddTask(const CTask& Task)
{
	auto It = std::ranges::find_if(Tasks, [&Task](const std::shared_ptr<CTask>& Elem) {
		return Elem->Id == Task.Id;
	});

	if (It != Tasks.end()) {
		return TError(SError{
			.Code = EErrorCode::AlreadyExists,
			.Message = "Task already exists"
		});
	}

	auto NewTask = std::make_shared<CTask>(Task);
	Tasks.push_back(NewTask);
	if (OnTaskAdded) {
		OnTaskAdded(NewTask);
	}

	return {};
}

TResult<void> CProject::DeleteTask(const SEntityRef& Ref)
{
	auto It = std::ranges::find_if(Tasks, [&Ref](const std::shared_ptr<CTask>& Elem) {
		return Elem->Id == Ref.Id;
	});

	if (It == Tasks.end()) {
		return TError(SError{
			.Code = EErrorCode::NotFound,
			.Message = "Task not found"
		});
	}

	auto RemovedTask = *It;
	Tasks.erase(It);

	if (OnTaskRemoved) {
		OnTaskRemoved(RemovedTask);
	}

	return {};
}

TResult<void> CProject::CaptureTask(std::weak_ptr<CTask> Task)
{
	if (Task.expired()) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Invalid task"
		});
	}

	auto TaskPtr = Task.lock();
	auto It = std::ranges::find_if(Tasks, [&TaskPtr](const std::shared_ptr<CTask>& Elem) {
		return Elem->Id == TaskPtr->Id;
	});

	if (It != Tasks.end()) {
		return TError(SError{
			.Code = EErrorCode::InvalidData,
			.Message = "Task already exists"
		});
	}

	TaskPtr->SetNewProjectId(Id);
	Tasks.push_back(TaskPtr);
	if (OnTaskAdded) {
		OnTaskAdded(TaskPtr);
	}

	return {};
}

SEntityMetrics CProject::GetChildrenMetrics() const
{
	SEntityMetrics Metrics;

	for (const auto& Task : Tasks) {
		Metrics += Task->GetMetrics();
		Metrics += Task->GetChildrenMetrics();
	}

	return Metrics;
}
