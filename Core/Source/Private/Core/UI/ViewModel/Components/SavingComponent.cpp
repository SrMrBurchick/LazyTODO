#include "Core/UI/ViewModel/Components/SavingComponentViewModel.h"
#include "Core/Components/SavingComponent.h"

CSavingComponentViewModel::~CSavingComponentViewModel()
{
}	

void CSavingComponentViewModel::BindToSource(IComponent* InSource)
{
	CComponentViewModel::BindToSource(InSource);
	if (!Source) {
		return;
	}

	CSavingComponent* SavingComponent = dynamic_cast<CSavingComponent*>(Source);
	if (!SavingComponent) {
		UnbindFromSource();
		return;
	}

	bHasUnsaved.BindGetter([this]()-> bool {
		if (CSavingComponent* SavingComponent = dynamic_cast<CSavingComponent*>(Source)) {
			return SavingComponent->HasUnsavedChanges();
		}
		return false;
	});

}

void CSavingComponentViewModel::UnbindFromSource()
{
	bHasUnsaved.Unbind();
	CComponentViewModel::UnbindFromSource();
}

std::vector<TWeakEntity> CSavingComponentViewModel::GetEntities() const
{
	std::vector<TWeakEntity> Entities;
	if (CSavingComponent* SavingComponent = dynamic_cast<CSavingComponent*>(Source)) {
		for (const auto& Entity : SavingComponent->DirtyEntities) {
			Entities.push_back(Entity);
		}
	}

	return Entities;
}
