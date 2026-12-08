#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/System/Logger.h"
#include "TUI/UI/PopUps/Base/PopUp.h"
#include "TUI/UI/PopUps/Connection/Flow/NewConnectionFlow.h"
#include "TUI/UI/Screens/Workspace/WorkspaceScreen.h"
#include "TUI/UI/Views/MainMenuView.h"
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
	enum { MainMenuScreen, WorkspaceScreen };
	int ActiveScreen = MainMenuScreen;
	auto MainMenu = ftxui::Make<CMainMenuView>();
	auto Workspace = ftxui::Make<CWorkspaceScreen>();
	auto Root = ftxui::Container::Tab({MainMenu, Workspace}, &ActiveScreen);
	auto PopUp = ftxui::Make<CPopUp>(Root);
	CNewConnectionFlow NewConnectionFlow(*PopUp);

	Workspace->OnNewConnectionRequested = [&] { NewConnectionFlow.Start(); };

	MainMenu->OnAction = [&](EMainMenuAction Action) {
		switch (Action) {
		case EMainMenuAction::Continue:
			Workspace->BindToSource(&Context.WorkspaceViewModel);
			ActiveScreen = WorkspaceScreen;
			break;
		case EMainMenuAction::CreateNew:
			NewConnectionFlow.Start();
			break;
		case EMainMenuAction::Import:
			LOG_INFO("Import selected");
			break;
		}
	};
	MainMenu->OnQuit = Screen.ExitLoopClosure();
	Screen.Loop(ftxui::CatchEvent(PopUp, [&](ftxui::Event Input) {
		if (ActiveScreen != WorkspaceScreen || PopUp->IsOpen() || Input != ftxui::Event::Character('q')) {
			return false;
		}
		Screen.Exit();
		return true;
	}));
	NewConnectionFlow.Cancel();
}
