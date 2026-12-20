#pragma once
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"
#include "TUI/UI/Views/ProjectSelectionView.h"

struct SImportProjectsPreview {
	std::vector<std::string> ProjectTitles;
	std::size_t TaskCount = 0;
	std::size_t SubTaskCount = 0;
};

class CImportProjectsPopUpView : public IPopUpView {
public:
	CImportProjectsPopUpView();
	ftxui::Component GetComponent() const override { return Component; }
	std::string GetTitle() const override { return "Import Projects"; }
	std::function<std::optional<SImportProjectsPreview>(std::string)> OnImportPreviewRequested;
	std::function<void(std::string, std::vector<std::size_t>)> OnImportConfirmed;

private:
	ftxui::Element Render() const;
	void ResetPreview();
	void RequestPreview();
	void Confirm();

	std::shared_ptr<CProjectSelectionView> Projects;
	std::string Message;
	std::size_t ProjectCount = 0;
	std::size_t TaskCount = 0;
	std::size_t SubTaskCount = 0;
	CTextInputView Path;
	CButtonView BrowseButton;
	CButtonView PreviewButton;
	CButtonView CancelButton;
	CButtonView ImportButton;
	ftxui::Component Component;
};
