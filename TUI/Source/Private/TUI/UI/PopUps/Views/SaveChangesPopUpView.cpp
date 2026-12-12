#include "TUI/UI/PopUps/Views/SaveChangesPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <utility>

namespace {
// Let the host constrain the viewport without measuring the entire list.
class CBoundedContent : public ftxui::Node {
public:
	explicit CBoundedContent(ftxui::Element Content) : Node({std::move(Content)}) {}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		requirement_ = children_[0]->requirement();
		requirement_.min_x = 0;
		requirement_.min_y = 0;
	}
	void SetBox(ftxui::Box Box) override
	{
		Node::SetBox(Box);
		children_[0]->SetBox(Box);
	}
};
}

CSaveChangesPopUpView::CSaveChangesPopUpView(std::vector<SSaveChangesEntry> Entries, std::function<void()> Callback)
	: IPopUpView({64, static_cast<int>(std::min<std::size_t>(Entries.size(), 10)) + 8}),
	  EntryCount(Entries.size()), OnConfirmed(std::move(Callback)),
	  List(ftxui::Make<TListView<SSaveChangesEntry>>()),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { Finish(false); }}),
	  ConfirmButton({.Label = "Confirm", .OnPressed = [this] { Finish(true); }})
{
	using namespace ftxui;
	std::vector<TListItem<SSaveChangesEntry>> Items;
	Items.reserve(Entries.size());
	for (auto& Entry : Entries) {
		Items.push_back({std::move(Entry)});
	}
	List->SetItems(std::move(Items));
	List->SetRenderer([](const auto& Item, const SViewState& State) {
		auto Row = hbox({text(Item.Data.Type) | color(TUITheme::TEXT_SECONDARY) | size(WIDTH, EQUAL, 12),
			text(Item.Data.Title) | color(TUITheme::TEXT_PRIMARY) | xflex});
		return State.bSelected && State.bFocused ? TUITheme::Selected(std::move(Row)) : Row;
	});
	auto Buttons = Container::Horizontal({CancelButton.GetComponent(), ConfirmButton.GetComponent()});
	auto Controls = Container::Vertical({List, Buttons});
	Component = CatchEvent(Renderer(Controls, [this] { return Render(); }), [this](Event Input) {
		if (Input != Event::Escape) {
			return false;
		}
		Finish(false);
		return true;
	});
}

ftxui::Component CSaveChangesPopUpView::GetComponent() const { return Component; }
std::string CSaveChangesPopUpView::GetTitle() const { return "Save changes"; }

void CSaveChangesPopUpView::OnOpen()
{
	bAwaitingConfirmation = true;
	CancelButton.GetComponent()->TakeFocus();
}

void CSaveChangesPopUpView::OnClose() { bAwaitingConfirmation = false; }

ftxui::Element CSaveChangesPopUpView::Render() const
{
	using namespace ftxui;
	return std::make_shared<CBoundedContent>(vbox({
		text("The following entities have unsaved changes:") | color(TUITheme::TEXT_SECONDARY),
		hbox({text("TYPE") | size(WIDTH, EQUAL, 12), text("TITLE") | xflex}) | color(TUITheme::TEXT_SECONDARY),
		separator() | color(TUITheme::BORDER_DIM),
		std::make_shared<CBoundedContent>(List->Render()) | flex,
		text(std::to_string(EntryCount) + (EntryCount == 1 ? " modified entity" : " modified entities")) | color(TUITheme::STATUS_ACTIVE),
		separator() | color(TUITheme::BORDER_DIM),
		hbox({filler(), CancelButton.GetComponent()->Render(), text("  "), ConfirmButton.GetComponent()->Render()})
	}));
}

void CSaveChangesPopUpView::Finish(bool bConfirmed)
{
	if (!std::exchange(bAwaitingConfirmation, false)) {
		return;
	}
	const auto KeepAlive = weak_from_this().lock();
	const auto Callback = OnConfirmed;
	RequestClose();
	if (bConfirmed && Callback) {
		Callback();
	}
}
