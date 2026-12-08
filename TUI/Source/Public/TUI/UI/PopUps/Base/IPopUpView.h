#pragma once

#include <functional>
#include <string>
#include "ftxui/component/component_base.hpp"
#include "ftxui/screen/terminal.hpp"

class IPopUpView {
public:
	// Size includes the border. A zero dimension is measured when opened.
	explicit IPopUpView(ftxui::Dimensions Size = {0, 0})
		: PreferredSize(Size)
	{
	}

	virtual ~IPopUpView() = default;

	virtual ftxui::Component GetComponent() const = 0;
	virtual std::string GetTitle() const = 0;
	virtual void OnOpen() {}
	virtual void OnClose() {}

protected:
	void RequestClose()
	{
		if (auto Callback = OnCloseRequested) {
			Callback();
		}
	}

private:
	friend class CPopUp;
	const ftxui::Dimensions PreferredSize;
	std::function<void()> OnCloseRequested;
};
