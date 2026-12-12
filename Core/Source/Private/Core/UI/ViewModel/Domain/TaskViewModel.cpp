#include "Core/UI/ViewModel/Domain/TaskViewModel.h"
#include "Core/Domain/Task.h"
#include <format>
#include <algorithm>

CTaskViewModel::~CTaskViewModel()
{
	SubTasks.clear();
}

void CTaskViewModel::BindToSource(std::weak_ptr<CEntity> InSource)
{
	CEntityViewModel::BindToSource(InSource);
	auto SourceTask = std::dynamic_pointer_cast<CTask>(Source.lock());
	if (!SourceTask) {
		return;
	}

	for (auto& SubTask : SourceTask->SubTasks) {
		auto SubTaskViewModel = std::make_shared<CSubTaskViewModel>();
		SubTaskViewModel->BindToSource(SubTask);
		SubTasks.push_back(SubTaskViewModel);
	}

	SourceTask->OnSubTaskAdded = [this](std::weak_ptr<CSubTask> SubTask) {	
		auto It = std::ranges::find_if(SubTasks, [&SubTask](const std::shared_ptr<CSubTaskViewModel>& Elem) {
			auto TargetSubTask = SubTask.lock();
			if (!Elem->HasSource() || !TargetSubTask) {
				return false;
			}

			auto SubTaskSource = Elem->GetSource().lock();
			return SubTaskSource->Id == TargetSubTask->Id;
		});

		if (It == SubTasks.end()) {
			auto SubTaskViewModel = std::make_shared<CSubTaskViewModel>();
			SubTaskViewModel->BindToSource(std::dynamic_pointer_cast<CEntity>(SubTask.lock()));
			SubTasks.push_back(SubTaskViewModel);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	SourceTask->OnSubTaskRemoved = [this](std::weak_ptr<CSubTask> SubTask) {
		auto It = std::ranges::find_if(SubTasks, [&SubTask](const std::shared_ptr<CSubTaskViewModel>& Elem) {
			auto TargetSubTask = SubTask.lock();
			if (!Elem->HasSource() || !TargetSubTask) {
				return false;
			}

			auto SubTaskSource = Elem->GetSource().lock();
			return SubTaskSource->Id == TargetSubTask->Id;
		});

		if (It != SubTasks.end()) {
			auto SubTaskToRemove = *It;
			SubTaskToRemove->UnbindFromSource();
			SubTasks.erase(It);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};
}

void CTaskViewModel::UnbindFromSource()
{
	{
		if (auto SourceTask = std::dynamic_pointer_cast<CTask>(Source.lock())) {
			SourceTask->OnSubTaskAdded = {};
			SourceTask->OnSubTaskRemoved = {};
		}
	}

	for (auto& SubTask : SubTasks) {
		SubTask->UnbindFromSource();
	}

	SubTasks.clear();

	CEntityViewModel::UnbindFromSource();
}

std::string CTaskViewModel::GetInfo() const
{
	auto TaskFormat = std::format("[Task]: {}", CEntityViewModel::GetInfo());
	for (const auto& SubTask : SubTasks) {
		TaskFormat += std::format("\n\t\t{}", SubTask->GetInfo());
	}

	return TaskFormat;
}

SEntityMetrics CTaskViewModel::GetMetrics() const
{
	if (auto SourceProject = std::dynamic_pointer_cast<CTask>(Source.lock())) {
		return SourceProject->GetChildrenMetrics();
	}

	return {};
}
