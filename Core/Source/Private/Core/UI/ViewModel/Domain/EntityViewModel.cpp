#include "Core/UI/ViewModel/Domain/EntityViewModel.h"
#include <format>

CEntityViewModel::~CEntityViewModel()
{
	UnbindFromSource();
}

void CEntityViewModel::BindToSource(std::weak_ptr<CEntity> InSource)
{
	if (Source.lock()) {
		UnbindFromSource();
	}

    Source = InSource;
	auto SourcePtr = Source.lock();
	SourcePtr->OnBeginDestroy = [this]() {
		UnbindFromSource();
	};

	Title.SetData(SourcePtr->Name);
	Description.SetData(SourcePtr->Description);

    Title.BindCallbacks(
        [this](const std::string& Title) {
            if (auto SourcePtr = Source.lock()) {
                SourcePtr->SetName(Title);
            }
        },
        [this]() -> std::string {
            if (auto SourcePtr = Source.lock()) {
                return SourcePtr->Name;
            }

            return {};
        }
    );

	Description.BindCallbacks(
        [this](const std::string& Description) {
            if (auto SourcePtr = Source.lock()) {
                SourcePtr->SetDescription(Description);
            }
        },
        [this]() -> std::string {
            if (auto SourcePtr = Source.lock()) {
                return SourcePtr->Description;
            }

            return {};
        }
    );

 	State.BindCallbacks(
        [this](const EEntityState& State) {
            if (auto SourcePtr = Source.lock()) {
                SourcePtr->SetState(State);
            }
        },
        [this]() -> EEntityState {
            if (auto SourcePtr = Source.lock()) {
                return SourcePtr->State;
            }

            return {};
        }
    );


}

void CEntityViewModel::UnbindFromSource()
{
	auto SourcePtr = Source.lock();
	SourcePtr->OnBeginDestroy = {};
	Title.Unbind();
	Description.Unbind();
	State.Unbind();
}


std::string CEntityViewModel::GetInfo() const
{
	return std::format("{} : {}", Title.GetData(), Description.GetData());
}
