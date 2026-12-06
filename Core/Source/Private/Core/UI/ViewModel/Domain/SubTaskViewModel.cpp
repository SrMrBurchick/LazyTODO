#include "Core/UI/ViewModel/Domain/SubTaskViewModel.h"

CSubTaskViewModel::~CSubTaskViewModel()
{
	UnbindFromSource();
}

void CSubTaskViewModel::BindToSource(std::weak_ptr<CEntity>& InSource)
{
	CEntityViewModel::BindToSource(InSource);
}

void CSubTaskViewModel::UnbindFromSource()
{
	CEntityViewModel::UnbindFromSource();
}
