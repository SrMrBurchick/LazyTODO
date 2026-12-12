#pragma once
#include "TUI/UI/Components/ListView.h"
enum class EOverviewDestination { Workspace, Calendar, MainMenu };
class CNavigationView : public ftxui::ComponentBase {
public:
	CNavigationView();
	std::function<void(EOverviewDestination)> OnNavigate;

private:
	ftxui::Element OnRender() override;
	std::shared_ptr<TListView<EOverviewDestination>> List;
};
