#pragma once

#include "TUI/UI/Components/ListView.h"
#include "TUI/UI/Views/ScheduledTaskInspectorViews.h"
#include <array>
#include <variant>

class CEntityViewModel;

struct SScheduledTaskListEntry {
	std::weak_ptr<CEntityViewModel> ViewModel;
	std::variant<CPeriodicTaskInspectorView, CDelayedTaskInspectorView> Inspector;
	std::function<ESchedulePolicy()> Policy;

	bool IsPeriodic() const { return std::holds_alternative<CPeriodicTaskInspectorView>(Inspector); }
	std::string TypeLabel() const;
};

class CScheduledTasksView : public ftxui::ComponentBase {
public:
	CScheduledTasksView();
	void SetItems(std::vector<SScheduledTaskListEntry> Entries);
	const SScheduledTaskListEntry* GetSelectedItem() const;

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	ftxui::Component ActiveChild() override;

	enum ETab { All, Periodic, Delayed, Count };
	int Tab = All;
	std::array<std::shared_ptr<TListView<SScheduledTaskListEntry>>, Count> Lists;
};
