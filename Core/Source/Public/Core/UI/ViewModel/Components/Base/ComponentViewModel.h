#pragma once

#include "Core/UI/ViewModel/Base/ViewModel.h"
#include "Core/Components/Base/Component.h"

class CComponentViewModel : public IViewModel {
public:
	virtual ~CComponentViewModel();
	virtual bool HasSource() const override { return Source != nullptr; }

public:
	virtual void BindToSource(IComponent* Source);
	virtual void UnbindFromSource() override;

protected:
	IComponent* Source;
};
