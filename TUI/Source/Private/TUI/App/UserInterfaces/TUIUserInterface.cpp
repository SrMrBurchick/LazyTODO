#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/System/Logger.h"
#include "TUI/UI/PopUps/Base/PopUp.h"
#include "TUI/UI/PopUps/Connection/Flow/NewConnectionFlow.h"
#include "TUI/UI/PopUps/Connection/Views/ConfiguredConnectionsPopUpView.h"
#include "TUI/UI/Screens/Workspace/WorkspaceScreen.h"
#include "TUI/UI/Views/MainMenuView.h"
#include "TUI/UI/PopUps/Connection/Model/NewConnectionDraft.h"
#include "Core/System/Connection/Types.h"
#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "Core/App/Application.h"

CTUIUserInterface::CTUIUserInterface(const SApplicationContext& AppContext, const CConfig& NewConfig)
	: IUserInterface(AppContext), Config(NewConfig)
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
	MainMenu->RefreshItems(Config.LastActiveConnection.IsValid());
	auto Workspace = ftxui::Make<CWorkspaceScreen>();
	auto Root = ftxui::Container::Tab({MainMenu, Workspace}, &ActiveScreen);
	auto PopUp = ftxui::Make<CPopUp>(Root);
	auto& ContextRef = Context;
	CNewConnectionFlow NewConnectionFlow(*PopUp);
	NewConnectionFlow.OnConfirmed = [ContextRef](const SNewConnectionDraft& DraftConnection){
		SConnection NewConnection;
		NewConnection.Connection.Type = DraftConnection.Type;
		switch(DraftConnection.Type) {
		case EConnectionType::Local:
			{
				SLocalParams Params;
				Params.Path = DraftConnection.LocalPath;
				NewConnection.Connection.Params.emplace<SLocalParams>(Params);
				NewConnection.Database.Type = DraftConnection.LocalDatabaseType;
				NewConnection.Database.Params.Type = EConnectionType::Local;
				NewConnection.Database.Params.Params.emplace<SLocalParams>(Params);
				NewConnection.Database.SecurityParams = {};
			}
			break;
		case EConnectionType::Remote:
			{
				SRemoteParams Params;
				Params.Port = DraftConnection.RemotePort;
				Params.URL = DraftConnection.RemoteUrl;
				NewConnection.Connection.Params.emplace<SRemoteParams>(Params);
			}
			break;
		}

		auto Result = ContextRef.Application.AddConnection(NewConnection);
		if (!Result) {
			LOG_WARNING("Failed to add connection! %s", Result.error().Message.c_str());
			// Notify error
		} else {
			auto ConfigResult = ContextRef.Application.Save();
			if (!ConfigResult) {
				LOG_WARNING("Failed to save! %s", ConfigResult.error().Message.c_str());
				// Notify errror
			}
			// Notify success
		}
	};

	OnConnectionSelected = [ContextRef](const SConnection& Connection) {
		auto Result = ContextRef.Application.Connect(Connection);
		if (!Result) {
			LOG_WARNING("Failed to connect");
		}
	};

	Workspace->OnNewConnectionRequested = [&] { NewConnectionFlow.Start(); };

	MainMenu->OnAction = [&](EMainMenuAction Action) {
		switch (Action) {
		case EMainMenuAction::Continue:
			Workspace->BindToSource(&Context.WorkspaceViewModel);
			ActiveScreen = WorkspaceScreen;
			break;
		case EMainMenuAction::Open: {
			const auto Configured = Config.GetConfiguredConnections();
			const auto Connections = Configured
				? std::span<const SConnection>(Configured->get())
				: std::span<const SConnection>{};
			auto Dialog = std::make_shared<CConfiguredConnectionsPopUpView>(Connections);
			Dialog->OnConnectionSelected = [this, Menu = MainMenu.get()](const SConnection& Connection) {
				if (OnConnectionSelected) {
					OnConnectionSelected(Connection);
				}
				Menu->RefreshItems(Config.LastActiveConnection.IsValid());
			};
			PopUp->Open(std::move(Dialog));
			break;
		}
		case EMainMenuAction::CreateNew:
			NewConnectionFlow.Start();
			break;
		case EMainMenuAction::Import:
			LOG_INFO("Import selected");
			break;
		}
	};
	NewConnectionFlow.OnConfirmed = {};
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
