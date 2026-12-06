#pragma once

#include "TUI/App/ApplicationTypes.h"

class IUserInterface {
public:
	explicit IUserInterface(const SApplicationContext& AppContext) : Context{AppContext} {};
	virtual ~IUserInterface() {};
	virtual void Run(const SApplicationParams& Params) = 0;

protected:
	SApplicationContext Context;
};
