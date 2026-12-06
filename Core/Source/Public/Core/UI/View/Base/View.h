#pragma once
#include "Core/System/Error.h"

class IViewModel;

class IView {
public:
	virtual ~IView() = default;
	virtual TResult<void> SetData(IViewModel* ViewModel) = 0;
};
