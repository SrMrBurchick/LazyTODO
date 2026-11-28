#pragma once

#include "App/Interfaces/UserInterface.h"

class TUIUserInterface : public IUserInterface {
public:
	TUIUserInterface(const ApplicationContext& AppContext);
	virtual ~TUIUserInterface();
	virtual void Run(const ApplicationParams& Params) override;
};
