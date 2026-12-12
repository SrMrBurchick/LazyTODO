#pragma once

#include <vector>
#include <memory>
#include "Core/UI/ViewModel/Domain/SubTaskViewModel.h"
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CTaskViewModel : public CEntityViewModel {
public:
	virtual ~CTaskViewModel();
	virtual bool HasSource() const override { return CEntityViewModel::HasSource(); }

public:
	virtual void BindToSource(std::weak_ptr<CEntity> Source) override;
	virtual void UnbindFromSource() override;
	virtual std::string GetInfo() const override;
	virtual EEntityType GetType() const override { return EEntityType::Task; };
	virtual SEntityMetrics GetMetrics() const override;

public:
	std::vector<std::shared_ptr<CSubTaskViewModel>> SubTasks;
};
