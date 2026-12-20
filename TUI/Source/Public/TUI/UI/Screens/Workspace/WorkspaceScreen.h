#pragma once

#include <functional>
#include <optional>
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceBottomPanel.h"
#include "TUI/UI/Screens/Workspace/Panels/WorkspaceTopPanel.h"
#include "ftxui/component/component_base.hpp"

class CWorkspaceViewModel;
class CSavingComponentViewModel;
class CHomeSpace;
class CContentSpace;
class CInspectorSpace;
struct SWorkspaceEntityContext;
struct SWorkspaceNavigationContext;
struct SMoveEntityInfo;

enum class EWorkspaceSpace {
	Home,
	Content,
	Inspector
};

class CWorkspaceScreen : public ftxui::ComponentBase {
public:
	CWorkspaceScreen();
	std::function<void()> OnNewConnectionRequested;
	std::function<void(std::optional<int>)> OnExportProjectsRequested;
	std::function<void()> OnImportProjectsRequested;
	std::function<void(const SWorkspaceEntityContext&)> OnDeleteRequested;
	std::function<void()> OnCreateEntityRequested;
	std::function<void(const SWorkspaceNavigationContext&)> OnContextCreateEntityRequested;
	std::function<void()> OnWorkspaceChanged;
	std::function<void(SMoveEntityInfo)> OnMoveRequested;

	// Both ViewModels must outlive the binding.
	void BindToSource(CWorkspaceViewModel* Source, CSavingComponentViewModel* SavingSource);
	void UnbindFromSource();
	void Refresh();
	bool DispatchInspectorInput(ftxui::Event Input);

private:
	ftxui::Element OnRender() override;
	bool OnEvent(ftxui::Event Input) override;
	ftxui::Component ActiveChild() override;
	void UpdateInspector();

	CWorkspaceViewModel* Workspace = nullptr;
	std::shared_ptr<CHomeSpace> Home;
	std::shared_ptr<CContentSpace> Content;
	std::shared_ptr<CInspectorSpace> Inspector;
	CWorkspaceTopPanel TopPanel;
	CWorkspaceBottomPanel BottomPanel;
	EWorkspaceSpace ActiveSpace = EWorkspaceSpace::Home;
};
