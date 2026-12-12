#pragma once

#include <memory>
#include "Core/UI/ViewModel/Components/Base/ComponentViewModel.h"
#include "Core/Components/Base/Component.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CSavingComponentViewModel : public CComponentViewModel {
public:
	virtual ~CSavingComponentViewModel();

public:
	virtual void BindToSource(IComponent* Source) override;
	virtual void UnbindFromSource() override;

public:
	TViewModelProperty<bool> bHasUnsaved;
};
