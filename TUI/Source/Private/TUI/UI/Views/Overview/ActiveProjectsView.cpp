#include "TUI/UI/Views/Overview/ActiveProjectsView.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "TUI/UI/Components/MetricProgress.h"
#include "TUI/UI/Style/Icons.h"
#include "ftxui/component/component.hpp"
CActiveProjectsView::CActiveProjectsView() : List(ftxui::Make<TListView<std::pair<std::string, SEntityMetrics>>>())
{
	using namespace ftxui;
	List->SetRenderer([](const auto& Item, const SViewState& State) {
		const auto& [Title, Metrics] = Item.Data;
		auto Row =
			hbox({TUIIcons::Column(TUIIcons::Project, TUITheme::ACCENT_PRIMARY), text(Title) | xflex, text(" "), RenderMetricProgress(Metrics) | size(WIDTH, EQUAL, 12) | xflex_shrink,
				text(" "), text(FormatMetricPercentage(Metrics.GetCompletedPercentage())) | align_right | size(WIDTH, EQUAL, 6)});
		return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
	});
	Add(List);
}

void CActiveProjectsView::BindToSource(const CWorkspaceViewModel* NewSource)
{
	Source = NewSource;
}

ftxui::Element CActiveProjectsView::OnRender()
{
	using namespace ftxui;
	std::vector<TListItem<std::pair<std::string, SEntityMetrics>>> Items;
	if (Source) {
		for (const auto& Project : Source->Projects) {
			if (!Project || !Project->HasSource())
				continue;
			const auto Metrics = Project->GetMetrics();
			if (Metrics.InProgressCount > 0 || Metrics.TODOCount > 0)
				Items.push_back({{Project->Title.GetData(), Metrics}});
		}
	}
	List->SetItems(std::move(Items));
	auto Body =
		List->GetState().bEmpty ? paragraph("No active projects") | color(TUITheme::TEXT_MUTED) : List->Render();
	return window(text(" Active Projects ") | color(TUITheme::ACCENT_PRIMARY),
			   hbox({text(" "), std::move(Body) | flex, text(" ")}), LIGHT) |
		   color(Focused() ? TUITheme::BORDER_ACTIVE : TUITheme::BORDER_NORMAL) | bgcolor(TUITheme::BG_PANEL);
}
