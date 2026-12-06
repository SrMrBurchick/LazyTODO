#pragma once

#include <memory>
#include "Core/UI/ViewModel/Base/ViewModel.h"
#include "Core/Domain/Workpace.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CWorkspaceViewModel : public IViewModel {
public:
	virtual ~CWorkspaceViewModel();
	virtual bool HasSource() const override { return Workspace != nullptr; }

public:
	void BindToSource(CWorkspace* Source);
	virtual void UnbindFromSource() override;

private:
	CWorkspace* Workspace = nullptr;
};
