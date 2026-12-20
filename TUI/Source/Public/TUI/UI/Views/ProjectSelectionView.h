#pragma once
#include "TUI/UI/Components/ListView.h"
#include <optional>

class CProjectSelectionView : public ftxui::ComponentBase {
public:
	CProjectSelectionView();
	void SetProjects(std::vector<std::string> Titles, std::optional<std::size_t> Initial = {});
	void SelectAll(bool bSelected);
	std::vector<std::size_t> GetSelectedIndices() const;
	std::size_t SelectedCount() const;
	std::function<void()> OnChanged;

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	bool Focusable() const override { return !Checked.empty(); }

	std::shared_ptr<TListView<std::string>> List;
	std::vector<bool> Checked;
};
