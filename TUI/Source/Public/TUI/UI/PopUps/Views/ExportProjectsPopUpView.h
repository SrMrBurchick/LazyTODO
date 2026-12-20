#pragma once
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"
#include "TUI/UI/Views/ProjectSelectionView.h"

class CWorkspaceViewModel;

class CExportProjectsPopUpView : public IPopUpView {
public:
	CExportProjectsPopUpView(const CWorkspaceViewModel& Workspace, std::optional<int> SelectedProjectId);
	ftxui::Component GetComponent() const override { return Component; }
	std::string GetTitle() const override { return "Export Projects"; }
	std::function<void(std::string, std::vector<int>)> OnExportRequested;

private:
	ftxui::Element Render() const;
	void UpdateExport();
	void Export();

	std::vector<int> ProjectIds;
	std::shared_ptr<CProjectSelectionView> Projects;
	CTextInputView Path;
	CButtonView BrowseButton;
	CButtonView SelectAllButton;
	CButtonView ClearAllButton;
	CButtonView CancelButton;
	CButtonView ExportButton;
	ftxui::Component Component;
};
