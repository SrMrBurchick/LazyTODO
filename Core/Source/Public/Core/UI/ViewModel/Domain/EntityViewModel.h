#pragma once

#include <memory>
#include "Core/UI/ViewModel/Base/ViewModel.h"
#include "Core/Domain/Base/Entity.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"
#include "Core/Domain/Types.h"

class CEntityViewModel : public IViewModel {
public:
	using FOnContentChanged = std::function<void()>;
public:
	virtual ~CEntityViewModel();
	virtual bool HasSource() const override { return !Source.expired(); }

public:
	virtual void BindToSource(std::weak_ptr<CEntity> Source);
	virtual void UnbindFromSource() override;
	virtual std::string GetInfo() const;
	std::weak_ptr<CEntity> GetSource() const { return Source; }
	virtual EEntityType GetType() const = 0;
	virtual SEntityMetrics GetMetrics() const = 0;

public:
	TViewModelProperty<std::string> Title;
	TViewModelProperty<std::string> Description;
	TViewModelProperty<EEntityState> State;
	TViewModelProperty<bool> bIsDirty;
	TViewModelProperty<EPriority> Priority;
	FOnContentChanged OnContentChanged;

protected:
	std::weak_ptr<CEntity> Source;
};
