#include "TUI/UI/PopUps/Views/ImportProjectsPopUpView.h"
#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include "TUI/Utils/ApplicationPaths.h"
#include "ftxui/component/component.hpp"
#include <format>

CImportProjectsPopUpView::CImportProjectsPopUpView()
	: IPopUpView({std::min(62, ftxui::Terminal::Size().dimx), std::min(16, ftxui::Terminal::Size().dimy)}),
	  Projects(ftxui::Make<CProjectSelectionView>()),
	  Path({.Placeholder = "JSON file", .OnChanged = [this](const auto&) { ResetPreview(); }}),
	  BrowseButton({.Label = "Browse", .OnPressed = [this] {
		  if (auto File = CSystemDirectoryPicker::PickJsonFile(Path.GetValue())) {
			  Path.SetValue(std::move(*File));
			  RequestPreview();
		  }
	  }}),
	  PreviewButton({.Label = "Preview", .OnPressed = [this] { RequestPreview(); }}),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { RequestClose(); }}),
	  ImportButton({.Label = "Import", .OnPressed = [this] { Confirm(); }, .bEnabled = false})
{
	using namespace ftxui;
	Projects->OnChanged = [this] { ImportButton.SetEnabled(Projects->SelectedCount() > 0); };
	ResetPreview();
	Component = Renderer(Container::Vertical({
		Path.GetComponent(), BrowseButton.GetComponent(), PreviewButton.GetComponent(),
		Projects, CancelButton.GetComponent(), ImportButton.GetComponent()
	}), [this] { return Render(); });
}

void CImportProjectsPopUpView::ResetPreview()
{
	Message = "Select a JSON file to preview its contents.";
	if (ProjectCount) Projects->SetProjects({});
	ProjectCount = TaskCount = SubTaskCount = 0;
}

void CImportProjectsPopUpView::RequestPreview()
{
	ResetPreview();
	const auto& Source = Path.GetValue();
	std::error_code Error;
	if (Source.empty() || Source.contains('\0') || !std::filesystem::is_regular_file(ApplicationPaths::FromUtf8(Source), Error)) {
		Message = "Select an existing JSON file.";
		return;
	}
	auto Preview = OnImportPreviewRequested ? OnImportPreviewRequested(Source) : std::nullopt;
	if (!Preview) {
		Message = "Preview unavailable.";
		return;
	}
	ProjectCount = Preview->ProjectTitles.size();
	TaskCount = Preview->TaskCount;
	SubTaskCount = Preview->SubTaskCount;
	Message = "No projects in this file.";
	Projects->SetProjects(std::move(Preview->ProjectTitles));
}

void CImportProjectsPopUpView::Confirm()
{
	auto Callback = OnImportConfirmed;
	auto Source = Path.GetValue();
	auto Indices = Projects->GetSelectedIndices();
	RequestClose();
	if (Callback) Callback(std::move(Source), std::move(Indices));
}

ftxui::Element CImportProjectsPopUpView::Render() const
{
	using namespace ftxui;
	return vbox({
		TUITheme::Title(text("Source file")),
		hbox({Path.GetComponent()->Render() | notflex, text(" "), BrowseButton.GetComponent()->Render() | vcenter,
			text(" "), PreviewButton.GetComponent()->Render() | vcenter}),
		hbox({TUITheme::Title(text("Import preview")), filler(),
			TUITheme::Muted(text(ProjectCount ? "Space toggle" : ""))}),
		(ProjectCount ? Projects->Render() : TUITheme::Muted(text(Message))) | flex,
		TUITheme::Muted(text(std::format("Projects {}    Tasks {}    SubTasks {}", ProjectCount, TaskCount, SubTaskCount))),
		separator() | color(TUITheme::BORDER_DIM),
		hbox({filler(), CancelButton.GetComponent()->Render(), text("  "), ImportButton.GetComponent()->Render()})
	}) | borderEmpty;
}
