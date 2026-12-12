#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include "ftxui/component/component_base.hpp"
#include "ftxui/screen/color.hpp"

struct SButtonViewParams {
	std::string Label;
	std::function<void()> OnPressed;
	bool bEnabled = true;
	std::optional<ftxui::Color> TextColor;
};

class CButtonView {
public:
	explicit CButtonView(SButtonViewParams Params);

	ftxui::Component GetComponent() const;
	void SetEnabled(bool bEnabled);
	bool IsEnabled() const;

private:
	std::shared_ptr<SButtonViewParams> State;
	ftxui::Component Component;
};
