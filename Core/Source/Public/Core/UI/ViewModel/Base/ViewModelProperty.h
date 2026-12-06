#pragma once
#include <functional>

template<typename T>
class TViewModelProperty {
public:
	using TSetter = std::function<void(const T& Data)>;
	using TGetter = std::function<const T()>;
public:
	void SetData(const T& Data) {	
		if (Setter) {
			Setter(Data);
		}
	}

	const T GetData() const {
		if (Getter) {
			return Getter();
		}

		return {};
	}

	void BindCallbacks(TSetter InSetter, TGetter InGetter) {
		Setter = InSetter;
		Getter = InGetter;
	}

	void Unbind() {
		Setter = {};
		Getter = {};
	}

private:
	TSetter Setter;
	TGetter Getter;
};
