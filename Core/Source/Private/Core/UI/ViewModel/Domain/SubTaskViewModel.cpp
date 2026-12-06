#include "Core/UI/ViewModel/Domain/SubTaskViewModel.h"
#include <format>

CSubTaskViewModel::~CSubTaskViewModel()
{
	UnbindFromSource();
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

