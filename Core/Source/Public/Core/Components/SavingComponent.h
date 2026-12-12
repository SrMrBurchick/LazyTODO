#pragma once
#include <memory>
#include <set>
#include "Core/Components/Base/Component.h"
#include "Core/Domain/Base/Entity.h"

class CWorkspace;
class IConnection;
using TWeakEntity = std::weak_ptr<CEntity>;

class CSavingComponent : public IComponent {
public:
	virtual ~CSavingComponent();
	virtual TResult<void> Initialize() override;
	inline constexpr bool HasUnsavedChanges() const { return !DirtyEntities.empty(); }

public:
	TResult<void> SaveChanges(const CWorkspace& Workspace, IConnection* Connection);
	void SearchForDirtyEntities(const CWorkspace& Workspace);

protected:

private:
	std::set<TWeakEntity,std::owner_less<TWeakEntity>> DirtyEntities;
	friend class CSavingComponentViewModel;
};

