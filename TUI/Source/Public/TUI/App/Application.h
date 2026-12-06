#pragma once
#include <memory>
#include "Core/App/Application.h"
#include "Core/System/Error.h"
#include "TUI/App/UserInterface/Base/UserInterface.h"

class CTUIApplication : public CApplication {
public:
	CTUIApplication();
	virtual ~CTUIApplication();

	void Run(int argc, char* argv[]);

protected:
	virtual TResult<void> InitializePlatform() override;

private:
	SApplicationParams ParseArgs(int argc, char* argv[]);

private:
	std::unique_ptr<IUserInterface> UserInterface;
};
