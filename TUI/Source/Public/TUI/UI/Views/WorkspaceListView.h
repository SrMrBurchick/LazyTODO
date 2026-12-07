#pragma once

#include <variant>
#include "TUI/UI/Components/ListView.h"

class CWorkspaceViewModel;
class CProjectViewModel;
class CTaskViewModel;
class CSubTaskViewModel;

using TWorkspaceViewModel = std::variant<
	std::weak_ptr<CProjectViewModel>,
	std::weak_ptr<CTaskViewModel>,
	std::weak_ptr<CSubTaskViewModel>>;

struct SWorkspaceListEntry {
	TWorkspaceViewModel ViewModel;
};

using TWorkspaceNavigationTarget = std::variant<
	std::monostate,
	std::weak_ptr<CProjectViewModel>,
	std::weak_ptr<CTaskViewModel>>;

class CWorkspaceListView : public ftxui::ComponentBase {
public:
	CWorkspaceListView();

	// The source must outlive the binding.
	void BindToSource(const CWorkspaceViewModel* Source);
	void UnbindFromSource();
	void Refresh();
	bool NavigateBack();

	// Borrows the current row until the list is rebuilt.
	const SWorkspaceListEntry* GetSelectedItem() const;
	void SetOnActivated(std::function<void(const SWorkspaceListEntry&)> Callback);

private:
	bool OnEvent(ftxui::Event Input) override;
	void ActivateSelection();
	static ftxui::Element RenderItem(const TListItem<SWorkspaceListEntry>& Item, const SViewState& State);

	const CWorkspaceViewModel* Workspace = nullptr;
	TWorkspaceNavigationTarget CurrentTarget;
	std::vector<TWorkspaceNavigationTarget> NavigationStack;
	std::shared_ptr<TListView<SWorkspaceListEntry>> ListView;
	std::function<void(const SWorkspaceListEntry&)> OnActivated;
};
