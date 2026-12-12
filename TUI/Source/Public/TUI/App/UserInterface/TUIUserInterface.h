#pragma once

#include <functional>
#include "TUI/App/UserInterface/Base/UserInterface.h"
#include "TUI/UI/Notifications/NotificationView.h"
#include "Core/System/Error.h"

class CConfig;
struct SConnection;

class CTUIUserInterface : public IUserInterface {
public:
	CTUIUserInterface(const SApplicationContext& AppContext, const CConfig& Config);
	virtual ~CTUIUserInterface();
	virtual void Run(const SApplicationParams& Params) override;

	std::function<void(const SConnection&)> OnConnectionSelected;

private:
	TResult<void> OnMoveTaskConfirmed(const int TaskId, const int ProjectId);
	TResult<void> OnMoveSubTaskConfirmed(const int SubTaskId, const int ParentTaskId);

	const CConfig& Config;
	CNotificationView NotificationView;
};
