#pragma once

#include "TUI/UI/Style/Theme.h"

namespace TUIIcons {

inline constexpr auto Home = "⌂";
inline constexpr auto Project = "◆";
inline constexpr auto Task = "▪";
inline constexpr auto StandaloneTask = "○";
inline constexpr auto SubTask = "▫";
inline constexpr auto Scheduled = "◴";
inline constexpr auto PeriodicTask = "↻";
inline constexpr auto DelayedTask = "◷";
inline constexpr auto Occurrence = "•";
inline constexpr auto HighPriority = "↑";

inline ftxui::Element Column(const char* Icon, ftxui::Color Color = TUITheme::TEXT_PRIMARY)
{
	return ftxui::text(Icon) | ftxui::color(Color) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 2);
}

}
