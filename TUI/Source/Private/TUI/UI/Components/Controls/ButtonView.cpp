#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

CButtonView::CButtonView(SButtonViewParams Params)
	: State(std::make_shared<SButtonViewParams>(std::move(Params)))
{
	using namespace ftxui;

	auto Options = ButtonOption::Simple();
	Options.label = " " + State->Label + " ";
	Options.on_click = [WeakState = std::weak_ptr(State)] {
		if (const auto Current = WeakState.lock(); Current && Current->bEnabled && Current->OnPressed) {
			Current->OnPressed();
		}
	};
	Options.transform = [State = State](const EntryState& Entry) {
		auto Label = text(Entry.label);
		if (State->bEnabled && Entry.focused) {
			auto Selected = TUITheme::Selected(std::move(Label));
			return State->TextColor ? std::move(Selected) | color(*State->TextColor) : Selected;
		}
		return Label | bgcolor(TUITheme::BG_PANEL)
			| color(State->bEnabled ? State->TextColor.value_or(TUITheme::TEXT_PRIMARY) : TUITheme::TEXT_DISABLED);
	};
	Component = Button(std::move(Options));
}

ftxui::Component CButtonView::GetComponent() const
{
	return Component;
}

void CButtonView::SetEnabled(bool bEnabled)
{
	State->bEnabled = bEnabled;
}

bool CButtonView::IsEnabled() const
{
	return State->bEnabled;
}
