#pragma once

#include <functional>
#include "TUI/App/UserInterface/Base/UserInterface.h"
#include "TUI/UI/Notifications/NotificationView.h"

class CConfig;
struct SConnection;

class CTUIUserInterface : public IUserInterface {
public:
	CTUIUserInterface(const SApplicationContext& AppContext, const CConfig& Config);
	virtual ~CTUIUserInterface();
	virtual void Run(const SApplicationParams& Params) override;

	std::function<void(const SConnection&)> OnConnectionSelected;

private:
	const CConfig& Config;
	CNotificationView NotificationView;
};
