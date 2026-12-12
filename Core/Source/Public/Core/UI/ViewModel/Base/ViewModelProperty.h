#pragma once
#include <functional>

template<typename T>
class TViewModelProperty {
public:
	using TSetter = std::function<void(const T& Data)>;
	using TGetter = std::function<const T()>;
public:
	void SetData(const T& InData) {	
		if (Setter) {
			Setter(InData);
		} else {
			Data = InData;
		}
	}

	const T GetData() const {
		if (Getter) {
			return Getter();
		}

		return Data;
	}

	void BindCallbacks(TSetter InSetter, TGetter InGetter) {
		Setter = InSetter;
		Getter = InGetter;
	}

	void BindGetter(TGetter InGetter) {
		Getter = InGetter;
	}

	void Unbind() {
		Setter = {};
		Getter = {};
	}

private:
	TSetter Setter;
	TGetter Getter;
	T Data;
};
