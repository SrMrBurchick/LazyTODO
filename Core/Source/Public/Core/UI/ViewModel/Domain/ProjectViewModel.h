#pragma once

#include <memory>
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include "Core/UI/ViewModel/Domain/TaskViewModel.h"
#include "Core/Domain/SubTask.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CProjectViewModel : public CEntityViewModel {
public:
	virtual ~CProjectViewModel();
	virtual bool HasSource() const override { return CEntityViewModel::HasSource(); }

public:
	virtual void BindToSource(std::weak_ptr<CEntity> Source) override;
	virtual void UnbindFromSource() override;
	virtual std::string GetInfo() const override;
	virtual EEntityType GetType() const override { return EEntityType::Project; };
	virtual SEntityMetrics GetMetrics() const override;

public:
	std::vector<std::shared_ptr<CTaskViewModel>> Tasks;
};
