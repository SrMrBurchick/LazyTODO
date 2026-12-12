#include "TUI/UI/PopUps/Views/MoveEntityConfirmationPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <utility>

namespace {
// Long labels must not enlarge the modal's framed viewport.
class CMoveContent : public ftxui::Node {
public:
	explicit CMoveContent(ftxui::Element Content) : Node({std::move(Content)})
	{
	}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		requirement_ = children_[0]->requirement();
		requirement_.min_x = requirement_.min_y = 0;
	}
	void SetBox(ftxui::Box Area) override
	{
		Node::SetBox(Area);
		children_[0]->SetBox(Area);
	}
};
} // namespace

CMoveEntityConfirmationPopUpView::CMoveEntityConfirmationPopUpView(
	SMoveEntityInfo NewInfo, std::function<void()> Callback)
	: IPopUpView({58, 12}), Info(std::move(NewInfo)), OnConfirmed(std::move(Callback)),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { Finish(false); }}),
	  ConfirmButton({.Label = "Confirm", .OnPressed = [this] { Finish(true); }})
{
	using namespace ftxui;
	auto Buttons = Container::Horizontal({CancelButton.GetComponent(), ConfirmButton.GetComponent()});
	Component = CatchEvent(Renderer(Buttons, [this] { return Render(); }), [this](Event Input) {
		if (Input != Event::Escape)
			return false;
		Finish(false);
		return true;
	});
}

ftxui::Component CMoveEntityConfirmationPopUpView::GetComponent() const
{
	return Component;
}

std::string CMoveEntityConfirmationPopUpView::GetTitle() const
{
	return Info.Target.Type == EEntityType::Task ? "Move Task" : "Move SubTask";
}

void CMoveEntityConfirmationPopUpView::OnOpen()
{
	bAwaitingConfirmation = true;
	CancelButton.GetComponent()->TakeFocus();
}

void CMoveEntityConfirmationPopUpView::OnClose()
{
	bAwaitingConfirmation = false;
}

ftxui::Element CMoveEntityConfirmationPopUpView::Render() const
{
	using namespace ftxui;
	const bool bTask = Info.Target.Type == EEntityType::Task;
	auto Row = [](const char* Label, const std::string& Value) {
		return hbox({text(Label) | color(TUITheme::TEXT_SECONDARY) | size(WIDTH, EQUAL, 9),
			text(Value) | color(TUITheme::TEXT_PRIMARY) | xflex});
	};
	return std::make_shared<CMoveContent>(vbox({text(bTask ? "Are you sure you want to move this task?"
														   : "Are you sure you want to move this subtask?"),
		text(""), Row(bTask ? "Task:" : "SubTask:", Info.Name), Row("From:", Info.From), Row("To:", Info.To),
		text(bTask ? "All subtasks will be moved along with this task." : "") | color(TUITheme::TEXT_MUTED), filler(),
		separator() | color(TUITheme::BORDER_DIM),
		hbox({filler(), CancelButton.GetComponent()->Render(), text("  "), ConfirmButton.GetComponent()->Render()})}));
}

void CMoveEntityConfirmationPopUpView::Finish(bool bConfirmed)
{
	if (!std::exchange(bAwaitingConfirmation, false))
		return;
	const auto KeepAlive = weak_from_this().lock();
	const auto Callback = OnConfirmed;
	RequestClose();
	if (bConfirmed && Callback)
		Callback();
}
