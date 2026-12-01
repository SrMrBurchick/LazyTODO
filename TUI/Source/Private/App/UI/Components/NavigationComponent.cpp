#include "App/UI/Components/NavigationComponent.h"

NavigationComponent::~NavigationComponent()
{
	
}

void NavigationComponent::SetMode(ENavigationMode NewMode)
{
	switch(NewMode) {
	case ENavigationMode::Normal:
		break;
	case ENavigationMode::Input:
		break;
	default:
		break;
	}
}
