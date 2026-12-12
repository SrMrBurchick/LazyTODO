#pragma once
#include "Core/Domain/Types.h"
#include "TUI/UI/Components/ListView.h"
#include <utility>
class CWorkspaceViewModel;
class CActiveProjectsView : public ftxui::ComponentBase {
public:
	CActiveProjectsView();
	// The Workspace ViewModel must outlive this binding.
	void BindToSource(const CWorkspaceViewModel* Source);

private:
	ftxui::Element OnRender() override;
	const CWorkspaceViewModel* Source = nullptr;
	std::shared_ptr<TListView<std::pair<std::string, SEntityMetrics>>> List;
};
