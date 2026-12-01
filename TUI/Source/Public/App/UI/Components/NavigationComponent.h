#pragma once

enum class ENavigationMode {
	Normal,
	Input,
	Undefined
};


class NavigationComponent {
public:
	~NavigationComponent();

	void SetMode(ENavigationMode NewMode);

private:
};
