#include "Core/Domain/Task.h"
#include <algorithm>

CTask::CTask()
	: CEntity(EEntityType::Task)
{
	
}

CTask::~CTask()
{
	
}


TResult<void> CTask::AddSubTask(const CSubTask& SubTask)
{
	auto It = std::ranges::find_if(SubTasks, [&SubTask](const std::shared_ptr<CSubTask>& Elem) {
		return Elem->Id == SubTask.Id;
	});

	if (It != SubTasks.end()) {
		return TError(SError{
			.Code = EErrorCode::AlreadyExists,
			.Message = "Subtask already exists"
		});
	}

	auto NewSubTask = std::make_shared<CSubTask>(SubTask);
	SubTasks.push_back(NewSubTask);
	if (OnSubTaskAdded) {
		OnSubTaskAdded(NewSubTask);
	}

	return {};
}

TResult<void> CTask::DeleteSubTask(const SEntityRef& Ref)
{
	auto It = std::ranges::find_if(SubTasks, [&Ref](const std::shared_ptr<CSubTask>& Elem) {
		return Elem->Id == Ref.Id;
	});

	if (It == SubTasks.end()) {
		return TError(SError{
			.Code = EErrorCode::NotFound,
			.Message = "Subtask not found"
		});
	}

	auto RemovedSubtask = *It;
	SubTasks.erase(It);

	if (OnSubTaskRemoved) {
		OnSubTaskRemoved(RemovedSubtask);
	}

	return {};
}

SEntityMetrics CTask::GetChildrenMetrics() const
{
	SEntityMetrics Metrics;

	for (const auto& SubTask : SubTasks) {
		Metrics += SubTask->GetMetrics();
	}

	return Metrics;
}
