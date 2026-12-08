#pragma once

#include <functional>
#include <memory>
#include <string>
#include "ftxui/component/component_base.hpp"

struct SButtonViewParams {
	std::string Label;
	std::function<void()> OnPressed;
	bool bEnabled = true;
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
