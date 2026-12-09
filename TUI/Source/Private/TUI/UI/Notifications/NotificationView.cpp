#include "TUI/UI/Notifications/NotificationView.h"
#include "TUI/UI/Style/Theme.h"
#include "ftxui/component/animation.hpp"
#include "ftxui/component/component.hpp"
#include <utility>

namespace {

std::pair<const char*, ftxui::Color> GetStyle(ENotificationType Type)
{
	switch (Type) {
	case ENotificationType::Success:
		return {"Success", TUITheme::STATUS_COMPLETED};
	case ENotificationType::Warning:
		return {"Warning", TUITheme::STATUS_ACTIVE};
	case ENotificationType::Error:
		return {"Error", TUITheme::STATUS_ERROR};
	case ENotificationType::Info:
		return {"Info", TUITheme::ACCENT_PRIMARY};
	}
	return {"Info", TUITheme::ACCENT_PRIMARY};
}

ftxui::Element RenderNotification(const SNotification& Notification)
{
	using namespace ftxui;

	const auto [Label, Accent] = GetStyle(Notification.Type);
	Elements Body;
	if (!Notification.Title.empty()) {
		Body.push_back(TUITheme::Title(paragraph(Notification.Title)));
	}
	if (!Notification.Message.empty()) {
		Body.push_back(TUITheme::Muted(paragraph(Notification.Message)));
	}

	auto Heading = text(std::string(" ") + Label + " ") | bold;
	auto Content = vbox(std::move(Body)) | color(TUITheme::TEXT_PRIMARY);
	return window(std::move(Heading), std::move(Content), LIGHT)
		| bgcolor(TUITheme::BG_SURFACE) | color(Accent)
		| size(WIDTH, LESS_THAN, 46) | size(HEIGHT, LESS_THAN, 10)
		| clear_under | notflex;
}

}

void CNotificationView::Show(SNotification Notification)
{
	switch (Notification.Type) {
	case ENotificationType::Info:
		return ShowInfo(std::move(Notification.Title), std::move(Notification.Message));
	case ENotificationType::Success:
		return ShowSuccess(std::move(Notification.Title), std::move(Notification.Message));
	case ENotificationType::Warning:
		return ShowWarning(std::move(Notification.Title), std::move(Notification.Message));
	case ENotificationType::Error:
		return ShowError(std::move(Notification.Title), std::move(Notification.Message));
	}
}

void CNotificationView::Show(SNotification Notification, std::optional<std::chrono::milliseconds> Timeout)
{
	std::optional<std::chrono::steady_clock::time_point> Deadline;
	if (Timeout) {
		Deadline = std::chrono::steady_clock::now() + *Timeout;
	}
	CurrentNotification->emplace(std::move(Notification), Deadline);
	ftxui::animation::RequestAnimationFrame();
}

bool CNotificationView::SActiveNotification::HasExpired() const
{
	return Deadline && std::chrono::steady_clock::now() >= *Deadline;
}

void CNotificationView::ShowInfo(std::string Title, std::string Message)
{
	using namespace std::chrono_literals;
	Show({ENotificationType::Info, std::move(Title), std::move(Message)}, 3s);
}

void CNotificationView::ShowSuccess(std::string Title, std::string Message)
{
	using namespace std::chrono_literals;
	Show({ENotificationType::Success, std::move(Title), std::move(Message)}, 3s);
}

void CNotificationView::ShowWarning(std::string Title, std::string Message)
{
	using namespace std::chrono_literals;
	Show({ENotificationType::Warning, std::move(Title), std::move(Message)}, 5s);
}

void CNotificationView::ShowError(std::string Title, std::string Message)
{
	Show({ENotificationType::Error, std::move(Title), std::move(Message)}, std::nullopt);
}

void CNotificationView::Hide()
{
	CurrentNotification->reset();
	ftxui::animation::RequestAnimationFrame();
}

bool CNotificationView::IsVisible() const
{
	return CurrentNotification->has_value() && !CurrentNotification->value().HasExpired();
}

ftxui::Component CNotificationView::Wrap(ftxui::Component Background) const
{
	using namespace ftxui;

	return Renderer(Background, [Background, State = std::weak_ptr(CurrentNotification)] {
		auto Screen = Background->Render();
		const auto Current = State.lock();
		if (!Current || !*Current) {
			return Screen;
		}
		if ((*Current)->HasExpired()) {
			Current->reset();
			return Screen;
		}
		if ((*Current)->Deadline) {
			animation::RequestAnimationFrame();
		}

		return dbox({
			std::move(Screen),
			vbox({
				filler(),
				hbox({filler(), RenderNotification((*Current)->Notification), text(" ")}),
				text(" ")
			})
		});
	});
}
