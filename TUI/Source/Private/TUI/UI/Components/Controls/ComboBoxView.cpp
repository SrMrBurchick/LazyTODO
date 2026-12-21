#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include "ftxui/util/autoreset.hpp"
#include <algorithm>
#include <utility>

namespace {

using namespace ftxui;

struct SComboBoxGeometry {
	Box Header;
	Box Items{0, -1, 0, -1};
};

class CComboBoxAnchor;
using TComboBoxPaintQueue = std::vector<std::pair<CComboBoxAnchor*, Box>>;
thread_local TComboBoxPaintQueue* PaintQueue = nullptr;

class CComboBoxAnchor : public Node {
public:
	CComboBoxAnchor(Element Header, Element NewEntries, int NewRows, std::shared_ptr<SComboBoxGeometry> NewGeometry, bool bNewCompact)
		: Node({std::move(Header)}), Entries(std::move(NewEntries)), Rows(NewRows), Geometry(std::move(NewGeometry)), bCompact(bNewCompact)
	{
	}

	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		children_.front()->SetBox(Area);
	}

	void Render(Screen& Screen) override
	{
		Node::Render(Screen);
		const auto Header = Box::Intersection(box_, Screen.stencil);
		Geometry->Header = Header;
		Geometry->Items = {0, -1, 0, -1};
		if (!Header.IsEmpty()) {
			if (PaintQueue) {
				PaintQueue->emplace_back(this, Screen.stencil);
			} else {
				PaintOverlay(Screen, Screen.stencil);
			}
		}
	}

	void PaintOverlay(Screen& Screen, Box Clip)
	{
		const auto Header = Geometry->Header;
		const int Gap = bCompact ? 0 : 1;
		const int Below = Clip.y_max - Header.y_max - Gap;
		const int Above = Header.y_min - Clip.y_min - Gap;
		const bool bBelow = Below >= Rows + 2 || Below >= Above;
		const int Height = std::min(Rows + 2, bBelow ? Below : Above);
		const int Top = bBelow ? Header.y_max + Gap + 1 : Header.y_min - Height - Gap;
		const Box Bounds = Box::Intersection({Header.x_min - 1, Header.x_max + 1, Top, Top + Height - 1}, Clip);
		if (Height < 3 || Bounds.x_max - Bounds.x_min < 2) {
			return;
		}

		Geometry->Items = {Bounds.x_min + 1, Bounds.x_max - 1, Bounds.y_min + 1, Bounds.y_max - 1};
		Entries->ComputeRequirement();
		Entries->SetBox(Bounds);
		const AutoReset<Box> Stencil(&Screen.stencil, Bounds);
		Entries->Render(Screen);
	}

private:
	Element Entries;
	int Rows;
	std::shared_ptr<SComboBoxGeometry> Geometry;
	bool bCompact;
};

class CComboBoxPaintPass : public Node {
public:
	explicit CComboBoxPaintPass(Element Background) : Node({std::move(Background)}) {}

	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		children_.front()->SetBox(Area);
	}

	void Render(Screen& Screen) override
	{
		// Collect anchors while painting the form, then draw their option lists above its fields.
		TComboBoxPaintQueue Overlays;
		const AutoReset<TComboBoxPaintQueue*> Pass(&PaintQueue, &Overlays);
		Node::Render(Screen);
		for (const auto& [Anchor, Clip] : Overlays) {
			Anchor->PaintOverlay(Screen, Clip);
		}
	}
};

}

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

	void SetItems(std::vector<std::string> Items, int Index)
	{
		const int PreviousIndex = SelectedIndex;
		Params.Items = std::move(Items);
		SelectedIndex = NormalizeIndex(Index);
		BuildDropdown();
		NotifySelectionChanged(PreviousIndex);
	}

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
		bOpen = false;
		if (Params.Items.empty()) {
			return;
		}

		DropdownOption Options;
		Options.checkbox.checked = &bOpen;
		Options.radiobox.entries = &Params.Items;
		Options.radiobox.selected = &SelectedIndex;
		Options.checkbox.transform = [this](const EntryState& Entry) {
			auto Value = text((Params.bCompact ? "" : " ") + Entry.label) | xflex;
			if (SelectedIndex >= 0 && static_cast<std::size_t>(SelectedIndex) < Params.ItemColors.size()) {
				Value = std::move(Value) | color(Params.ItemColors[SelectedIndex]);
			}
			return hbox({std::move(Value), text(Params.bCompact ? (Entry.state ? " ▴ " : " ▾ ") : (Entry.state ? " ▲ " : " ▼ "))});
		};
		Options.radiobox.transform = [this](const EntryState& Entry) {
			auto Row = text((Entry.state ? " > " : "   ") + Entry.label);
			if (Params.bColorDropdownItems && Entry.index >= 0 && static_cast<std::size_t>(Entry.index) < Params.ItemColors.size()) {
				Row = std::move(Row) | color(Params.ItemColors[Entry.index]);
			}
			return TUITheme::ListRow(std::move(Row), Entry.active || Entry.state, Entry.active);
		};
		Options.transform = [this](bool bExpanded, Element Header, Element Entries) -> Element {
			if (!bExpanded || !Focused()) {
				return Header;
			}
			const auto Rows = static_cast<int>(std::min(Params.Items.size(),
				static_cast<std::size_t>(std::max(1, Params.MaxVisibleItems))));
			auto Viewport = std::move(Entries) | vscroll_indicator | yframe
				| borderStyled(LIGHT, TUITheme::PROPERTY_SELECTED_BORDER_COLOR)
				| bgcolor(TUITheme::PROPERTY_BG) | clear_under;
			return std::make_shared<CComboBoxAnchor>(std::move(Header), std::move(Viewport), Rows, Geometry, Params.bCompact);
		};
		Add(Dropdown(std::move(Options)));
	}

	ftxui::Element OnRender() override
	{
		using namespace ftxui;

		const bool bAvailable = IsEnabled() && !Params.Items.empty();
		auto Field = Params.Items.empty() ? text(" <empty>") : ComponentBase::OnRender();
		if (Params.bCompact) {
			Field = std::move(Field) | color(bAvailable ? TUITheme::TEXT_PRIMARY : TUITheme::TEXT_DISABLED) | xflex;
			return hbox({
				text(bAvailable && Focused() ? "> " : "  "),
				text(Params.Label) | color(TUITheme::TEXT_SECONDARY)
					| size(WIDTH, EQUAL, Params.LabelWidth),
				std::move(Field)
			}) | bgcolor(bAvailable && Focused() ? TUITheme::BG_SELECTED : TUITheme::BG_PANEL)
				| size(HEIGHT, EQUAL, 1) | xflex;
		}
		Field = std::move(Field)
			| color(bAvailable ? TUITheme::PROPERTY_VALUE_COLOR : TUITheme::PROPERTY_READ_ONLY_COLOR)
			| bgcolor(TUITheme::PROPERTY_BG)
			| borderStyled(LIGHT, bAvailable && Focused() ? TUITheme::PROPERTY_SELECTED_BORDER_COLOR : TUITheme::PROPERTY_BORDER_COLOR)
			| size(WIDTH, EQUAL, 28);
		if (!Params.Label.empty()) {
			Field = hbox({
				text(Params.Label) | color(bAvailable ? TUITheme::PROPERTY_LABEL_COLOR : TUITheme::PROPERTY_READ_ONLY_COLOR)
					| size(WIDTH, EQUAL, Params.LabelWidth) | vcenter,
				std::move(Field)
			});
		}
		return vbox({std::move(Field), filler()}) | notflex;
	}

	bool OnEvent(ftxui::Event Input) override
	{
		if (!IsEnabled() || Params.Items.empty() || (!Input.is_mouse() && !Focused())) {
			return false;
		}
		if (bOpen && Input.is_mouse() && !Geometry->Items.Contain(Input.mouse().x, Input.mouse().y)) {
			if (Input.mouse().button == ftxui::Mouse::Left && Input.mouse().motion == ftxui::Mouse::Pressed) {
				ComponentBase::OnEvent(ftxui::Event::Escape);
				return Geometry->Header.Contain(Input.mouse().x, Input.mouse().y);
			}
			return false;
		}
		const int PreviousIndex = SelectedIndex;
		const bool bWasOpen = bOpen;
		const bool bHandled = ComponentBase::OnEvent(Input);
		const bool bConfirmed = bWasOpen && !bOpen && bHandled &&
			(Input == ftxui::Event::Return || Input == ftxui::Event::Character(' ') ||
			 (Input.is_mouse() && Input.mouse().button == ftxui::Mouse::Left && Input.mouse().motion == ftxui::Mouse::Pressed));
		const int ConfirmedIndex = SelectedIndex;
		const bool bKeepListFocus = bOpen && (Input == ftxui::Event::ArrowUp || Input == ftxui::Event::ArrowDown);
		NotifySelectionChanged(PreviousIndex);
		if (bConfirmed && Params.OnSelectionConfirmed) {
			auto Callback = Params.OnSelectionConfirmed;
			Callback(ConfirmedIndex);
		}
		return bHandled || bKeepListFocus;
	}

	SComboBoxViewParams Params;
	int SelectedIndex;
	bool bOpen = false;
	std::shared_ptr<SComboBoxGeometry> Geometry = std::make_shared<SComboBoxGeometry>();
};

CComboBoxView::CComboBoxView(SComboBoxViewParams Params)
	: Component(ftxui::Make<CControl>(std::move(Params)))
{
}

ftxui::Component CComboBoxView::WithOverlays(ftxui::Component Background)
{
	return ftxui::Renderer(Background, [Background] {
		return std::make_shared<CComboBoxPaintPass>(Background->Render());
	});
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

void CComboBoxView::SetItems(std::vector<std::string> Items, int SelectedIndex)
{
	Component->SetItems(std::move(Items), SelectedIndex);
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
