#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>

struct CTextInputView::SState {
	std::string Value;
	int Cursor = 0;
	STextInputViewParams Params;
};

CTextInputView::CTextInputView(STextInputViewParams Params)
	: State(std::make_shared<SState>())
{
	using namespace ftxui;

	State->Params = std::move(Params);
	InputOption Options;
	Options.content = &State->Value;
	Options.cursor_position = &State->Cursor;
	Options.placeholder = std::move(State->Params.Placeholder);
	Options.password = State->Params.bPassword;
	Options.multiline = false;
	Options.on_change = [WeakState = std::weak_ptr(State)] {
		if (const auto Current = WeakState.lock(); Current && Current->Params.OnChanged) {
			Current->Params.OnChanged(Current->Value);
		}
	};
	Options.on_enter = [WeakState = std::weak_ptr(State)] {
		if (const auto Current = WeakState.lock(); Current && Current->Params.OnSubmitted) {
			Current->Params.OnSubmitted(Current->Value);
		}
	};
	Options.transform = [State = State](InputState Input) {
		auto Field = std::move(Input.element)
			| color(Input.is_placeholder ? TUITheme::PROPERTY_READ_ONLY_COLOR : TUITheme::PROPERTY_VALUE_COLOR)
			| bgcolor(TUITheme::PROPERTY_BG)
			| borderStyled(LIGHT, Input.focused ? TUITheme::PROPERTY_SELECTED_BORDER_COLOR : TUITheme::PROPERTY_BORDER_COLOR)
			| size(WIDTH, EQUAL, 28);
		if (State->Params.Label.empty()) {
			return Field;
		}
		return hbox({
			text(State->Params.Label) | color(TUITheme::PROPERTY_LABEL_COLOR)
				| size(WIDTH, EQUAL, State->Params.LabelWidth) | vcenter,
			std::move(Field)
		});
	};
	Component = Input(std::move(Options));
}

ftxui::Component CTextInputView::GetComponent() const
{
	return Component;
}

const std::string& CTextInputView::GetValue() const
{
	return State->Value;
}

void CTextInputView::SetValue(std::string Value)
{
	const auto Current = State;
	if (Current->Value == Value) {
		return;
	}
	Current->Value = std::move(Value);
	Current->Cursor = static_cast<int>(Current->Value.size());
	if (Current->Params.OnChanged) {
		Current->Params.OnChanged(Current->Value);
	}
}

void CTextInputView::Clear()
{
	SetValue({});
}
