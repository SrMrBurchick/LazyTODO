#pragma once

#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "Core/System/Database/Types.h"

class CLocalConnectionView {
public:
	explicit CLocalConnectionView(const std::string& InitialPath);

	ftxui::Components GetComponents() const;
	EDatabaseType GetDatabaseType() const;
	const std::string& GetPath() const;

private:
	CComboBoxView DatabaseInput;
	CTextInputView PathInput;
};
