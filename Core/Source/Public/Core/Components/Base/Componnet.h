#pragma once
#include "Core/System/Error.h"

class IComponnet {
public:
	virtual ~IComponnet() = default;
	virtual TResult<void> Initialize() = 0;
};
