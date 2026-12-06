#pragma once
#include <memory>
#include <vector>
#include "Core/Domain/Base/Entity.h"
#include "Core/Domain/Task.h"

class CProject : public CEntity {
public:
	CProject();
	virtual ~CProject();

	virtual void PrintInfo() const override;

public:
	std::vector<std::shared_ptr<CTask>> Tasks;
};
