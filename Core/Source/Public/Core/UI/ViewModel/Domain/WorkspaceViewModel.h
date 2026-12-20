#pragma once

#include <vector>
#include <memory>
#include "Core/UI/ViewModel/Base/ViewModel.h"
#include "Core/Domain/Workspace.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"
#include "Core/UI/ViewModel/Domain/ProjectViewModel.h"
#include "Core/UI/ViewModel/Domain/TaskViewModel.h"

class CWorkspaceViewModel : public IViewModel {
public:
	using FOnContentChangedDelegate = std::function<void()>;
public:
	virtual ~CWorkspaceViewModel();
	virtual bool HasSource() const override { return Workspace != nullptr; }

public:
	void BindToSource(CWorkspace* Source);
	virtual void UnbindFromSource() override;

public:
	TViewModelProperty<std::string> Name;
	TViewModelProperty<std::string> ConnectionType;
	TViewModelProperty<std::string> ConnectionState;
	TViewModelProperty<std::string> DatabaseType;
	TViewModelProperty<std::string> SynchronizationState;

	std::vector<std::shared_ptr<CProjectViewModel>> Projects;
	std::vector<std::shared_ptr<CTaskViewModel>> StandaloneTasks;

	FOnContentChangedDelegate OnContentChanged;

private:
	void InitWorkspace();

private:
	CWorkspace* Workspace = nullptr;
};
