#include "TUI/UI/PopUps/Views/ExitConfirmationPopUpView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <utility>

namespace {
class CExitContent : public ftxui::Node {
public:
	explicit CExitContent(ftxui::Element Content) : Node({std::move(Content)}) {}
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
}

CExitConfirmationPopUpView::CExitConfirmationPopUpView(std::vector<SSaveChangesEntry> Entries,
	std::function<void()> DiscardCallback, std::function<void()> SaveCallback)
	: IPopUpView({64, static_cast<int>(std::min<std::size_t>(Entries.size(), 10)) + 8}),
	  OnDiscard(std::move(DiscardCallback)), OnSaveAndClose(std::move(SaveCallback)),
	  List(ftxui::Make<TListView<SSaveChangesEntry>>()),
	  CancelButton({.Label = "Cancel", .OnPressed = [this] { Cancel(); }}),
	  DiscardButton({.Label = "Discard", .OnPressed = [this] { Discard(); }, .TextColor = TUITheme::STATUS_ERROR}),
	  SaveButton({.Label = "Save & Close", .OnPressed = [this] { SaveAndClose(); }, .TextColor = TUITheme::STATUS_COMPLETED})
{
	using namespace ftxui;
	SetEntries(std::move(Entries));
	List->SetRenderer([](const auto& Item, const SViewState& State) {
		auto Row = hbox({text("[" + Item.Data.Type + "]") | color(TUITheme::TEXT_SECONDARY) | size(WIDTH, EQUAL, 12),
			text(Item.Data.Title) | color(TUITheme::TEXT_PRIMARY) | xflex});
		return State.bSelected && State.bFocused ? TUITheme::Selected(std::move(Row)) : Row;
	});
	auto Buttons = Container::Horizontal({CancelButton.GetComponent(), DiscardButton.GetComponent(), SaveButton.GetComponent()});
	auto Controls = Container::Vertical({List, Buttons});
	Component = CatchEvent(Renderer(Controls, [this] { return Render(); }), [this](Event Input) {
		if (Input != Event::Escape) return false;
		Cancel();
		return true;
	});
}

ftxui::Component CExitConfirmationPopUpView::GetComponent() const { return Component; }
std::string CExitConfirmationPopUpView::GetTitle() const { return "Unsaved changes"; }

void CExitConfirmationPopUpView::OnOpen()
{
	bActive = true;
	CancelButton.GetComponent()->TakeFocus();
}

void CExitConfirmationPopUpView::OnClose() { bActive = false; }

void CExitConfirmationPopUpView::SetEntries(std::vector<SSaveChangesEntry> Entries)
{
	EntryCount = Entries.size();
	std::vector<TListItem<SSaveChangesEntry>> Items;
	Items.reserve(EntryCount);
	for (auto& Entry : Entries) Items.push_back({std::move(Entry)});
	List->SetItems(std::move(Items));
}

ftxui::Element CExitConfirmationPopUpView::Render() const
{
	using namespace ftxui;
	return std::make_shared<CExitContent>(vbox({
		text("You have unsaved changes."), text("Do you want to save them before closing?"),
		text("UNSAVED ENTITIES") | color(TUITheme::TEXT_SECONDARY),
		std::make_shared<CExitContent>(List->Render()) | flex,
		text(std::to_string(EntryCount) + (EntryCount == 1 ? " unsaved entity" : " unsaved entities")) | color(TUITheme::STATUS_ACTIVE),
		separator() | color(TUITheme::BORDER_DIM),
		hbox({filler(), CancelButton.GetComponent()->Render(), text(" "), DiscardButton.GetComponent()->Render(),
			text(" "), SaveButton.GetComponent()->Render()})
	}));
}

void CExitConfirmationPopUpView::Cancel()
{
	if (!bActive || bHandlingAction) return;
	bActive = false;
	const auto KeepAlive = weak_from_this().lock();
	RequestClose();
}

void CExitConfirmationPopUpView::Discard()
{
	if (!bActive || bHandlingAction) return;
	bActive = false;
	const auto KeepAlive = weak_from_this().lock();
	const auto Callback = OnDiscard;
	RequestClose();
	if (Callback) Callback();
}

void CExitConfirmationPopUpView::SaveAndClose()
{
	if (!bActive || std::exchange(bHandlingAction, true)) return;
	const auto KeepAlive = weak_from_this().lock();
	const auto Callback = OnSaveAndClose;
	// Failed saves keep this modal open for retry, Discard, or Cancel.
	if (Callback) Callback();
	bHandlingAction = false;
}
