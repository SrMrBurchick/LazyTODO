#pragma once

#include <optional>
#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/Screens/Workspace/Spaces/ISpace.h"
#include "TUI/UI/Views/WorkspaceListView.h"
#include "TUI/UI/Views/ScheduledTasksView.h"

class CEntityViewModel;
enum class EEntityType;
struct SMoveEntityInfo;

struct SInspectorProjectOption {
	int Id;
	std::string Name;
	bool operator==(const SInspectorProjectOption&) const = default;
};

struct SInspectorTaskOption {
	int Id;
	std::string Name;
	std::optional<int> ProjectId;
	bool operator==(const SInspectorTaskOption&) const = default;
};

struct SInspectorRelationshipData {
	std::vector<SInspectorProjectOption> Projects;
	std::vector<SInspectorTaskOption> Tasks;
	std::optional<int> ProjectId;
	std::optional<int> ParentTaskId;
	bool operator==(const SInspectorRelationshipData&) const = default;
};

class CInspectorSpace : public ISpace {
public:
	using FOnContentChangedDelegate = std::function<void()>;
public:
	CInspectorSpace();
	void SetScheduledItem(const SScheduledTaskListEntry* Entry);
	void SetItem(const SWorkspaceListEntry* Entry, std::string Path, SInspectorRelationshipData Relationships = {});
	std::optional<int> GetSelectedProjectId() const;
	std::optional<int> GetSelectedParentTaskId() const;
	virtual void Refresh() override;

public:
	FOnContentChangedDelegate OnContentChanged;
	std::function<void(SMoveEntityInfo)> OnMoveRequested;

private:
	const char* GetTitle() const override { return "Inspect"; }
	bool Focusable() const override { return true; }
	ftxui::Element OnRender() override;
	ftxui::Element RenderBody() override;
	bool OnEvent(ftxui::Event Input) override;
	bool HasType(EEntityType Type) const;
	void RefreshParentTasks(std::optional<int> ParentTaskId = {});
	void RestoreRelationships();
	void RequestTaskMove();
	void RequestSubTaskMove();
	std::string ProjectName(int ProjectId) const;
	std::string TaskPath(int TaskId) const;

	std::weak_ptr<CEntityViewModel> Item;
	std::optional<SScheduledTaskListEntry> ScheduledItem;
	std::string Path;
	SInspectorRelationshipData Relationships;
	std::vector<int> ParentTaskIds;
	bool bRefreshing = false;
	int FocusedField = 0;
	CTextInputView TitleInput;
	CTextInputView DescriptionInput;
	CComboBoxView StateInput;
	CComboBoxView PriorityInput;
	CComboBoxView PolicyInput;
	CComboBoxView ProjectInput;
	CComboBoxView ParentTaskInput;
};
