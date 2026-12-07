#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/System/Logger.h"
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

	MainMenu->OnAction = [&](EMainMenuAction Action) {
		switch (Action) {
		case EMainMenuAction::Continue:
			Workspace->BindToSource(&Context.WorkspaceViewModel);
			ActiveScreen = WorkspaceScreen;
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
	Screen.Loop(ftxui::CatchEvent(Root, [&](ftxui::Event Input) {
		if (ActiveScreen != WorkspaceScreen || Input != ftxui::Event::Character('q')) {
			return false;
		}
		Screen.Exit();
		return true;
	}));
}
