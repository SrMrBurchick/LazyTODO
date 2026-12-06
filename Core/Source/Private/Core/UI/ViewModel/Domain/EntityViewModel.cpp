#include "Core/UI/ViewModel/Domain/EntityViewModel.h"

CEntityViewModel::~CEntityViewModel()
{
	UnbindFromSource();
}

void CEntityViewModel::BindToSource(std::weak_ptr<CEntity>& InSource)
{
    Source = InSource;

    Title.BindCallbacks(
        [this](const std::string& Title) {
            if (auto SourcePtr = Source.lock()) {
                SourcePtr->Name = Title;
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
                SourcePtr->Description = Description;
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
                SourcePtr->State = State;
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
	Title.Unbind();
	Description.Unbind();
	State.Unbind();
}
