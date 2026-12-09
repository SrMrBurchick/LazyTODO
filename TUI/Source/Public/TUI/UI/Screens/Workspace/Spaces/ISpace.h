#pragma once

#include "ftxui/component/component_base.hpp"

class ISpace : public ftxui::ComponentBase {
public:
	virtual void Refresh() = 0;
protected:
	virtual const char* GetTitle() const = 0;
	virtual ftxui::Element RenderBody();

private:
	ftxui::Element OnRender() override;
};
