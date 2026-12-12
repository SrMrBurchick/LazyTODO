#pragma once

#include <memory>
#include <vector>
#include "Core/UI/ViewModel/Components/Base/ComponentViewModel.h"
#include "Core/Components/Base/Component.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"
#include "Core/Components/SavingComponent.h"

class CSavingComponentViewModel : public CComponentViewModel {
public:
	virtual ~CSavingComponentViewModel();

public:
	virtual void BindToSource(IComponent* Source) override;
	virtual void UnbindFromSource() override;
	virtual std::vector<TWeakEntity> GetEntities() const;

public:
	TViewModelProperty<bool> bHasUnsaved;
};
