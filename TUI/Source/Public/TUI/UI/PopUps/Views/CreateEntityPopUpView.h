#pragma once

#include <optional>
#include <vector>
#include "Core/Domain/Base/Entity.h"
#include "TUI/UI/Components/Controls/ButtonView.h"
#include "TUI/UI/Components/Controls/ComboBoxView.h"
#include "TUI/UI/Components/Controls/TextInputView.h"
#include "TUI/UI/PopUps/Base/IPopUpView.h"

struct SCreateProjectOption {
	int Id;
	std::string Name;
};

struct SCreateTaskOption {
	int Id;
	std::string Name;
	std::optional<int> ProjectId;
};

struct SCreateEntityData {
	std::vector<SCreateProjectOption> Projects;
	std::vector<SCreateTaskOption> Tasks;
};

struct SCreateEntityContext {
	std::optional<EEntityType> InitialType;
	std::optional<int> ProjectId;
	std::optional<int> ParentTaskId;
};

class CCreateEntityPopUpView : public IPopUpView, public std::enable_shared_from_this<CCreateEntityPopUpView> {
public:
	explicit CCreateEntityPopUpView(SCreateEntityData Data, SCreateEntityContext Context = {});

	// The entity is valid only during this synchronous call. Do not retain the reference.
	std::function<void(CEntity&)> OnConfirmed;

	ftxui::Component GetComponent() const override;
	std::string GetTitle() const override;
	void OnOpen() override;
	void OnClose() override;

private:
	ftxui::Element Render() const;
	EEntityType GetEntityType() const;
	std::optional<int> GetProjectId() const;
	void RefreshTasks(std::optional<int> ParentTaskId = {});
	void CreateEntity();

	SCreateEntityData Data;
	std::vector<int> FilteredTaskIds;
	std::string Error;
	bool bAcceptingInput = false;
	CComboBoxView TypeInput;
	CTextInputView TitleInput;
	CTextInputView DescriptionInput;
	CComboBoxView ProjectInput;
	CComboBoxView TaskInput;
	CButtonView CancelButton;
	CButtonView CreateButton;
	ftxui::Component ProjectField;
	ftxui::Component TaskField;
	ftxui::Component Component;
};
