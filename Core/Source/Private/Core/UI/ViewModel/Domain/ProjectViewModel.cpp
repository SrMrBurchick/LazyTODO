#include "Core/UI/ViewModel/Domain/ProjectViewModel.h"
#include "Core/Domain/Project.h"
#include <format>
#include <functional>

CProjectViewModel::~CProjectViewModel()
{
	Tasks.clear();
}

void CProjectViewModel::BindToSource(std::weak_ptr<CEntity> InSource)
{
	CEntityViewModel::BindToSource(InSource);
	auto SourceProject = std::dynamic_pointer_cast<CProject>(Source.lock());
	if (!SourceProject) {
		return;
	}

	for (auto& Task : SourceProject->Tasks) {
		auto TaskViewModel = std::make_shared<CTaskViewModel>();
		TaskViewModel->BindToSource(Task);
		Tasks.push_back(TaskViewModel);
	}

	SourceProject->OnTaskAdded = [this](std::weak_ptr<CTask> Task) {
		auto It = std::ranges::find_if(Tasks, [&Task](const std::shared_ptr<CTaskViewModel>& Elem){
			auto NewTaskPtr = Task.lock();
			if (!Elem->HasSource() || !NewTaskPtr) {
				return false;
			}

			if (auto TaskPtr = Elem->GetSource().lock()) {
				return TaskPtr->Id == NewTaskPtr->Id;
			}

			return false;
		});

		if (It == Tasks.end()) {
			auto TaskViewModel = std::make_shared<CTaskViewModel>();
			TaskViewModel->BindToSource(std::dynamic_pointer_cast<CEntity>(Task.lock()));
			Tasks.push_back(TaskViewModel);
			if (OnContentChanged) {
				OnContentChanged();
			}
		}
	};

	SourceProject->OnTaskRemoved = [this](std::weak_ptr<CTask> Task) {
		auto It = std::ranges::find_if(Tasks, [&Task](const std::shared_ptr<CTaskViewModel>& Elem){
			auto NewTaskPtr = Task.lock();
			if (!Elem->HasSource() || !NewTaskPtr) {
				return false;
			}

			if (auto TaskPtr = Elem->GetSource().lock()) {
				return TaskPtr->Id == NewTaskPtr->Id;
			}

			return false;
		});

		auto ViewModelToRemove = *It;
		ViewModelToRemove->UnbindFromSource();
		Tasks.erase(It);
		if (OnContentChanged) {
			OnContentChanged();
		}

	};
}

void CProjectViewModel::UnbindFromSource()
{
	{
		if (auto SourceProject = std::dynamic_pointer_cast<CProject>(Source.lock())) {
			SourceProject->OnTaskAdded = {};
			SourceProject->OnTaskRemoved = {};
		}
	}

	CEntityViewModel::UnbindFromSource();
}

std::string CProjectViewModel::GetInfo() const
{
	auto ProjectFormat = std::format("[Project]: {}", CEntityViewModel::GetInfo());
	for (const auto& Task : Tasks) {
		ProjectFormat += std::format("\n\t{}", Task->GetInfo());
	}
	
	return ProjectFormat;
}

SEntityMetrics CProjectViewModel::GetMetrics() const
{
	if (auto SourceProject = std::dynamic_pointer_cast<CProject>(Source.lock())) {
		return SourceProject->GetChildrenMetrics();
	}
	return {};
}
