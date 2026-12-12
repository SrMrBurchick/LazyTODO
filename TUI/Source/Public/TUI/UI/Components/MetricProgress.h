#pragma once
#include "ftxui/dom/elements.hpp"
#include <string>
struct SEntityMetrics;
std::string FormatMetricPercentage(float Percentage);
ftxui::Element RenderMetricProgress(const SEntityMetrics& Metrics);
