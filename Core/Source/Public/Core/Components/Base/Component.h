#pragma once
#include "Core/System/Error.h"

class IComponent {
public:
	virtual ~IComponent() = default;
	virtual TResult<void> Initialize() = 0;
};
