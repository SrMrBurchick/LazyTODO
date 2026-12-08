#pragma once

#include <functional>
#include <memory>
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"

class CPopUp;

class CNewConnectionFlow {
public:
	explicit CNewConnectionFlow(CPopUp& Host);

	void Start();
	void Cancel();

	std::function<void(const SNewConnectionDraft&)> OnConfirmed;

private:
	using TDraft = std::shared_ptr<SNewConnectionDraft>;

	void ShowConnectionParams(const TDraft& Draft);
	void ShowSecurityParams(const TDraft& Draft);
	void ShowOverview(const TDraft& Draft);
	bool ShouldShowSecurityStep(const SNewConnectionDraft& Draft) const;

	CPopUp& Host;
};
