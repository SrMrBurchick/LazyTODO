#pragma once

#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"
#include "TUI/UI/Views/WorkspaceListView.h"

class CScheduledTasksView;
struct SScheduledTaskListEntry;

class CContentSpace : public ISpace {
public:
	CContentSpace();
	std::function<void()> OnSelectionChanged;

	void BindToSource(CWorkspaceViewModel* Source);
	void UnbindFromSource();
	void SetRoot(EWorkspaceContentRoot Root);
	bool IsScheduled() const { return ActiveView == Scheduled; }
	const SScheduledTaskListEntry* GetScheduledItem() const;
	const SWorkspaceListEntry* GetSelectedItem() const;
	std::optional<SWorkspaceEntityContext> GetSelectedEntityContext() const;
	SWorkspaceNavigationContext GetNavigationContext() const;
	std::string GetScopePath() const;

	virtual void Refresh() override;

private:
	const char* GetTitle() const override { return "Content"; }
	bool OnEvent(ftxui::Event Input) override;

	enum { Ordinary, Scheduled };
	int ActiveView = Ordinary;
	std::shared_ptr<CWorkspaceListView> ListView;
	std::shared_ptr<CScheduledTasksView> ScheduledView;
};
