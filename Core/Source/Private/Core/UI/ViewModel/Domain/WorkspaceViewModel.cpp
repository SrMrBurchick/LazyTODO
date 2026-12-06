#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/Domain/Workpace.h"

CWorkspaceViewModel::~CWorkspaceViewModel()
{
	
}

void CWorkspaceViewModel::BindToSource(std::weak_ptr<CWorkspace>& Source)
{
	Workspace = Source;
}

void CWorkspaceViewModel::UnbindFromSource()
{
	
}
