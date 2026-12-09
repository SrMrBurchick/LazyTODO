#include "TUI/UI/PopUps/Views/DeleteEntityPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

namespace {

const char* EntityTypeToString(EEntityType Type)
{
	switch (Type) {
	case EEntityType::Project:
		return "Project";
	case EEntityType::Task:
		return "Task";
	case EEntityType::SubTask:
		return "SubTask";
	default:
		return "Entity";
	}
}

}

CDeleteEntityPopUpView::CDeleteEntityPopUpView(
	SDeleteEntityInfo NewEntity, std::function<void(const SDeleteEntityInfo&)> Callback)
	: IPopUpView({56, 16}),
	  Entity(std::move(NewEntity)),
	  OnConfirmed(std::move(Callback)),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { RequestClose(); }}),
	  DeleteButton({.Label = "Delete", .OnPressed = [this] { ConfirmDelete(); }})
{
	using namespace ftxui;

	auto Buttons = Container::Horizontal({CancelButton.GetComponent(), DeleteButton.GetComponent()});
	Component = Renderer(Buttons, [this] { return Render(); });
}

ftxui::Component CDeleteEntityPopUpView::GetComponent() const
{
	return Component;
}

std::string CDeleteEntityPopUpView::GetTitle() const
{
	return std::string("Delete ") + EntityTypeToString(Entity.Target.Type);
}

void CDeleteEntityPopUpView::OnOpen()
{
	bAwaitingConfirmation = true;
	CancelButton.GetComponent()->TakeFocus();
}

void CDeleteEntityPopUpView::OnClose()
{
	bAwaitingConfirmation = false;
}

ftxui::Element CDeleteEntityPopUpView::Render() const
{
	using namespace ftxui;

	auto Row = [](const char* Label, const std::string& Value, int MaxLines) {
		return hbox({
			text(Label) | color(TUITheme::PROPERTY_LABEL_COLOR) | size(WIDTH, EQUAL, 13),
			paragraph(Value) | color(TUITheme::TEXT_PRIMARY) | size(HEIGHT, LESS_THAN, MaxLines) | xflex
		});
	};

	Elements Rows{
		paragraph("Are you sure you want to delete this item?") | color(TUITheme::TEXT_PRIMARY),
		text(""),
		Row("Name:", Entity.Name.empty() ? "-" : Entity.Name, 2)
	};
	const auto Type = Entity.Target.Type;
	if (Type == EEntityType::SubTask && Entity.ParentTaskName && !Entity.ParentTaskName->empty()) {
		Rows.push_back(Row("Parent Task:", *Entity.ParentTaskName, 1));
	}
	if ((Type == EEntityType::Task || Type == EEntityType::SubTask) &&
		Entity.ProjectName && !Entity.ProjectName->empty()) {
		Rows.push_back(Row("Project:", *Entity.ProjectName, 1));
	}
	if (!Entity.Description.empty()) {
		Rows.push_back(Row("Description:", Entity.Description, 3));
	}
	if (Type == EEntityType::Project) {
		Rows.push_back(Row("Tasks:", std::to_string(Entity.TaskCount), 1));
	}
	if (Type == EEntityType::Task || Type == EEntityType::Project) {
		Rows.push_back(Row("SubTasks:", std::to_string(Entity.SubTaskCount), 1));
	}

	const auto SubTasks = std::to_string(Entity.SubTaskCount) + (Entity.SubTaskCount == 1 ? " subtask." : " subtasks.");
	std::string Cascade;
	if (Type == EEntityType::Project && (Entity.TaskCount > 0 || Entity.SubTaskCount > 0)) {
		Cascade = std::to_string(Entity.TaskCount) + (Entity.TaskCount == 1 ? " task and " : " tasks and ") + SubTasks;
	} else if (Type == EEntityType::Task && Entity.SubTaskCount > 0) {
		Cascade = SubTasks;
	}
	if (!Cascade.empty()) {
		Rows.push_back(text(""));
		Rows.push_back(vbox({
			text(Type == EEntityType::Project ? "Deleting this project will also delete" : "Deleting this task will also delete"),
			text(Cascade)
		}) | color(TUITheme::STATUS_ERROR));
	}

	Rows.push_back(filler());
	Rows.push_back(hbox({CancelButton.GetComponent()->Render(), text("  "), DeleteButton.GetComponent()->Render()}) | hcenter);
	return vbox(std::move(Rows));
}

void CDeleteEntityPopUpView::ConfirmDelete()
{
	if (!std::exchange(bAwaitingConfirmation, false)) {
		return;
	}
	const auto KeepAlive = weak_from_this().lock();
	if (OnConfirmed) {
		OnConfirmed(Entity);
	}
	RequestClose();
}
