#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/Domain/Workpace.h"

CWorkspaceViewModel::~CWorkspaceViewModel()
{
	
}

void CWorkspaceViewModel::BindToSource(CWorkspace* Source)
{
	if (Workspace) {
		UnbindFromSource();
	}

	Workspace = Source;
}

void CWorkspaceViewModel::UnbindFromSource()
{
	
}
