#pragma once

#include <cstddef>
#include <optional>
#include "Core/Domain/Base/Entity.h"
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

struct SDeleteEntityInfo {
	SEntityRef Target;
	std::string Name;
	std::string Description;
	std::optional<std::string> ProjectName;
	std::optional<std::string> ParentTaskName;
	std::size_t TaskCount = 0;
	std::size_t SubTaskCount = 0;
};

class CDeleteEntityPopUpView : public IPopUpView, public std::enable_shared_from_this<CDeleteEntityPopUpView> {
public:
	CDeleteEntityPopUpView(SDeleteEntityInfo Entity, std::function<void(const SDeleteEntityInfo&)> OnConfirmed);

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;
	void OnClose() override;

private:
	ftxui::Element Render() const;
	void ConfirmDelete();

	SDeleteEntityInfo Entity;
	std::function<void(const SDeleteEntityInfo&)> OnConfirmed;
	bool bAwaitingConfirmation = false;
	CButtonView CancelButton;
	CButtonView DeleteButton;
	ftxui::Component Component;
};
