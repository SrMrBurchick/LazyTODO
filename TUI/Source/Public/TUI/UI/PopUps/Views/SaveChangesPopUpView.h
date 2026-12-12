#pragma once

#include <vector>
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/ListView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

struct SSaveChangesEntry {
	std::string Type;
	std::string Title;
};

class CSaveChangesPopUpView : public IPopUpView, public std::enable_shared_from_this<CSaveChangesPopUpView> {
public:
	CSaveChangesPopUpView(std::vector<SSaveChangesEntry> Entries, std::function<void()> OnConfirmed);
	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;
	void OnClose() override;

private:
	ftxui::Element Render() const;
	void Finish(bool bConfirmed);

	std::size_t EntryCount;
	std::function<void()> OnConfirmed;
	std::shared_ptr<TListView<SSaveChangesEntry>> List;
	CButtonView CancelButton;
	CButtonView ConfirmButton;
	ftxui::Component Component;
	bool bAwaitingConfirmation = false;
};
