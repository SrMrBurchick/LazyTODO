#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include "TUI/UI/Notifications/NotificationTypes.h"
#include "ftxui/component/component_base.hpp"

class CNotificationView {
public:
	CNotificationView() = default;
	CNotificationView(const CNotificationView&) = delete;
	CNotificationView& operator=(const CNotificationView&) = delete;

	void Show(SNotification Notification);
	void ShowInfo(std::string Title, std::string Message);
	void ShowSuccess(std::string Title, std::string Message);
	void ShowWarning(std::string Title, std::string Message);
	void ShowError(std::string Title, std::string Message);

	void Hide();
	bool IsVisible() const;
	ftxui::Component Wrap(ftxui::Component Background) const;

private:
	struct SActiveNotification {
		SNotification Notification;
		std::optional<std::chrono::steady_clock::time_point> Deadline;
		bool HasExpired() const;
	};

	void Show(SNotification Notification, std::optional<std::chrono::milliseconds> Timeout);

	using TNotificationState = std::optional<SActiveNotification>;
	std::shared_ptr<TNotificationState> CurrentNotification = std::make_shared<TNotificationState>();
};
