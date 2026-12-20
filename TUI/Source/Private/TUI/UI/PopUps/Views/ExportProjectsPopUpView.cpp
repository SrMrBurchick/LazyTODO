#include "TUI/UI/PopUps/Views/ExportProjectsPopUpView.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "TUI/UI/Platform/FileDialog/SystemDirectoryPicker.h"
#include "ftxui/component/component.hpp"
#include <format>

CExportProjectsPopUpView::CExportProjectsPopUpView(const CWorkspaceViewModel& Workspace, std::optional<int> SelectedProjectId)
	: IPopUpView({std::min(62, ftxui::Terminal::Size().dimx), std::min(18, ftxui::Terminal::Size().dimy)}),
	  Projects(ftxui::Make<CProjectSelectionView>()),
	  Path({.Placeholder = "LazyTODO.json", .OnChanged = [this](const auto&) { UpdateExport(); }}),
	  BrowseButton({.Label = "Browse", .OnPressed = [this] {
		  if (auto File = CSystemDirectoryPicker::SaveJsonFile(Path.GetValue())) Path.SetValue(std::move(*File));
	  }}),
	  SelectAllButton({.Label = "Select All", .OnPressed = [this] { Projects->SelectAll(true); }}),
	  ClearAllButton({.Label = "Clear All", .OnPressed = [this] { Projects->SelectAll(false); }}),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { RequestClose(); }}),
	  ExportButton({.Label = "Export", .OnPressed = [this] { Export(); }, .bEnabled = false})
{
	using namespace ftxui;
	std::vector<std::string> Titles;
	std::optional<std::size_t> Initial;
	for (const auto& Project : Workspace.Projects) {
		const auto Source = Project ? Project->GetSource().lock() : nullptr;
		if (!Source || Source->Id < 0) continue;
		if (SelectedProjectId == Source->Id) Initial = Titles.size();
		ProjectIds.push_back(Source->Id);
		Titles.push_back(Project->Title.GetData());
	}
	Projects->SetProjects(std::move(Titles), Initial);
	Projects->OnChanged = [this] { UpdateExport(); };
	Path.SetValue("LazyTODO.json");
	Component = Renderer(Container::Vertical({
		Path.GetComponent(), BrowseButton.GetComponent(), Projects,
		SelectAllButton.GetComponent(), ClearAllButton.GetComponent(),
		CancelButton.GetComponent(), ExportButton.GetComponent()
	}), [this] { return Render(); });
}

void CExportProjectsPopUpView::UpdateExport()
{
	const auto& Destination = Path.GetValue();
	ExportButton.SetEnabled(Projects->SelectedCount() > 0 && !Destination.contains('\0')
		&& Destination.find_first_not_of(" \t\r\n") != std::string::npos);
}

void CExportProjectsPopUpView::Export()
{
	std::vector<int> Selected;
	for (auto Index : Projects->GetSelectedIndices()) Selected.push_back(ProjectIds[Index]);
	auto Callback = OnExportRequested;
	auto Destination = Path.GetValue();
	RequestClose();
	if (Callback) Callback(std::move(Destination), std::move(Selected));
}

ftxui::Element CExportProjectsPopUpView::Render() const
{
	using namespace ftxui;
	return vbox({
		TUITheme::Title(text("Destination file")),
		hbox({Path.GetComponent()->Render() | notflex, text(" "), BrowseButton.GetComponent()->Render() | vcenter}),
		hbox({TUITheme::Title(text("Projects")), filler(), TUITheme::Muted(text("Space toggle"))}),
		Projects->Render() | flex,
		hbox({SelectAllButton.GetComponent()->Render(), text(" "), ClearAllButton.GetComponent()->Render(),
			filler(), TUITheme::Muted(text(std::format("{} of {} selected", Projects->SelectedCount(), ProjectIds.size())))}),
		separator() | color(TUITheme::BORDER_DIM),
		hbox({filler(), CancelButton.GetComponent()->Render(), text("  "), ExportButton.GetComponent()->Render()})
	}) | borderEmpty;
}
