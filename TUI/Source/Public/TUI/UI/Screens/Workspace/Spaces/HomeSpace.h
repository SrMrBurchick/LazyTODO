#pragma once

#include "TUI/UI/Components/ListView.h"
#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"
#include "TUI/UI/Views/WorkspaceContentRoot.h"

class CHomeSpace : public ISpace {
public:
	CHomeSpace();
	std::function<void(EWorkspaceContentRoot)> OnSelectionChanged;

	EWorkspaceContentRoot GetSelectedRoot() const;
	static const char* GetRootLabel(EWorkspaceContentRoot Root);
	virtual void Refresh() override;

private:
	const char* GetTitle() const override { return "Spaces"; }

	std::shared_ptr<TListView<EWorkspaceContentRoot>> ListView;
};
