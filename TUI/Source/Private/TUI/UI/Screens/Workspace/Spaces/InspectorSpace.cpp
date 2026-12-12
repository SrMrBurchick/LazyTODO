#include "TUI/UI/Screens/Workspace/Spaces/InspectorSpace.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <utility>

namespace {

using namespace ftxui;

// Longest property label plus one column separating it from its value.
constexpr int InspectorLabelWidth = sizeof("Parent Task");

Element RenderTargetInfo(const SProjectTargetInfoViewData& Info)
{
	const auto Total = Info.Total ? std::to_string(*Info.Total) : "--";
	const auto Completed = Info.Completed ? std::to_string(*Info.Completed) : "--";
	const int MetricWidth = static_cast<int>(std::max({std::size_t{9}, Total.size(), Completed.size()}));
	auto Metric = [MetricWidth](const char* Label, const std::string& Value) {
		return hbox({text(" "), vbox({
			text(Label) | color(TUITheme::TEXT_SECONDARY) | size(WIDTH, GREATER_THAN, MetricWidth),
			text(Value) | color(TUITheme::TEXT_PRIMARY) | bold
		}) | xflex, text(" ")}) | bgcolor(TUITheme::BG_SURFACE) | xflex;
	};
	const float Progress = std::clamp(Info.Progress.value_or(0.0F), 0.0F, 1.0F);
	return vbox({
		text("Overview") | color(TUITheme::ACCENT_PRIMARY),
		hbox({Metric("TOTAL", Total), text(" "), Metric("COMPLETED", Completed)}),
		hbox({text("Progress") | color(TUITheme::TEXT_SECONDARY), filler(),
			text(Info.Progress ? std::to_string(static_cast<int>(Progress * 100)) + "%" : "--%")
				| color(TUITheme::TEXT_PRIMARY)}),
		gauge(Progress) | color(TUITheme::METRIC_HIGHLIGHT_COLOR) | bgcolor(TUITheme::PROGRESS_TRACK_BG)
	});
}

// Let the native VBox shrink the editor/preview before falling back to whole-Inspector scrolling.
class CInspectorBodyLayout : public Node {
public:
	CInspectorBodyLayout(Element Content, int MinimumHeight, std::shared_ptr<Box> Viewport)
		: Node({std::move(Content)}), MinimumHeight(MinimumHeight), Viewport(std::move(Viewport)) {}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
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
	int MinimumHeight;
	std::shared_ptr<Box> Viewport;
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
		TargetInfo = {};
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
	if (Model->GetType() == EEntityType::Project) {
		Rows.push_back(separator() | color(TUITheme::BORDER_DIM));
		Rows.push_back(RenderTargetInfo(TargetInfo));
	}
	const int PropertyRows = HasType(EEntityType::Project) ? 1 : HasType(EEntityType::SubTask) ? 4 : 3;
	// Breadcrumb, properties, separator, bordered editor label/text row, and optional Overview.
	const int MinimumHeight = 1 + PropertyRows + 1 + 4 + (HasType(EEntityType::Project) ? 6 : 0);
	auto Viewport = std::make_shared<Box>();
	return std::make_shared<CInspectorBodyLayout>(vbox(std::move(Rows)), MinimumHeight, Viewport)
		| vscroll_indicator | yframe | reflect(*Viewport) | yflex_shrink | xflex;
}
