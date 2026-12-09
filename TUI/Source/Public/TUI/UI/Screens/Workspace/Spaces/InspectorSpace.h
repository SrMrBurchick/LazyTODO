#pragma once

#include <optional>
#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"
#include "TUI/UI/Views/WorkspaceListView.h"

class CInspectorSpace : public ISpace {
public:
	void SetItem(const SWorkspaceListEntry* Entry, std::string Path);
	virtual void Refresh() override;

private:
	const char* GetTitle() const override { return "Inspect"; }
	bool Focusable() const override { return true; }
	ftxui::Element RenderBody() override;

	std::optional<SWorkspaceListEntry> Item;
	std::string Path;
};
