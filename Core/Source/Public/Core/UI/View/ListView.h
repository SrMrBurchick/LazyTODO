#pragma once

#include "Core/UI/View/Base/View.h"

class CListView : IView {
public:
	virtual ~CListView();
	virtual TResult<void> SetData(IViewModel* ViewModel) override;
};
