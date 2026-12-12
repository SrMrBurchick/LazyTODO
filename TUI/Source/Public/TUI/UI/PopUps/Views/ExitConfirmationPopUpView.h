#pragma once

#include "TUI/UI/PopUps/Views/SaveChangesPopUpView.h"

class CExitConfirmationPopUpView : public IPopUpView, public std::enable_shared_from_this<CExitConfirmationPopUpView> {
public:
	CExitConfirmationPopUpView(std::vector<SSaveChangesEntry> Entries, std::function<void()> OnDiscard, std::function<void()> OnSaveAndClose);
	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;
	void OnClose() override;
	void SetEntries(std::vector<SSaveChangesEntry> Entries);

private:
	ftxui::Element Render() const;
	void Cancel();
	void Discard();
	void SaveAndClose();

	std::function<void()> OnDiscard;
	std::function<void()> OnSaveAndClose;
	std::shared_ptr<TListView<SSaveChangesEntry>> List;
	std::size_t EntryCount = 0;
	bool bActive = false;
	bool bHandlingAction = false;
	CButtonView CancelButton;
	CButtonView DiscardButton;
	CButtonView SaveButton;
	ftxui::Component Component;
};
