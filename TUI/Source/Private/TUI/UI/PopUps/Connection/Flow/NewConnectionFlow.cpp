#include "TUI/UI/PopUps/Connection/Flow/NewConnectionFlow.h"
#include "TUI/Utils/ApplicationPaths.h"
#include "TUI/UI/PopUps/Base/PopUp.h"
#include "TUI/UI/PopUps/Connection/Steps/ConnectionOverviewPopUpView.h"
#include "TUI/UI/PopUps/Connection/Steps/ConnectionParamsPopUpView.h"
#include "TUI/UI/PopUps/Connection/Steps/SecurityParamsPopUpView.h"

CNewConnectionFlow::CNewConnectionFlow(CPopUp& NewHost)
	: Host(NewHost)
{
}

void CNewConnectionFlow::Start()
{
	// Step callbacks keep the draft alive until the last popup closes.
	auto Draft = std::make_shared<SNewConnectionDraft>();
	Draft->LocalPath = ApplicationPaths::ToUtf8(ApplicationPaths::ResolveDatabasePath(""));
	ShowConnectionParams(Draft);
}

void CNewConnectionFlow::Cancel()
{
	Host.Close();
}

void CNewConnectionFlow::ShowConnectionParams(const TDraft& Draft)
{
	Host.Open(std::make_shared<CConnectionParamsPopUpView>(
		*Draft,
		[this] { Cancel(); },
		[this, Draft] {
			if (ShouldShowSecurityStep(*Draft)) {
				ShowSecurityParams(Draft);
			} else {
				Draft->User.clear();
				Draft->Password.clear();
				ShowOverview(Draft);
			}
		}));
}

void CNewConnectionFlow::ShowSecurityParams(const TDraft& Draft)
{
	Host.Open(std::make_shared<CSecurityParamsPopUpView>(
		*Draft,
		[this, Draft] { ShowConnectionParams(Draft); },
		[this, Draft] { ShowOverview(Draft); }));
}

void CNewConnectionFlow::ShowOverview(const TDraft& Draft)
{
	Host.Open(std::make_shared<CConnectionOverviewPopUpView>(
		*Draft,
		[this, Draft] {
			if (ShouldShowSecurityStep(*Draft)) {
				ShowSecurityParams(Draft);
			} else {
				ShowConnectionParams(Draft);
			}
		},
		[this, Draft] {
			Host.Close();
			if (auto Callback = OnConfirmed) {
				Callback(*Draft);
			}
		}));
}

bool CNewConnectionFlow::ShouldShowSecurityStep(const SNewConnectionDraft& Draft) const
{
	// Temporary UI rule to exercise both paths through the flow.
	return Draft.Type == EConnectionType::Remote;
}
