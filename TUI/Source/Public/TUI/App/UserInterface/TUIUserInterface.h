#pragma once

#include "TUI/App/UserInterface/Base/UserInterface.h"

class CTUIUserInterface : public IUserInterface {
public:
	CTUIUserInterface(const SApplicationContext& AppContext);
	virtual ~CTUIUserInterface();
	virtual void Run(const SApplicationParams& Params) override;
};
