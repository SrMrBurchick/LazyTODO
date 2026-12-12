#pragma once

#include <memory>
#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include "Core/Domain/SubTask.h"
#include "Core/UI/ViewModel/Base/ViewModelProperty.h"

class CSubTaskViewModel : public CEntityViewModel {
public:
	virtual ~CSubTaskViewModel();
	virtual bool HasSource() const override { return CEntityViewModel::HasSource(); }

public:
	virtual void BindToSource(std::weak_ptr<CEntity> Source) override;
	virtual void UnbindFromSource() override;
	virtual std::string GetInfo() const override;
	virtual EEntityType GetType() const override { return EEntityType::SubTask; };
	virtual SEntityMetrics GetMetrics() const override;

private:
};
