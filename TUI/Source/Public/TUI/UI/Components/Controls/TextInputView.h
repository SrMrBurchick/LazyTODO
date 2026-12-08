#pragma once

#include <functional>
#include <memory>
#include <string>
#include "ftxui/component/component_base.hpp"

struct STextInputViewParams {
	std::string Label;
	std::string Placeholder;
	bool bPassword = false;
	int LabelWidth = 10;
	std::function<void(const std::string&)> OnChanged;
	std::function<void(const std::string&)> OnSubmitted;
};

class CTextInputView {
public:
	explicit CTextInputView(STextInputViewParams Params);

	ftxui::Component GetComponent() const;
	const std::string& GetValue() const;
	void SetValue(std::string Value);
	void Clear();

private:
	struct SState;
	std::shared_ptr<SState> State;
	ftxui::Component Component;
};
