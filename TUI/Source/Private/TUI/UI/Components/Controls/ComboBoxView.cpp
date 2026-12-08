#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include <algorithm>
#include <utility>

class CComboBoxView::CControl : public ftxui::ComponentBase {
public:
	explicit CControl(SComboBoxViewParams NewParams)
		: Params(std::move(NewParams)), SelectedIndex(NormalizeIndex(Params.SelectedIndex))
	{
		BuildDropdown();
	}

	~CControl() override
	{
		DetachAllChildren();
	}

	int GetSelectedIndex() const { return SelectedIndex; }
	bool IsEnabled() const { return Params.bEnabled; }

	std::string GetSelectedValue() const
	{
		if (SelectedIndex < 0 || static_cast<std::size_t>(SelectedIndex) >= Params.Items.size()) {
			return {};
		}
		return Params.Items[SelectedIndex];
	}

	void SetSelectedIndex(int Index)
	{
		const int PreviousIndex = SelectedIndex;
		SelectedIndex = NormalizeIndex(Index);
		if (PreviousIndex != SelectedIndex) {
			BuildDropdown();
			NotifySelectionChanged(PreviousIndex);
		}
	}

	void SetEnabled(bool bEnabled)
	{
		if (Params.bEnabled != bEnabled) {
			Params.bEnabled = bEnabled;
			BuildDropdown();
		}
	}

private:
	int NormalizeIndex(int Index) const
	{
		if (Params.Items.empty()) {
			return -1;
		}
		return static_cast<int>(std::min(static_cast<std::size_t>(std::max(0, Index)), Params.Items.size() - 1));
	}

	void NotifySelectionChanged(int PreviousIndex) const
	{
		if (PreviousIndex != SelectedIndex && Params.OnSelectionChanged) {
			auto Callback = Params.OnSelectionChanged;
			Callback(SelectedIndex);
		}
	}

	void BuildDropdown()
	{
		using namespace ftxui;

		// Rebuilding resets the native highlight when the selection is set externally.
		DetachAllChildren();
		if (Params.Items.empty()) {
			return;
		}

		DropdownOption Options;
		Options.radiobox.entries = &Params.Items;
		Options.radiobox.selected = &SelectedIndex;
		Options.checkbox.transform = [](const EntryState& Entry) {
			return hbox({text(" " + Entry.label) | xflex, text(Entry.state ? " ▲ " : " ▼ ")});
		};
		Options.radiobox.transform = [](const EntryState& Entry) {
			auto Row = text((Entry.state ? " > " : "   ") + Entry.label);
			return TUITheme::ListRow(std::move(Row), Entry.active || Entry.state, Entry.active);
		};
		Options.transform = [](bool bOpen, Element Header, Element Entries) {
			if (!bOpen) {
				return Header;
			}
			return vbox({
				std::move(Header),
				separator() | color(TUITheme::BORDER_DIM),
				std::move(Entries) | vscroll_indicator | yframe | size(HEIGHT, LESS_THAN, 12)
			});
		};
		Add(Dropdown(std::move(Options)));
	}

	ftxui::Element OnRender() override
	{
		using namespace ftxui;

		const bool bAvailable = IsEnabled() && !Params.Items.empty();
		auto Field = Params.Items.empty() ? text(" <empty>") : ComponentBase::OnRender();
		Field = std::move(Field)
			| color(bAvailable ? TUITheme::PROPERTY_VALUE_COLOR : TUITheme::PROPERTY_READ_ONLY_COLOR)
			| bgcolor(TUITheme::PROPERTY_BG)
			| borderStyled(LIGHT, bAvailable && Focused() ? TUITheme::PROPERTY_SELECTED_BORDER_COLOR : TUITheme::PROPERTY_BORDER_COLOR)
			| size(WIDTH, EQUAL, 28);
		if (Params.Label.empty()) {
			return Field;
		}
		return hbox({
			text(Params.Label) | color(bAvailable ? TUITheme::PROPERTY_LABEL_COLOR : TUITheme::PROPERTY_READ_ONLY_COLOR)
				| size(WIDTH, EQUAL, Params.LabelWidth) | vcenter,
			std::move(Field)
		});
	}

	bool OnEvent(ftxui::Event Input) override
	{
		if (!IsEnabled() || Params.Items.empty() || (!Input.is_mouse() && !Focused())) {
			return false;
		}
		const int PreviousIndex = SelectedIndex;
		const bool bHandled = ComponentBase::OnEvent(Input);
		NotifySelectionChanged(PreviousIndex);
		return bHandled;
	}

	SComboBoxViewParams Params;
	int SelectedIndex;
};

CComboBoxView::CComboBoxView(SComboBoxViewParams Params)
	: Component(ftxui::Make<CControl>(std::move(Params)))
{
}

ftxui::Component CComboBoxView::GetComponent() const
{
	return Component;
}

int CComboBoxView::GetSelectedIndex() const
{
	return Component->GetSelectedIndex();
}

std::string CComboBoxView::GetSelectedValue() const
{
	return Component->GetSelectedValue();
}

void CComboBoxView::SetSelectedIndex(int Index)
{
	Component->SetSelectedIndex(Index);
}

void CComboBoxView::SetEnabled(bool bEnabled)
{
	Component->SetEnabled(bEnabled);
}

bool CComboBoxView::IsEnabled() const
{
	return Component->IsEnabled();
}
