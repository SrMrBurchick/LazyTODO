#include "Core/UI/ViewModel/Domain/ProjectViewModel.h"
#include "Core/Domain/Project.h"
#include <format>

CProjectViewModel::~CProjectViewModel()
{
	UnbindFromSource();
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
		TaskViewModel->BindToSource(std::dynamic_pointer_cast<CEntity>(Task));
		Tasks.push_back(TaskViewModel);
	}
}

void CProjectViewModel::UnbindFromSource()
{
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
