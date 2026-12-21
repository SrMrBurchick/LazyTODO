#pragma once

#include <utility>
#include "ftxui/dom/elements.hpp"

namespace TUITheme {

inline const auto BG_ROOT = ftxui::Color::RGB(8, 12, 16);
inline const auto BG_PANEL = ftxui::Color::RGB(12, 18, 24);
inline const auto BG_PANEL_ALT = ftxui::Color::RGB(15, 22, 29);
inline const auto BG_SURFACE = ftxui::Color::RGB(17, 25, 33);
inline const auto BG_SELECTED = ftxui::Color::RGB(28, 43, 53);

inline const auto BORDER_DIM = ftxui::Color::RGB(30, 47, 58);
inline const auto BORDER_NORMAL = ftxui::Color::RGB(40, 61, 73);
inline const auto BORDER_ACTIVE = ftxui::Color::RGB(78, 117, 137);

inline const auto TEXT_PRIMARY = ftxui::Color::RGB(202, 214, 221);
inline const auto TEXT_SECONDARY = ftxui::Color::RGB(142, 160, 171);
inline const auto TEXT_MUTED = ftxui::Color::RGB(100, 117, 128);
inline const auto TEXT_DISABLED = ftxui::Color::RGB(74, 88, 97);

inline const auto ACCENT_PRIMARY = ftxui::Color::RGB(112, 164, 186);
inline const auto ACCENT_BRIGHT = ftxui::Color::RGB(145, 194, 214);

inline const auto STATUS_TODO = ftxui::Color::RGB(104, 126, 137);
inline const auto STATUS_ACTIVE = ftxui::Color::RGB(201, 179, 122);
inline const auto STATUS_COMPLETED = ftxui::Color::RGB(118, 170, 148);
inline const auto STATUS_ERROR = ftxui::Color::RGB(190, 108, 112);

inline const auto& APP_BG = BG_ROOT;
inline const auto& MAIN_MUTED_COLOR = TEXT_MUTED;
inline const auto& TODO_HEADER_FG = ACCENT_PRIMARY;
inline const auto& TODO_HEADER_BG = BG_PANEL;
inline const auto& SELECTED_FG = TEXT_PRIMARY;
inline const auto& SELECTED_BG = BG_SELECTED;
inline const auto& SELECTED_SECTION_COLOR = BORDER_ACTIVE;

inline const auto& NORMAL_ROW_BG = BG_PANEL;
inline const auto& ALT_ROW_BG_COLOR = BG_PANEL_ALT;

inline const auto& TITLE_FG_COLOR = TEXT_PRIMARY;
inline const auto& DESCRIPTION_FG_COLOR = TEXT_MUTED;
inline const auto& COMPLETED_TEXT_FG_COLOR = TEXT_SECONDARY;

inline const auto& PERIODIC_COLOR = ACCENT_PRIMARY;
inline const auto& DELAYED_COLOR = STATUS_ACTIVE;
inline const auto& HIGH_PRIORITY_COLOR = STATUS_ERROR;
inline const auto& TODO_MARK_FG_COLOR = STATUS_TODO;
inline const auto& COMPLETED_MARK_FG_COLOR = STATUS_COMPLETED;
inline const auto& IN_PROGRESS_MARK_FG_COLOR = STATUS_ACTIVE;

inline const auto& METRIC_COMPLETED = STATUS_COMPLETED;
inline const auto& METRIC_IN_PROGRESS = STATUS_ACTIVE;
inline const auto& METRIC_TODO = STATUS_TODO;
inline const auto& METRIC_EMPTY = BG_SURFACE;

inline const auto& METRIC_CARD_BG = BG_SURFACE;
inline const auto& METRIC_BORDER_COLOR = BORDER_DIM;
inline const auto& METRIC_LABEL_COLOR = TEXT_MUTED;
inline const auto& METRIC_VALUE_COLOR = TEXT_PRIMARY;
inline const auto& METRIC_HIGHLIGHT_COLOR = ACCENT_BRIGHT;
inline const auto& PROGRESS_TRACK_BG = BG_PANEL_ALT;

inline const auto& PROPERTY_BG = BG_SURFACE;
inline const auto& PROPERTY_BORDER_COLOR = BORDER_DIM;
inline const auto& PROPERTY_SELECTED_BORDER_COLOR = BORDER_ACTIVE;
inline const auto& PROPERTY_EDITING_BORDER_COLOR = STATUS_ACTIVE;
inline const auto& PROPERTY_LABEL_COLOR = ACCENT_PRIMARY;
inline const auto& PROPERTY_VALUE_COLOR = TEXT_PRIMARY;
inline const auto& PROPERTY_READ_ONLY_COLOR = TEXT_DISABLED;

inline const auto& POPUP_BG = BG_PANEL;
inline const auto& POPUP_BORDER_COLOR = BORDER_ACTIVE;
inline const auto& POPUP_TITLE_COLOR = ACCENT_PRIMARY;
inline const auto& POPUP_TEXT_COLOR = TEXT_PRIMARY;
inline const auto& POPUP_SELECTED_BG = BG_SELECTED;

inline ftxui::Element Selected(ftxui::Element Element)
{
	return std::move(Element) | ftxui::color(SELECTED_FG) | ftxui::bgcolor(SELECTED_BG) | ftxui::bold;
}

inline ftxui::Element ListRow(ftxui::Element Element, bool bSelected, bool bFocused)
{
	if (bSelected && bFocused) {
		return Selected(std::move(Element));
	}
	return std::move(Element) | ftxui::color(TEXT_PRIMARY)
		| ftxui::bgcolor(bSelected ? ALT_ROW_BG_COLOR : NORMAL_ROW_BG);
}

inline ftxui::Element Title(ftxui::Element Element)
{
	return std::move(Element) | ftxui::color(TITLE_FG_COLOR) | ftxui::bold;
}

inline ftxui::Element Muted(ftxui::Element Element)
{
	return std::move(Element) | ftxui::color(MAIN_MUTED_COLOR);
}

}
