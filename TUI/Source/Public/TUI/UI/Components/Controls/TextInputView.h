#pragma once

#include <functional>
#include <memory>
#include <string>
#include "ftxui/component/component_base.hpp"

enum class EInputMode {
	Normal,
	Insert
};

struct STextInputViewParams {
	std::string Label;
	std::string Placeholder;
	bool bPassword = false;
	int LabelWidth = 10;
	std::function<void(const std::string&)> OnChanged;
	std::function<void(const std::string&)> OnSubmitted;
	// Opt-in Inspector presentation; other controls retain their bordered layout.
	bool bCompact = false;
	bool bMultiline = false;
	bool bExpandOnInsert = false;
	int PreviewMaxLines = 4;
	bool bContentBorder = false;
};

class CTextInputView {
public:
	explicit CTextInputView(STextInputViewParams Params);
	~CTextInputView();

	// Install outside all shortcut handlers, screens, and popups.
	static ftxui::Component WithInputModes(ftxui::Component Background);
	static EInputMode GetInputMode();

	ftxui::Component GetComponent() const;
	const std::string& GetValue() const;
	void SetValue(std::string Value);
	void Clear();

private:
	struct SState;
	class CControl;
	static std::shared_ptr<CControl> GetActiveInput();
	static std::weak_ptr<CControl> ActiveInput;
	static std::weak_ptr<ftxui::ComponentBase> InputRoot;
	std::shared_ptr<SState> State;
	std::shared_ptr<CControl> Component;
};
