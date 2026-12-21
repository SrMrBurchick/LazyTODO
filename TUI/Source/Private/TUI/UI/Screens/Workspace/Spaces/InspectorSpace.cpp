#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "TUI/UI/PopUps/Views/MoveEntityConfirmationPopUpView.h"
#include "TUI/UI/Components/MetricProgress.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace {

using namespace ftxui;

// Longest property label plus one column separating it from its value.
constexpr int InspectorLabelWidth = sizeof("Parent Task");

Element RenderMetrics(const SEntityMetrics& Metrics)
{
	const std::array Percentages{Metrics.GetCompletedPercentage(), Metrics.GetInProgressPercentage(), Metrics.GetTODOPercentage()};
	const std::array Colors{TUITheme::METRIC_COMPLETED, TUITheme::METRIC_IN_PROGRESS, TUITheme::METRIC_TODO};
	auto Metric = [](const char* Label, int Value, Color ValueColor) {
		return hbox({text(" "), vbox({
			text(Label) | color(TUITheme::TEXT_SECONDARY),
			text(std::to_string(Value)) | color(ValueColor) | bold
		}) | xflex, text(" ")}) | bgcolor(TUITheme::BG_SURFACE) | size(WIDTH, GREATER_THAN, 9) | xflex;
	};
	// Two equal pairs wrap together, giving four columns or two columns.
	auto Pair = [](Element Left, Element Right) {
		return hbox({std::move(Left), text(" "), std::move(Right)}) | size(WIDTH, GREATER_THAN, 19) | xflex;
	};
	FlexboxConfig Config;
	Config.justify_content = FlexboxConfig::JustifyContent::Stretch;
	Config.gap_x = 1;
	Elements Legend;
	const std::array Labels{"Done", "Active", "TODO"};
	for (std::size_t Index = 0; Index < Percentages.size(); ++Index) {
		if (Percentages[Index] > 0) {
			Legend.push_back(text("● " + FormatMetricPercentage(Percentages[Index]) + " " + Labels[Index]) | color(Colors[Index]));
		}
	}
	return vbox({
		text("Overview") | color(TUITheme::ACCENT_PRIMARY),
		flexbox({Pair(Metric("TOTAL", Metrics.TotalCount, TUITheme::TEXT_PRIMARY), Metric("DONE", Metrics.CompletedCount, Colors[0])),
			Pair(Metric("ACTIVE", Metrics.InProgressCount, Colors[1]), Metric("TODO", Metrics.TODOCount, Colors[2]))}, Config),
		hbox({text("Progress") | color(TUITheme::TEXT_SECONDARY), filler(),
			text(FormatMetricPercentage(Percentages[0])) | color(TUITheme::TEXT_PRIMARY)}),
		RenderMetricProgress(Metrics),
		Metrics.TotalCount > 0 ? flexbox(std::move(Legend), Config) : TUITheme::Muted(text("No tasks"))
	});
}

// Let the native VBox shrink the editor/preview before falling back to whole-Inspector scrolling.
class CInspectorBodyLayout : public Node {
public:
	CInspectorBodyLayout(Element Content, int BaseMinimumHeight, std::shared_ptr<Box> Viewport, Element Overview)
		: Node({std::move(Content)}), BaseMinimumHeight(BaseMinimumHeight), Viewport(std::move(Viewport)), Overview(std::move(Overview)) {}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		MinimumHeight = BaseMinimumHeight + (Overview ? 1 + Overview->requirement().min_y : 0);
		requirement_.min_y = std::min(requirement_.min_y, std::max(MinimumHeight, AvailableHeight));
		requirement_.focused.box.y_min = std::min(requirement_.focused.box.y_min, requirement_.min_y - 1);
		requirement_.focused.box.y_max = std::min(requirement_.focused.box.y_max, requirement_.min_y - 1);
	}
	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		const int Height = std::max(0, Viewport->y_max - Viewport->y_min + 1);
		bChanged = Height != AvailableHeight;
		AvailableHeight = Height;
		// Native yframe supplies an extra virtual row when overflowing. Do not grow the editor into it.
		Area.y_max = Area.y_min + std::max(MinimumHeight, AvailableHeight) - 1;
		children_[0]->SetBox(Area);
	}
	void Check(Status* State) override
	{
		Node::Check(State);
		State->need_iteration |= bChanged;
	}
private:
	int BaseMinimumHeight;
	int MinimumHeight = 0;
	std::shared_ptr<Box> Viewport;
	Element Overview;
	int AvailableHeight = 0;
	bool bChanged = false;
};

}

CInspectorSpace::CInspectorSpace()
	: TitleInput({.Label = "Title:", .LabelWidth = InspectorLabelWidth, .OnChanged = [this](const std::string& Value) {
		  if (auto Model = Item.lock(); !bRefreshing && Model && Model->HasSource() && Model->Title.GetData() != Value) {
			  Model->Title.SetData(Value);
			  if (Model->bIsDirty.GetData() && OnContentChanged) {
				  OnContentChanged();
			  }
		  }
	  }, .bCompact = true}),
	  DescriptionInput({.Label = "Description:", .Placeholder = "No description", .OnChanged = [this](const std::string& Value) {
		  if (auto Model = Item.lock(); !bRefreshing && Model && Model->HasSource() && Model->Description.GetData() != Value) {
			  Model->Description.SetData(Value);
			  if (Model->bIsDirty.GetData() && OnContentChanged) {
				  OnContentChanged();
			  }
		  }
	  }, .bCompact = true, .bMultiline = true, .bExpandOnInsert = true, .bContentBorder = true}),
	  StateInput({.Label = "State:", .Items = {"☐ Todo", "◐ In Progress", "✓ Completed"}, .LabelWidth = InspectorLabelWidth, .OnSelectionChanged = [this](int Index) {
		  if (auto Model = Item.lock(); !bRefreshing && Model && Model->HasSource() && !HasType(EEntityType::Project)) {
			  Model->State.SetData(static_cast<EEntityState>(Index));
			  if (Model->bIsDirty.GetData() && OnContentChanged) {
				  OnContentChanged();
			  }
		  }
	  }, .bCompact = true, .ItemColors = {TUITheme::STATUS_TODO, TUITheme::STATUS_ACTIVE, TUITheme::STATUS_COMPLETED}}),
	  PriorityInput({.Label = "Priority:", .Items = {"Normal", "High"}, .LabelWidth = InspectorLabelWidth, .OnSelectionChanged = [this](int Index) {
		  if (auto Model = Item.lock(); !bRefreshing && Model && Model->HasSource() && !HasType(EEntityType::Project)) {
			  const auto Priority = static_cast<EPriority>(Index);
			  if (Model->Priority.GetData() == Priority) return;
			  Model->Priority.SetData(Priority);
			  if (Model->bIsDirty.GetData() && OnContentChanged) {
				  OnContentChanged();
			  }
		  }
	  }, .bCompact = true, .ItemColors = {TUITheme::TEXT_PRIMARY, TUITheme::HIGH_PRIORITY_COLOR}, .bColorDropdownItems = true}),
	  PolicyInput({.Label = "Policy:", .LabelWidth = InspectorLabelWidth, .bEnabled = false, .bCompact = true}),
	  ProjectInput({.Label = "Project:", .LabelWidth = InspectorLabelWidth, .OnSelectionChanged = [this](int) {
		  if (!bRefreshing) {
			  if (HasType(EEntityType::Task)) {
				  RequestTaskMove();
			  } else {
				  RefreshParentTasks();
			  }
		  }
	  }, .bCompact = true}),
	  ParentTaskInput({.Label = "Parent Task:", .LabelWidth = InspectorLabelWidth, .bCompact = true,
		.OnSelectionConfirmed = [this](int) {
			if (!bRefreshing) RequestSubTaskMove();
		}})
{
	Add(ftxui::Container::Vertical({
		TitleInput.GetComponent(),
		ftxui::Maybe(StateInput.GetComponent(), [this] { return !HasType(EEntityType::Project); }),
		ftxui::Maybe(PriorityInput.GetComponent(), [this] { return !HasType(EEntityType::Project); }),
		ftxui::Maybe(ProjectInput.GetComponent(), [this] { return HasType(EEntityType::Task) || HasType(EEntityType::SubTask); }),
		ftxui::Maybe(ParentTaskInput.GetComponent(), [this] { return HasType(EEntityType::SubTask); }),
		DescriptionInput.GetComponent()
	}, &FocusedField));
}

void CInspectorSpace::SetScheduledItem(const SScheduledTaskListEntry* Entry)
{
	const auto Model = Entry ? Entry->ViewModel.lock() : nullptr;
	if (!Model || !Model->HasSource()) {
		SetItem(nullptr, {});
		return;
	}
	if (Model != Item.lock()) FocusedField = 0;
	ScheduledItem = *Entry;
	Item = Model;
	Path.clear();
	Relationships = {};
	Refresh();
}

void CInspectorSpace::SetItem(const SWorkspaceListEntry* Entry, std::string NewPath, SInspectorRelationshipData Data)
{
	ScheduledItem.reset();
	auto Model = Entry ? std::visit([](const auto& Weak) -> std::shared_ptr<CEntityViewModel> {
		return Weak.lock();
	}, Entry->ViewModel) : nullptr;
	if (Model && !Model->HasSource()) {
		Model.reset();
	}
	const bool bChanged = Model != Item.lock();
	Path = std::move(NewPath);
	if (!bChanged && Data == Relationships) {
		return;
	}

	Item = Model;
	Relationships = std::move(Data);
	if (bChanged) {
		Refresh();
		FocusedField = 0;
	} else {
		RestoreRelationships();
	}
}

void CInspectorSpace::RestoreRelationships()
{
	const bool bWasRefreshing = std::exchange(bRefreshing, true);
	std::vector<std::string> Projects{"Standalone"};
	int Selected = 0;
	for (const auto& Project : Relationships.Projects) {
		if (Relationships.ProjectId == Project.Id) {
			Selected = static_cast<int>(Projects.size());
		}
		Projects.push_back(Project.Name);
	}
	ProjectInput.SetItems(std::move(Projects), Selected);
	RefreshParentTasks(Relationships.ParentTaskId);
	bRefreshing = bWasRefreshing;
}

void CInspectorSpace::Refresh()
{
	if (auto Model = Item.lock(); Model && Model->HasSource()) {
		bRefreshing = true;
		TitleInput.SetValue(Model->Title.GetData());
		DescriptionInput.SetValue(Model->Description.GetData());
		if (!HasType(EEntityType::Project)) {
			StateInput.SetSelectedIndex(static_cast<int>(Model->State.GetData()));
			PriorityInput.SetSelectedIndex(static_cast<int>(Model->Priority.GetData()));
		}
		if (ScheduledItem) {
			// No writable policy property is available in Core yet.
			if (ScheduledItem->Policy) {
				PolicyInput.SetItems({"Skip", "Wait"}, static_cast<int>(ScheduledItem->Policy()));
			} else {
				PolicyInput.SetItems({"Unavailable"});
			}
		} else {
			RestoreRelationships();
		}
		bRefreshing = false;
	}
}

bool CInspectorSpace::HasType(EEntityType Type) const
{
	const auto Model = Item.lock();
	return Model && Model->HasSource() && Model->GetType() == Type;
}

std::optional<int> CInspectorSpace::GetSelectedProjectId() const
{
	const int Index = ProjectInput.GetSelectedIndex();
	if ((HasType(EEntityType::Task) || HasType(EEntityType::SubTask)) &&
		Index > 0 && static_cast<std::size_t>(Index) <= Relationships.Projects.size()) {
		return Relationships.Projects[Index - 1].Id;
	}
	return std::nullopt;
}

std::optional<int> CInspectorSpace::GetSelectedParentTaskId() const
{
	const int Index = ParentTaskInput.GetSelectedIndex();
	if (HasType(EEntityType::SubTask) && Index >= 0 && static_cast<std::size_t>(Index) < ParentTaskIds.size()) {
		return ParentTaskIds[Index];
	}
	return std::nullopt;
}

void CInspectorSpace::RefreshParentTasks(std::optional<int> ParentTaskId)
{
	const bool bWasRefreshing = std::exchange(bRefreshing, true);
	const auto ProjectId = GetSelectedProjectId();
	std::vector<std::string> Names;
	int Selected = 0;
	ParentTaskIds.clear();
	for (const auto& Task : Relationships.Tasks) {
		if (Task.ProjectId == ProjectId) {
			if (ParentTaskId == Task.Id) {
				Selected = static_cast<int>(Names.size());
			}
			Names.push_back(Task.Name);
			ParentTaskIds.push_back(Task.Id);
		}
	}
	ParentTaskInput.SetItems(std::move(Names), Selected);
	bRefreshing = bWasRefreshing;
}

std::string CInspectorSpace::ProjectName(int ProjectId) const
{
	if (ProjectId == -1) return "Standalone Tasks";
	const auto Project = std::ranges::find(Relationships.Projects, ProjectId, &SInspectorProjectOption::Id);
	return Project != Relationships.Projects.end() ? Project->Name : "Unavailable Project";
}

std::string CInspectorSpace::TaskPath(int TaskId) const
{
	const auto Task = std::ranges::find(Relationships.Tasks, TaskId, &SInspectorTaskOption::Id);
	return Task != Relationships.Tasks.end() ? ProjectName(Task->ProjectId.value_or(-1)) + " / " + Task->Name : "Unavailable Task";
}

void CInspectorSpace::RequestTaskMove()
{
	const auto Model = Item.lock();
	const auto Task = Model ? std::dynamic_pointer_cast<CTask>(Model->GetSource().lock()) : nullptr;
	if (!Task || Task->Id <= 0) {
		RestoreRelationships();
		return;
	}
	const int DestinationId = GetSelectedProjectId().value_or(-1);
	if (DestinationId == Task->ProjectId) return;
	SMoveEntityInfo Info{{Task->Id, EEntityType::Task}, DestinationId, Model->Title.GetData(),
		ProjectName(Task->ProjectId), ProjectName(DestinationId)};
	// Selection is a request, not a mutation. Reset before opening a modal, under the refresh guard.
	RestoreRelationships();
	if (OnMoveRequested) OnMoveRequested(std::move(Info));
}

void CInspectorSpace::RequestSubTaskMove()
{
	const auto Model = Item.lock();
	const auto SubTask = Model ? std::dynamic_pointer_cast<CSubTask>(Model->GetSource().lock()) : nullptr;
	const auto DestinationId = GetSelectedParentTaskId();
	if (!SubTask || SubTask->Id <= 0 || !DestinationId || *DestinationId <= 0 || *DestinationId == SubTask->ParentTaskId) return;
	SMoveEntityInfo Info{{SubTask->Id, EEntityType::SubTask}, *DestinationId, Model->Title.GetData(),
		TaskPath(SubTask->ParentTaskId), TaskPath(*DestinationId)};
	RestoreRelationships();
	if (OnMoveRequested) OnMoveRequested(std::move(Info));
}

bool CInspectorSpace::OnEvent(ftxui::Event Input)
{
	const auto Model = Item.lock();
	if (!Model || !Model->HasSource()) {
		return false;
	}
	// Single-line Title uses arrows to move between properties. Description keeps native multiline editing.
	if (FocusedField == 0 && (Input == ftxui::Event::ArrowUp || Input == ftxui::Event::ArrowDown)) {
		Input = Input == ftxui::Event::ArrowUp ? ftxui::Event::TabReverse : ftxui::Event::Tab;
	}

	return ComponentBase::OnEvent(Input);
}

ftxui::Element CInspectorSpace::OnRender()
{
	using namespace ftxui;
	const bool bFocused = Focused();
	auto Title = text(GetTitle()) | color(TUITheme::TODO_HEADER_FG);
	if (bFocused) {
		Title = std::move(Title) | bold;
	}
	std::string Type;
	if (const auto Model = Item.lock(); Model && Model->HasSource()) {
		switch (Model->GetType()) {
		case EEntityType::Project: Type = "Project"; break;
		case EEntityType::Task: Type = "Task"; break;
		case EEntityType::SubTask: Type = "SubTask"; break;
		case EEntityType::Scheduled:
			if (ScheduledItem) Type = ScheduledItem->TypeLabel();
			break;
		default: break;
		}
	}
	auto Header = hbox({std::move(Title) | xflex, text(Type) | color(TUITheme::TEXT_MUTED)});
	// Share one left column of padding; the existing scrollbar gutter supplies the right column.
	auto Body = hbox({text(""), RenderBody() | xflex});
	return vbox({std::move(Header), separator() | color(TUITheme::BORDER_DIM), std::move(Body) | yflex})
		| borderStyled(LIGHT, bFocused ? TUITheme::SELECTED_SECTION_COLOR : TUITheme::BORDER_NORMAL)
		| bgcolor(TUITheme::BG_PANEL);
}

ftxui::Element CInspectorSpace::RenderBody()
{
	using namespace ftxui;
	const auto Model = Item.lock();
	if (!Model || !Model->HasSource()) {
		return TUITheme::Muted(text("Select an entity to inspect")) | vscroll_indicator;
	}

	const auto& Title = TitleInput.GetValue();
	const auto Breadcrumb = HasType(EEntityType::Project)
		? (Path.empty() ? std::string{} : Path + " / ") + (Title.empty() ? "Unnamed entity" : Title)
		: Path;
	Elements Rows;
	if (!ScheduledItem) Rows.push_back(TUITheme::Muted(text(Breadcrumb)) | xflex);
	Rows.push_back(TitleInput.GetComponent()->Render());
	if (Model->GetType() != EEntityType::Project) {
		Rows.push_back(StateInput.GetComponent()->Render());
		Rows.push_back(PriorityInput.GetComponent()->Render());
		Rows.push_back(ScheduledItem ? PolicyInput.GetComponent()->Render() : ProjectInput.GetComponent()->Render());
		if (Model->GetType() == EEntityType::SubTask) {
			Rows.push_back(ParentTaskInput.GetComponent()->Render());
		}
	}
	const int HeaderRows = static_cast<int>(Rows.size());
	Rows.push_back(separator() | color(TUITheme::BORDER_DIM));
	Rows.push_back(DescriptionInput.GetComponent()->Render());
	const bool bShowMetrics = Model->GetType() == EEntityType::Project || Model->GetType() == EEntityType::Task;
	Element Overview;
	if (bShowMetrics || ScheduledItem) {
		Overview = ScheduledItem
			? std::visit([](const auto& View) { return View.Render(); }, ScheduledItem->Inspector)
			: RenderMetrics(Model->GetMetrics());
		Rows.push_back(separator() | color(TUITheme::BORDER_DIM));
		Rows.push_back(Overview);
	}
	// Breadcrumb, properties, separator, bordered editor label/text row, and optional Overview.
	const int MinimumHeight = HeaderRows + 1 + 4;
	auto Viewport = std::make_shared<Box>();
	return std::make_shared<CInspectorBodyLayout>(vbox(std::move(Rows)), MinimumHeight, Viewport, Overview)
		| vscroll_indicator | yframe | reflect(*Viewport) | yflex_shrink | xflex;
}
