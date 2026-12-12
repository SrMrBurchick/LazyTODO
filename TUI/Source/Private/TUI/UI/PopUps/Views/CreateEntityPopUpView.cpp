#include "TUI/UI/PopUps/Views/CreateEntityPopUpView.h"
#include "Core/Domain/Project.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace {

constexpr std::array EntityTypes{EEntityType::Project, EEntityType::Task, EEntityType::SubTask};

int TypeIndex(std::optional<EEntityType> Type)
{
	const auto Match = std::ranges::find(EntityTypes, Type.value_or(EEntityType::Project));
	return Match == EntityTypes.end() ? 0 : static_cast<int>(Match - EntityTypes.begin());
}

std::vector<std::string> ProjectLabels(const SCreateEntityData& Data)
{
	std::vector<std::string> Labels{"Standalone"};
	for (const auto& Project : Data.Projects) {
		Labels.push_back(Project.Name);
	}
	return Labels;
}

int ProjectIndex(const SCreateEntityData& Data, std::optional<int> ProjectId)
{
	if (ProjectId) {
		const auto Match = std::ranges::find(Data.Projects, *ProjectId, &SCreateProjectOption::Id);
		if (Match != Data.Projects.end()) {
			return static_cast<int>(Match - Data.Projects.begin()) + 1;
		}
	}
	return 0;
}

}

CCreateEntityPopUpView::CCreateEntityPopUpView(SCreateEntityData NewData, SCreateEntityContext Context)
	: IPopUpView({56, 23}),
	  Data(std::move(NewData)),
	  TypeInput({
		  .Label = "Type:", .Items = {"Project", "Task", "SubTask"}, .LabelWidth = 14,
		  .SelectedIndex = TypeIndex(Context.InitialType),
		  .OnSelectionChanged = [this](int) { Error.clear(); }
	  }),
	  TitleInput({.Label = "Title:", .LabelWidth = 14}),
	  DescriptionInput({.Label = "Description:", .LabelWidth = 14}),
	  ProjectInput({
		  .Label = "Project:", .Items = ProjectLabels(Data), .LabelWidth = 14,
		  .SelectedIndex = ProjectIndex(Data, Context.ProjectId),
		  .OnSelectionChanged = [this](int) { RefreshTasks(); }
	  }),
	  TaskInput({.Label = "Task:", .LabelWidth = 14, .OnSelectionChanged = [this](int) { Error.clear(); }}),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { RequestClose(); }}),
	  CreateButton({.Label = "Create", .OnPressed = [this] { CreateEntity(); }})
{
	using namespace ftxui;
	RefreshTasks(Context.ParentTaskId);
	ProjectField = Maybe(ProjectInput.GetComponent(), [this] { return GetEntityType() != EEntityType::Project; });
	TaskField = Maybe(TaskInput.GetComponent(), [this] { return GetEntityType() == EEntityType::SubTask; });
	auto Controls = Container::Vertical({
		TypeInput.GetComponent(), TitleInput.GetComponent(), DescriptionInput.GetComponent(),
		ProjectField, TaskField, CancelButton.GetComponent(), CreateButton.GetComponent()
	});
	Component = Renderer(Controls, [this] { return Render(); });
}

ftxui::Component CCreateEntityPopUpView::GetComponent() const { return Component; }
std::string CCreateEntityPopUpView::GetTitle() const { return "Create Entity"; }

void CCreateEntityPopUpView::OnOpen()
{
	bAcceptingInput = true;
	CancelButton.GetComponent()->TakeFocus();
}

void CCreateEntityPopUpView::OnClose()
{
	bAcceptingInput = false;
}

EEntityType CCreateEntityPopUpView::GetEntityType() const
{
	return EntityTypes[TypeInput.GetSelectedIndex()];
}

std::optional<int> CCreateEntityPopUpView::GetProjectId() const
{
	const int Index = ProjectInput.GetSelectedIndex();
	if (Index <= 0) {
		return std::nullopt;
	}
	return Data.Projects[Index - 1].Id;
}

void CCreateEntityPopUpView::RefreshTasks(std::optional<int> ParentTaskId)
{
	const auto ProjectId = GetProjectId();
	std::vector<std::string> Labels;
	FilteredTaskIds.clear();
	int Selected = 0;
	for (const auto& Task : Data.Tasks) {
		if (Task.ProjectId == ProjectId && Task.Id > 0) {
			if (ParentTaskId == Task.Id) {
				Selected = static_cast<int>(Labels.size());
			}
			Labels.push_back(Task.Name);
			FilteredTaskIds.push_back(Task.Id);
		}
	}
	TaskInput.SetItems(std::move(Labels), Selected);
	Error.clear();
}

ftxui::Element CCreateEntityPopUpView::Render() const
{
	using namespace ftxui;
	return vbox({
		TypeInput.GetComponent()->Render(),
		TitleInput.GetComponent()->Render(),
		DescriptionInput.GetComponent()->Render(),
		ProjectField->Render(), TaskField->Render(),
		text(Error) | color(TUITheme::STATUS_ERROR),
		filler(),
		hbox({CancelButton.GetComponent()->Render(), text("  "), CreateButton.GetComponent()->Render()}) | hcenter
	});
}

void CCreateEntityPopUpView::CreateEntity()
{
	if (!bAcceptingInput) {
		return;
	}
	if (TitleInput.GetValue().find_first_not_of(" \t\r\n") == std::string::npos) {
		Error = "Enter a title.";
		return;
	}

	std::unique_ptr<CEntity> Entity;
	switch (GetEntityType()) {
	case EEntityType::Project:
		Entity = std::make_unique<CProject>();
		break;
	case EEntityType::Task: {
		auto Task = std::make_unique<CTask>();
		if (const auto ProjectId = GetProjectId()) {
			Task->ProjectId = *ProjectId;
		}
		Entity = std::move(Task);
		break;
	}
	case EEntityType::SubTask: {
		const int Index = TaskInput.GetSelectedIndex();
		if (Index < 0 || static_cast<std::size_t>(Index) >= FilteredTaskIds.size()) {
			Error = "Select a parent task.";
			return;
		}
		auto Task = std::make_unique<CSubTask>();
		Task->ParentTaskId = FilteredTaskIds[Index];
		Entity = std::move(Task);
		break;
	}
	default:
		return;
	}
	Entity->Name = TitleInput.GetValue();
	Entity->Description = DescriptionInput.GetValue();
	bAcceptingInput = false;
	const auto KeepAlive = weak_from_this().lock();
	if (auto Callback = OnConfirmed) {
		Callback(Entity.get());
	}
	RequestClose();
}
