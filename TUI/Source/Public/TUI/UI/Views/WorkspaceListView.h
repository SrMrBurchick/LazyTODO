#pragma once

#include <optional>
#include <variant>
#include "TUI/UI/Components/ListView.h"
#include "TUI/UI/Views/WorkspaceContentRoot.h"

class CWorkspaceViewModel;
class CProjectViewModel;
class CTaskViewModel;
class CSubTaskViewModel;
class CEntityViewModel;

using TWorkspaceViewModel = std::variant<
	std::weak_ptr<CProjectViewModel>,
	std::weak_ptr<CTaskViewModel>,
	std::weak_ptr<CSubTaskViewModel>>;

struct SWorkspaceListEntry {
	TWorkspaceViewModel ViewModel;
	bool bStandalone = false;
};

struct SWorkspaceNavigationContext {
	EWorkspaceContentRoot Root;
	std::weak_ptr<CProjectViewModel> Project;
	std::weak_ptr<CTaskViewModel> ParentTask;
};

struct SWorkspaceEntityContext {
	TWorkspaceViewModel Entity;
	std::weak_ptr<CProjectViewModel> Project;
	std::weak_ptr<CTaskViewModel> ParentTask;
};

using TWorkspaceNavigationTarget = std::variant<
	std::monostate,
	std::weak_ptr<CProjectViewModel>,
	std::weak_ptr<CTaskViewModel>>;

class CWorkspaceListView : public ftxui::ComponentBase {
public:
	CWorkspaceListView();

	// The source must outlive the binding.
	void BindToSource(CWorkspaceViewModel* Source);
	void UnbindFromSource();
	void SetRoot(EWorkspaceContentRoot Root);
	void Refresh();
	bool NavigateBack();
	std::string GetScopePath() const;

	// Borrows the current row until the list is rebuilt.
	const SWorkspaceListEntry* GetSelectedItem() const;
	std::optional<SWorkspaceEntityContext> GetSelectedEntityContext() const;
	SWorkspaceNavigationContext GetNavigationContext() const;
	void SetOnActivated(std::function<void(const SWorkspaceListEntry&)> Callback);

protected:
	void SetCurrentTarget(TWorkspaceNavigationTarget InTarget);
	std::shared_ptr<CEntityViewModel> GetCurrentTargetViewModel() const;
private:
	bool OnEvent(ftxui::Event Input) override;
	void ActivateSelection();
	static ftxui::Element RenderItem(const TListItem<SWorkspaceListEntry>& Item, const SViewState& State);

	CWorkspaceViewModel* Workspace = nullptr;
	EWorkspaceContentRoot ContentRoot = EWorkspaceContentRoot::Home;
	TWorkspaceNavigationTarget CurrentTarget;
	std::vector<TWorkspaceNavigationTarget> NavigationStack;
	std::shared_ptr<TListView<SWorkspaceListEntry>> ListView;
	std::function<void(const SWorkspaceListEntry&)> OnActivated;
};
