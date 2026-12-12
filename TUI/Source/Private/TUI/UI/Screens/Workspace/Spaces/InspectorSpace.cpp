#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <utility>

namespace {

using namespace ftxui;

// Longest property label plus one column separating it from its value.
constexpr int InspectorLabelWidth = sizeof("Parent Task");

std::string FormatPercentage(float Percentage)
{
	auto Value = std::format("{:.1f}", Percentage);
	if (Value.ends_with(".0")) {
		Value.resize(Value.size() - 2);
	}
	return Value + "%";
}

// Only terminal-cell allocation happens here; percentages come from Core.
class CSegmentedProgress : public Node {
public:
	explicit CSegmentedProgress(std::array<float, 3> Percentages) : Percentages(Percentages) {}
	void ComputeRequirement() override { requirement_.min_y = 1; }
	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		const int Width = std::max(0, Area.x_max - Area.x_min + 1);
		const std::array Colors{TUITheme::METRIC_COMPLETED, TUITheme::METRIC_IN_PROGRESS, TUITheme::METRIC_TODO};
		Elements Segments;
		float Cumulative = 0;
		int Used = 0;
		for (std::size_t Index = 0; Index < Percentages.size(); ++Index) {
			if (Percentages[Index] <= 0) {
				continue;
			}
			Cumulative += Percentages[Index];
			const bool Last = std::none_of(Percentages.begin() + Index + 1, Percentages.end(), [](float Value) { return Value > 0; });
			const int End = Last ? Width : std::clamp(static_cast<int>(std::lround(Width * Cumulative / 100.0f)), Used, Width);
			if (End > Used) {
				Segments.push_back(text(std::string(End - Used, ' ')) | bgcolor(Colors[Index]));
			}
			Used = End;
		}
		if (Segments.empty()) {
			Segments.push_back(text(std::string(Width, ' ')) | bgcolor(TUITheme::METRIC_EMPTY));
		}
		children_ = {hbox(std::move(Segments))};
		children_[0]->ComputeRequirement();
		children_[0]->SetBox(Area);
	}
private:
	std::array<float, 3> Percentages;
};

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
			Legend.push_back(text("● " + FormatPercentage(Percentages[Index]) + " " + Labels[Index]) | color(Colors[Index]));
		}
	}
	return vbox({
		text("Overview") | color(TUITheme::ACCENT_PRIMARY),
		flexbox({Pair(Metric("TOTAL", Metrics.TotalCount, TUITheme::TEXT_PRIMARY), Metric("DONE", Metrics.CompletedCount, Colors[0])),
			Pair(Metric("ACTIVE", Metrics.InProgressCount, Colors[1]), Metric("TODO", Metrics.TODOCount, Colors[2]))}, Config),
		hbox({text("Progress") | color(TUITheme::TEXT_SECONDARY), filler(),
			text(FormatPercentage(Percentages[0])) | color(TUITheme::TEXT_PRIMARY)}),
		std::make_shared<CSegmentedProgress>(Metrics.TotalCount > 0 ? Percentages : std::array<float, 3>{}),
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
	  ProjectInput({.Label = "Project:", .LabelWidth = InspectorLabelWidth, .OnSelectionChanged = [this](int) {
		  if (!bRefreshing) {
			  RefreshParentTasks();
		  }
	  }, .bCompact = true}),
	  ParentTaskInput({.Label = "Parent Task:", .LabelWidth = InspectorLabelWidth, .bCompact = true})
{
	Add(ftxui::Container::Vertical({
		TitleInput.GetComponent(),
		ftxui::Maybe(StateInput.GetComponent(), [this] { return !HasType(EEntityType::Project); }),
		ftxui::Maybe(ProjectInput.GetComponent(), [this] { return !HasType(EEntityType::Project); }),
		ftxui::Maybe(ParentTaskInput.GetComponent(), [this] { return HasType(EEntityType::SubTask); }),
		DescriptionInput.GetComponent()
	}, &FocusedField));
}

void CInspectorSpace::SetItem(const SWorkspaceListEntry* Entry, std::string NewPath, SInspectorRelationshipData Data)
{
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
	}
	std::vector<std::string> Projects{"Standalone"};
	int Selected = 0;
	for (const auto& Project : Relationships.Projects) {
		if (Relationships.ProjectId == Project.Id) {
			Selected = static_cast<int>(Projects.size());
		}
		Projects.push_back(Project.Name);
	}
	bRefreshing = true;
	ProjectInput.SetItems(std::move(Projects), Selected);
	bRefreshing = false;
	RefreshParentTasks(Relationships.ParentTaskId);
}

void CInspectorSpace::Refresh()
{
	if (auto Model = Item.lock(); Model && Model->HasSource()) {
		bRefreshing = true;
		TitleInput.SetValue(Model->Title.GetData());
		DescriptionInput.SetValue(Model->Description.GetData());
		if (!HasType(EEntityType::Project)) {
			StateInput.SetSelectedIndex(static_cast<int>(Model->State.GetData()));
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
	const char* Type = "";
	if (const auto Model = Item.lock(); Model && Model->HasSource()) {
		switch (Model->GetType()) {
		case EEntityType::Project: Type = "Project"; break;
		case EEntityType::Task: Type = "Task"; break;
		case EEntityType::SubTask: Type = "SubTask"; break;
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
	Elements Rows{
		TUITheme::Muted(text(Breadcrumb)) | xflex,
		TitleInput.GetComponent()->Render()
	};
	if (Model->GetType() != EEntityType::Project) {
		Rows.push_back(StateInput.GetComponent()->Render());
		Rows.push_back(ProjectInput.GetComponent()->Render());
		if (Model->GetType() == EEntityType::SubTask) {
			Rows.push_back(ParentTaskInput.GetComponent()->Render());
		}
	}
	Rows.push_back(separator() | color(TUITheme::BORDER_DIM));
	Rows.push_back(DescriptionInput.GetComponent()->Render());
	const bool bShowMetrics = Model->GetType() == EEntityType::Project || Model->GetType() == EEntityType::Task;
	Element Overview;
	if (bShowMetrics) {
		Overview = RenderMetrics(Model->GetMetrics());
		Rows.push_back(separator() | color(TUITheme::BORDER_DIM));
		Rows.push_back(Overview);
	}
	const int PropertyRows = HasType(EEntityType::Project) ? 1 : HasType(EEntityType::SubTask) ? 4 : 3;
	// Breadcrumb, properties, separator, bordered editor label/text row, and optional Overview.
	const int MinimumHeight = 1 + PropertyRows + 1 + 4;
	auto Viewport = std::make_shared<Box>();
	return std::make_shared<CInspectorBodyLayout>(vbox(std::move(Rows)), MinimumHeight, Viewport, Overview)
		| vscroll_indicator | yframe | reflect(*Viewport) | yflex_shrink | xflex;
}
