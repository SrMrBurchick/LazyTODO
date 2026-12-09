#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include <type_traits>
#include <utility>

void CInspectorSpace::SetItem(const SWorkspaceListEntry* Entry, std::string NewPath)
{
	Item = Entry ? std::optional(*Entry) : std::nullopt;
	Path = std::move(NewPath);
}

void CInspectorSpace::Refresh()
{
	
}

ftxui::Element CInspectorSpace::RenderBody()
{
	using namespace ftxui;

	if (!Item) {
		return TUITheme::Muted(text("<no selection>"));
	}
	return std::visit([this](const auto& WeakModel) -> Element {
		const auto Model = WeakModel.lock();
		if (!Model) {
			return TUITheme::Muted(text("<unavailable>"));
		}

		using TModel = typename decltype(Model)::element_type;
		const char* Type = "SubTask";
		if constexpr (std::is_same_v<TModel, CProjectViewModel>) {
			Type = "Project";
		} else if constexpr (std::is_same_v<TModel, CTaskViewModel>) {
			Type = "Task";
		}
		return vbox({
			TUITheme::Muted(paragraph(Path)),
			separator() | color(TUITheme::BORDER_DIM),
			TUITheme::Muted(text(Type)),
			TUITheme::Title(paragraph(Model->Title.GetData())),
			paragraph(Model->Description.GetData()) | color(TUITheme::DESCRIPTION_FG_COLOR)
		}) | bgcolor(TUITheme::BG_SURFACE);
	}, Item->ViewModel);
}
