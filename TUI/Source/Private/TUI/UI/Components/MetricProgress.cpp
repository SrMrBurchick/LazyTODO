#include "TUI/UI/Components/MetricProgress.h"
#include "Core/Domain/Types.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/dom/node.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
using namespace ftxui;
std::string FormatMetricPercentage(float Percentage)
{
	auto Value = std::format("{:.1f}", Percentage);
	if (Value.ends_with(".0")) {
		Value.resize(Value.size() - 2);
	}
	return Value + "%";
}

namespace {

// Only terminal-cell allocation happens here; percentages come from Core.
class CSegmentedProgress : public Node {
public:
	explicit CSegmentedProgress(std::array<float, 3> Percentages) : Percentages(Percentages)
	{
	}
	void ComputeRequirement() override
	{
		requirement_.min_y = 1;
	}
	void SetBox(Box Area) override
	{
		Node::SetBox(Area);
		const int Width = std::max(0, Area.x_max - Area.x_min + 1);
		const std::array Colors{TUITheme::METRIC_COMPLETED, TUITheme::METRIC_IN_PROGRESS, TUITheme::METRIC_TODO};
		Elements Segments;
		float Cumulative = 0;
		int Used = 0;
		for (std::size_t Index = 0; Index < Percentages.size(); ++Index) {
			if (Percentages[Index] <= 0) {
				continue;
			}
			Cumulative += Percentages[Index];
			const bool Last = std::none_of(Percentages.begin() + Index + 1, Percentages.end(), [](float Value) {
				return Value > 0;
			});
			const int End =
				Last ? Width : std::clamp(static_cast<int>(std::lround(Width * Cumulative / 100.0f)), Used, Width);
			if (End > Used) {
				Segments.push_back(text(std::string(End - Used, ' ')) | bgcolor(Colors[Index]));
			}
			Used = End;
		}
		if (Segments.empty()) {
			Segments.push_back(text(std::string(Width, ' ')) | bgcolor(TUITheme::METRIC_EMPTY));
		}
		children_ = {hbox(std::move(Segments))};
		children_[0]->ComputeRequirement();
		children_[0]->SetBox(Area);
	}

private:
	std::array<float, 3> Percentages;
};

} // namespace

ftxui::Element RenderMetricProgress(const SEntityMetrics& Metrics)
{
	const std::array Percentages = Metrics.TotalCount > 0
									   ? std::array{Metrics.GetCompletedPercentage(), Metrics.GetInProgressPercentage(),
											 Metrics.GetTODOPercentage()}
									   : std::array<float, 3>{};
	return std::make_shared<CSegmentedProgress>(Percentages);
}
