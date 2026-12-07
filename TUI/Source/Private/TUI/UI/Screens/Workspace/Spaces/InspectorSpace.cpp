#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include <type_traits>
#include <utility>

void CInspectorSpace::SetItem(const SWorkspaceListEntry* Entry, std::string NewPath)
{
	Item = Entry ? std::optional(*Entry) : std::nullopt;
	Path = std::move(NewPath);
}

ftxui::Element CInspectorSpace::RenderBody()
{
	using namespace ftxui;

	if (!Item) {
		return text("<no selection>") | dim;
	}
	return std::visit([this](const auto& WeakModel) -> Element {
		const auto Model = WeakModel.lock();
		if (!Model) {
			return text("<unavailable>") | dim;
		}

		using TModel = typename decltype(Model)::element_type;
		const char* Type = "SubTask";
		if constexpr (std::is_same_v<TModel, CProjectViewModel>) {
			Type = "Project";
		} else if constexpr (std::is_same_v<TModel, CTaskViewModel>) {
			Type = "Task";
		}
		return vbox({
			paragraph(Path) | dim,
			separator(),
			text(Type) | dim,
			paragraph(Model->Title.GetData()) | bold,
			paragraph(Model->Description.GetData())
		});
	}, Item->ViewModel);
}
