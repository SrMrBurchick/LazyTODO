#include "Core/UI/ViewModel/Domain/SubTaskViewModel.h"
#include <format>

CSubTaskViewModel::~CSubTaskViewModel()
{
}

void CSubTaskViewModel::BindToSource(std::weak_ptr<CEntity> InSource)
{
	CEntityViewModel::BindToSource(InSource);
}

void CSubTaskViewModel::UnbindFromSource()
{
	CEntityViewModel::UnbindFromSource();
}

std::string CSubTaskViewModel::GetInfo() const
{
	return std::format("[SubTask]: {}", CEntityViewModel::GetInfo());
}

SEntityMetrics CSubTaskViewModel::GetMetrics() const
{
	if (auto SourcePtr = Source.lock()) {
		return SourcePtr->GetMetrics();
	}

	return {};
}
