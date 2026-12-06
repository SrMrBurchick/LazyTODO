#pragma once
#include "Core/System/Error.h"
#include <memory>

class IViewModel {
public:
	virtual ~IViewModel() = default;

public:
	virtual bool HasSource() const = 0;
	virtual void UnbindFromSource() = 0;
};
