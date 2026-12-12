#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include <utility>
#include <algorithm>
#include <vector>
#include "ftxui/component/event.hpp"
#include "ftxui/dom/flexbox_config.hpp"
#include "ftxui/dom/node.hpp"
#include "ftxui/screen/string.hpp"
#include "ftxui/util/autoreset.hpp"

namespace {

bool IsKeyboardEvent(const ftxui::Event& Input)
{
	return !Input.is_mouse() && !Input.is_cursor_position() && !Input.is_cursor_shape()
		&& !Input.IsTerminalNameVersion() && !Input.IsTerminalEmulator() && !Input.IsTerminalCapabilities()
		&& Input != ftxui::Event::Custom;
}

// Preserve the native focus/scroll geometry while hiding the editing cursor in NORMAL.
class CNormalInputCursor : public ftxui::Node {
public:
	explicit CNormalInputCursor(ftxui::Element Child) : Node({std::move(Child)}) {}
	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		requirement_ = children_.front()->requirement();
		requirement_.focused.cursor_shape = ftxui::Screen::Cursor::Shape::Hidden;
	}
	void SetBox(ftxui::Box Area) override
	{
		Node::SetBox(Area);
		children_.front()->SetBox(Area);
	}
};

// A DOM layout for the existing input, not another editor. FTXUI still wraps and scrolls the text.
class CMultilinePresentation : public ftxui::Node {
public:
	CMultilinePresentation(ftxui::Element Heading, ftxui::Element Content, bool bEditing, int PreviewLimit, bool bContentBorder)
		: Node({std::move(Heading), Content}), Content(std::move(Content)), bEditing(bEditing),
		  PreviewLimit(std::max(1, PreviewLimit))
	{
		if (bContentBorder) {
			Border = ftxui::text("") | ftxui::borderStyled(ftxui::LIGHT,
				bEditing ? TUITheme::PROPERTY_EDITING_BORDER_COLOR : TUITheme::PROPERTY_BORDER_COLOR);
		}
		if (bEditing) {
			children_[1] = this->Content | ftxui::reflect(ContentBounds) | ftxui::yframe;
		}
	}

	void ComputeRequirement() override
	{
		Node::ComputeRequirement();
		const int Lines = Content->requirement().min_y;
		requirement_.min_x = Border ? 3 : 1;
		requirement_.min_y = (bEditing ? 2 : 1 + std::min(Lines, PreviewLimit) + (Lines > PreviewLimit))
			+ (Border ? 2 : 0);
		requirement_.flex_grow_x = 1;
		requirement_.flex_shrink_x = 1;
		requirement_.flex_grow_y = bEditing;
		requirement_.flex_shrink_y = 1;
		// Only the viewport participates in parent scrolling, never the full document.
		requirement_.focused.box = {0, 0, 0, bEditing ? (Border ? 2 : 1) : 0};
	}

	void SetBox(ftxui::Box Area) override
	{
		Node::SetBox(Area);
		auto Heading = Area;
		Heading.y_max = Heading.y_min;
		children_[0]->SetBox(Heading);
		Body = Area;
		Body.y_min++;
		if (Border) {
			Border->ComputeRequirement();
			Border->SetBox(Body);
			Body.x_min++;
			Body.x_max--;
			Body.y_min++;
			Body.y_max--;
		}
		const int Height = std::max(0, Body.y_max - Body.y_min + 1);
		const int Lines = Content->requirement().min_y;
		bScrollbar = bEditing && Lines > Height && Area.x_max > Area.x_min;
		if (bEditing) {
			auto Viewport = Body;
			Viewport.x_max -= bScrollbar;
			children_[1]->SetBox(Viewport);
		} else {
			VisibleLines = std::min({Lines, PreviewLimit, Height});
			if (Lines > VisibleLines && VisibleLines == Height) {
				VisibleLines = std::max(0, VisibleLines - 1);
			}
			auto Document = Body;
			Document.y_max = Document.y_min + Lines - 1;
			Content->SetBox(Document);
		}
	}

	void Render(ftxui::Screen& Screen) override
	{
		using namespace ftxui;
		const AutoReset<Box> Clip(&Screen.stencil, Box::Intersection(box_, Screen.stencil));
		children_[0]->Render(Screen);
		if (Border) {
			Border->Render(Screen);
		}
		if (Body.IsEmpty()) {
			return;
		}
		if (bEditing) {
			children_[1]->Render(Screen);
			if (bScrollbar) {
				const int Height = Body.y_max - Body.y_min + 1;
				const int Lines = Content->requirement().min_y;
				const int Thumb = std::max(1, Height * Height / std::max(1, Lines));
				const int Offset = std::clamp(Body.y_min - ContentBounds.y_min, 0, Lines - Height);
				const int Start = Offset * (Height - Thumb) / std::max(1, Lines - Height);
				for (int Y = 0; Y < Height; ++Y) {
					if (!Screen.stencil.Contain(Body.x_max, Body.y_min + Y)) {
						continue;
					}
					auto& Cell = Screen.CellAt(Body.x_max, Body.y_min + Y);
					const bool bThumb = Y >= Start && Y < Start + Thumb;
					Cell.character = bThumb ? "█" : "│";
					Cell.foreground_color = bThumb ? TUITheme::ACCENT_PRIMARY : TUITheme::BORDER_DIM;
				}
			}
		} else {
			auto TextBounds = Body;
			TextBounds.y_max = Body.y_min + VisibleLines - 1;
			{
				const AutoReset<Box> PreviewClip(&Screen.stencil, Box::Intersection(TextBounds, Screen.stencil));
				Content->Render(Screen);
			}
			const int Hidden = Content->requirement().min_y - VisibleLines;
			if (Hidden > 0 && Body.y_min + VisibleLines <= Body.y_max) {
				auto Indicator = text("... " + std::to_string(Hidden) + (Hidden == 1 ? " more line" : " more lines")) | color(TUITheme::TEXT_MUTED);
				auto Bounds = Body;
				Bounds.y_min += VisibleLines;
				Bounds.y_max = Bounds.y_min;
				Indicator->ComputeRequirement();
				Indicator->SetBox(Bounds);
				Indicator->Render(Screen);
			}
		}
	}

private:
	ftxui::Element Content;
	ftxui::Element Border;
	bool bEditing;
	int PreviewLimit;
	int VisibleLines = 0;
	bool bScrollbar = false;
	ftxui::Box ContentBounds;
	ftxui::Box Body;
};

}

class CTextInputView::CControl : public ftxui::ComponentBase, public std::enable_shared_from_this<CControl> {
public:
	explicit CControl(ftxui::Component Native) { Add(std::move(Native)); }

	ftxui::Element OnRender() override
	{
		bRendered = true;
		auto Element = ChildAt(0)->Render();
		if (GetActiveInput().get() != this) {
			Element = std::make_shared<CNormalInputCursor>(std::move(Element));
		}
		return Element;
	}

	bool bRendered = false;
	bool bValid = true;

	bool Focusable() const override { return bValid && ComponentBase::Focusable(); }

	bool HandleInsertEvent(ftxui::Event Input)
	{

		if (Input == ftxui::Event::Escape) {
			ActiveInput.reset();
		} else {
			// Never bubble an unhandled editing key into navigation or application shortcuts.
			ChildAt(0)->OnEvent(Input);
		}
		return true;
	}

	bool OnEvent(ftxui::Event Input) override
	{
		if (!bValid) {
			return false;
		}
		if (!IsKeyboardEvent(Input)) {
			return ChildAt(0)->OnEvent(Input);
		}
		if (!Focused()) {
			return false;
		}
		if (GetActiveInput().get() == this) {
			return HandleInsertEvent(Input);
		}
		if (Input == ftxui::Event::Return) {
			ActiveInput = shared_from_this();
			return true;
		}
		return false;
	}
};

std::weak_ptr<CTextInputView::CControl> CTextInputView::ActiveInput;
std::weak_ptr<ftxui::ComponentBase> CTextInputView::InputRoot;

std::shared_ptr<CTextInputView::CControl> CTextInputView::GetActiveInput()
{
	const auto Input = ActiveInput.lock();
	const auto Root = InputRoot.lock();
	if (Input && Root && Input->Focused()) {
		for (auto* Parent = static_cast<ftxui::ComponentBase*>(Input.get()); Parent; Parent = Parent->Parent()) {
			if (!Parent->Focusable()) {
				break;
			}
			if (Parent == Root.get()) {
				return Input;
			}
		}
	}
	ActiveInput.reset();
	return {};
}

EInputMode CTextInputView::GetInputMode()
{
	return GetActiveInput() ? EInputMode::Insert : EInputMode::Normal;
}

ftxui::Component CTextInputView::WithInputModes(ftxui::Component Background)
{
	auto Events = ftxui::CatchEvent(std::move(Background), [](ftxui::Event Input) {
		const auto Active = GetActiveInput();
		return Active && IsKeyboardEvent(Input) ? Active->HandleInsertEvent(Input) : false;
	});
	auto Root = ftxui::Renderer(Events, [Events] {
		const auto Active = GetActiveInput();
		if (Active) {
			Active->bRendered = false;
		}
		auto Element = Events->Render();
		if (Active && !Active->bRendered) {
			// The view may stop rendering a control without detaching its component.
			ActiveInput.reset();
			Element = Events->Render();
		}
		return Element;
	});
	InputRoot = Root;
	ActiveInput.reset();
	return Root;
}

CTextInputView::~CTextInputView()
{
	Component->bValid = false;
	if (ActiveInput.lock() == Component) {
		ActiveInput.reset();
	}
}

struct CTextInputView::SState {
	std::string Value;
	int Cursor = 0;
	STextInputViewParams Params;
	struct SGlyphBox {
		int Offset;
		ftxui::Box Bounds;
	};
	std::vector<SGlyphBox> GlyphBoxes;
	ftxui::Box WrappedBounds;
	int PreferredColumn = -1;
};

CTextInputView::CTextInputView(STextInputViewParams Params)
	: State(std::make_shared<SState>())
{
	using namespace ftxui;

	State->Params = std::move(Params);
	InputOption Options;
	Options.content = &State->Value;
	Options.cursor_position = &State->Cursor;
	Options.placeholder = State->Params.Placeholder;
	Options.password = State->Params.bPassword;
	Options.multiline = State->Params.bMultiline;
	Options.on_change = [WeakState = std::weak_ptr(State)] {
		if (const auto Current = WeakState.lock(); Current && Current->Params.OnChanged) {
			Current->Params.OnChanged(Current->Value);
		}
	};
	// Enter is exclusively native text interaction, never a form submission.
	Options.on_enter = [] {};
	Options.transform = [State = State](InputState Input) {
		const bool bAdaptive = State->Params.bMultiline && State->Params.bExpandOnInsert;
		const bool bEditing = Input.focused && GetInputMode() == EInputMode::Insert;
		if (State->Params.bCompact || bAdaptive) {
			auto Field = std::move(Input.element);
			if (State->Params.bMultiline && (!Input.is_placeholder || bAdaptive)) {
				// Only replace the display. The native Input owns all editing and callbacks.
				Elements Lines;
				Elements Glyphs;
				std::size_t Offset = 0;
				State->GlyphBoxes.clear();
				State->GlyphBoxes.reserve(std::max(State->Value.size(), State->Params.Placeholder.size()) + 1);
				auto AddGlyph = [&](const std::string& Glyph) {
					State->GlyphBoxes.push_back({static_cast<int>(Offset), {0, -1, 0, -1}});
					auto Cell = text(Glyph) | reflect(State->GlyphBoxes.back().Bounds);
					if (Input.focused && (!bAdaptive || bEditing) && Offset == static_cast<std::size_t>(State->Cursor)) {
						Cell = Cell | (GetInputMode() == EInputMode::Insert ? focusCursorBarBlinking : focus);
					}
					Glyphs.push_back(std::move(Cell));
				};
				const auto& Display = Input.is_placeholder ? State->Params.Placeholder : State->Value;
				for (const auto& Glyph : Utf8ToGlyphs(Display)) {
					if (Glyph.empty()) { // Full-width glyph continuation.
						continue;
					}
					if (Glyph == "\n") {
						if (!bAdaptive || Glyphs.empty() || (bEditing && Offset == static_cast<std::size_t>(State->Cursor))) {
							AddGlyph(" ");
						} else if (bEditing) {
							AddGlyph(""); // A logical line-end caret stop without an extra preview/wrap cell.
						}
						Lines.push_back(flexbox(std::move(Glyphs)));
						Glyphs.clear();
					} else {
						AddGlyph(State->Params.bPassword ? "•" : Glyph);
					}
					Offset += Glyph.size();
				}
				if (!bAdaptive || Glyphs.empty() || (bEditing && Offset == static_cast<std::size_t>(State->Cursor))) {
					AddGlyph(" ");
				} else if (bEditing) {
					AddGlyph("");
				}
				Lines.push_back(flexbox(std::move(Glyphs)));
				Field = vbox(std::move(Lines));
				if (!bAdaptive) {
					Field = std::move(Field) | yframe | reflect(State->WrappedBounds);
				}
			}
			Field = std::move(Field)
				| color(Input.is_placeholder ? TUITheme::TEXT_MUTED : TUITheme::TEXT_PRIMARY)
				| xflex;
			const auto Background = Input.focused ? TUITheme::BG_SELECTED : TUITheme::BG_PANEL;
			if (bAdaptive) {
				auto Heading = hbox({text(Input.focused ? "> " : "  "),
					text(State->Params.Label) | color(TUITheme::TEXT_SECONDARY)});
				if (Input.focused && !bEditing) {
					Heading = std::move(Heading) | focus;
				}
				Field = hbox({
					std::move(Field) | xflex
				}) | bgcolor(bEditing ? TUITheme::BG_SURFACE : Background);
				return std::make_shared<CMultilinePresentation>(std::move(Heading), std::move(Field),
					bEditing, State->Params.PreviewMaxLines, State->Params.bContentBorder) | bgcolor(Background) | reflect(State->WrappedBounds);
			}
			if (State->Params.bMultiline) {
				return vbox({
					hbox({text(Input.focused ? "> " : "  "),
						text(State->Params.Label) | color(TUITheme::TEXT_SECONDARY)}),
					std::move(Field)
				}) | bgcolor(Background) | size(HEIGHT, LESS_THAN, 5) | xflex;
			}
			return hbox({
				text(Input.focused ? "> " : "  "),
				text(State->Params.Label) | color(TUITheme::TEXT_SECONDARY)
					| size(WIDTH, EQUAL, State->Params.LabelWidth),
				std::move(Field)
			}) | bgcolor(Background) | size(HEIGHT, EQUAL, 1) | xflex;
		}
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
	ftxui::Component NativeInput = Input(std::move(Options));
	if ((State->Params.bCompact || State->Params.bExpandOnInsert) && State->Params.bMultiline) {
		// Translate clicks using the wrapped display, leaving editing to the native Input.
		NativeInput = CatchEvent(NativeInput, [WeakState = std::weak_ptr(State), Native = std::weak_ptr(NativeInput)](Event Event) {
			const auto Current = WeakState.lock();
			if (Current && !Current->Value.empty() && Current->Params.bExpandOnInsert && GetInputMode() == EInputMode::Insert && !Current->GlyphBoxes.empty()
				&& (Event == Event::ArrowUp || Event == Event::ArrowDown)) {
				// Map vertical movement to FTXUI's wrapped glyph geometry; native Input still edits the text.
				const auto Cursor = std::find_if(Current->GlyphBoxes.begin(), Current->GlyphBoxes.end(),
					[&](const auto& Glyph) { return Glyph.Offset == Current->Cursor; });
				if (Cursor != Current->GlyphBoxes.end()) {
					if (Current->PreferredColumn < 0) {
						Current->PreferredColumn = Cursor->Bounds.x_min - Current->WrappedBounds.x_min;
					}
					const int Y = Cursor->Bounds.y_min + (Event == Event::ArrowUp ? -1 : 1);
					const int X = Current->WrappedBounds.x_min + Current->PreferredColumn;
					const SState::SGlyphBox* Target = nullptr;
					for (const auto& Glyph : Current->GlyphBoxes) {
						if (Glyph.Bounds.y_min == Y && (!Target || std::abs(Glyph.Bounds.x_min - X) < std::abs(Target->Bounds.x_min - X))) {
							Target = &Glyph;
						}
					}
					if (Target) {
						Current->Cursor = Target->Offset;
					}
					return true;
				}
			} else if (Current) {
				Current->PreferredColumn = -1;
			}
			if (!Current || Current->Value.empty() || !Event.is_mouse() ||
				Event.mouse().button != Mouse::Left || Event.mouse().motion != Mouse::Pressed ||
				!Current->WrappedBounds.Contain(Event.mouse().x, Event.mouse().y)) {
				return false;
			}
			const SState::SGlyphBox* Closest = nullptr;
			int Distance = 0;
			for (const auto& Glyph : Current->GlyphBoxes) {
				if (Event.mouse().y < Glyph.Bounds.y_min || Event.mouse().y > Glyph.Bounds.y_max) {
					continue;
				}
				const int Gap = std::max({Glyph.Bounds.x_min - Event.mouse().x, Event.mouse().x - Glyph.Bounds.x_max, 0});
				if (!Closest || Gap < Distance) {
					Closest = &Glyph;
					Distance = Gap;
				}
			}
			if (!Closest) {
				return false;
			}
			Current->Cursor = Closest->Offset;
			if (const auto Input = Native.lock()) {
				Input->TakeFocus();
			}
			return true;
		});
	}
	Component = std::make_shared<CControl>(std::move(NativeInput));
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
	Current->PreferredColumn = -1;
	if (Current->Params.OnChanged) {
		Current->Params.OnChanged(Current->Value);
	}
}

void CTextInputView::Clear()
{
	SetValue({});
}
