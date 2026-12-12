#include "Core/UI/ViewModel/Components/Base/ComponentViewModel.h"

CComponentViewModel::~CComponentViewModel()
{
	
}

void CComponentViewModel::BindToSource(IComponent* InSource)
{
	if (!Source) {
		UnbindFromSource();
	}

	Source = InSource;
}

void CComponentViewModel::UnbindFromSource()
{
	Source = nullptr;
}
