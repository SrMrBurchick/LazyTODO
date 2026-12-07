#pragma once

#include "ftxui/component/component_base.hpp"

class ISpace : public ftxui::ComponentBase {
protected:
	virtual const char* GetTitle() const = 0;
	virtual ftxui::Element RenderBody();

private:
	ftxui::Element OnRender() override;
};
