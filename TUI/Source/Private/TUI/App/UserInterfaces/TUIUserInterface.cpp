#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/System/Logger.h"
#include "TUI/UI/Views/MainMenuView.h"
#include "TUI/UI/Views/WorkspaceListView.h"
#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"

CTUIUserInterface::CTUIUserInterface(const SApplicationContext& AppContext)
	: IUserInterface(AppContext)
{
	
}

CTUIUserInterface::~CTUIUserInterface()
{
	
}

void CTUIUserInterface::Run(const SApplicationParams&)
{
	auto Screen = ftxui::App::Fullscreen();
	auto MainMenu = ftxui::Make<CMainMenuView>();
	bool bShowWorkspace = false;
	MainMenu->OnAction = [&](EMainMenuAction Action) {
		switch (Action) {
		case EMainMenuAction::Continue:
			bShowWorkspace = true;
			Screen.Exit();
			break;
		case EMainMenuAction::CreateNew:
			LOG_INFO("Create New selected");
			break;
		case EMainMenuAction::Import:
			LOG_INFO("Import selected");
			break;
		}
	};
	MainMenu->OnQuit = Screen.ExitLoopClosure();
	Screen.Loop(MainMenu);

	if (bShowWorkspace) {
		auto WorkspaceList = ftxui::Make<CWorkspaceListView>();
		WorkspaceList->BindToSource(&Context.WorkspaceViewModel);
		Screen.Loop(ftxui::CatchEvent(WorkspaceList, [&](ftxui::Event Input) {
			if (Input != ftxui::Event::Character('q')) {
				return false;
			}
			Screen.Exit();
			return true;
		}));
	}
}
