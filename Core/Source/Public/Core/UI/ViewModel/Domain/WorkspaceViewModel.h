#pragma once

#include <memory>
#include "Core/UI/ViewModel/Base/ViewModel.h"
#include "Core/Domain/Workpace.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CWorkspaceViewModel : public IViewModel {
public:
	virtual ~CWorkspaceViewModel();
	virtual bool HasSource() const override { return !Workspace.expired(); }

public:
	void BindToSource(std::weak_ptr<CWorkspace>& Source);
	virtual void UnbindFromSource() override;

private:
	std::weak_ptr<CWorkspace> Workspace;
};
