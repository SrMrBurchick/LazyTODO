#include "Core/UI/ViewModel/Domain/TaskViewModel.h"
#include "Core/Domain/Task.h"
#include <format>

CTaskViewModel::~CTaskViewModel()
{
	UnbindFromSource();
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
		SubTaskViewModel->BindToSource(std::dynamic_pointer_cast<CEntity>(SubTask));
		SubTasks.push_back(SubTaskViewModel);
	}
}

void CTaskViewModel::UnbindFromSource()
{
	CEntityViewModel::UnbindFromSource();

	for (auto& SubTask : SubTasks) {
		SubTask->UnbindFromSource();
	}

	SubTasks.clear();
}

std::string CTaskViewModel::GetInfo() const
{
	auto TaskFormat = std::format("[Task]: {}", CEntityViewModel::GetInfo());
	for (const auto& SubTask : SubTasks) {
		TaskFormat += std::format("\n\t\t{}", SubTask->GetInfo());
	}

	return TaskFormat;
}
