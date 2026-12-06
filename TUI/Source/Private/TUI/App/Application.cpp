#include "TUI/App/Application.h"
#include "TUI/System/Logger.h"
#include "TUI/App/UserInterface/CLIUserInterface.h"
#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/Database/SQLiteDatabase.h"
#include "TUI/Serrialization/JSONSerrializer.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"


CTUIApplication::CTUIApplication()
{
	
}

CTUIApplication::~CTUIApplication()
{
	Logger::Close();
}


TResult<void> CTUIApplication::InitializePlatform()
{
	DatabaseManager.RegisterDatabaseType<CSQLiteDatabase>();
	if (!Config.Initialize(new CJSONSerrializer())) {
		return TError(SError{
			.Code = EErrorCode::ConfigError,
			.Message = "Failed to initialize config"
		});
	}

	return {};
}


SApplicationParams CTUIApplication::ParseArgs(int argc, char* argv[])
{
	SApplicationParams Params;
	Params.Mode = argc > 1 ? EAppMode::CLI : EAppMode::TUI;

    if ((argc - 2) % 2 != 0) {
		return Params;
    }

	Params.Command = argv[1];

	for (int i = 2; i < argc; i += 2) {
		Params.CLIArgs.insert(std::make_pair(argv[i], argv[i+1]));
	}

	return Params;
}

void CTUIApplication::Run(int argc, char* argv[])
{
	auto Params = ParseArgs(argc, argv);

	SConnection DefaultConnection;
	DefaultConnection.Connection.Type = EConnectionType::Local;
	DefaultConnection.Database.Type = EDatabaseType::SQLite;
	DefaultConnection.Database.Params.Type = EConnectionType::Local;
	SLocalParams LocalParams;
	LocalParams.Path = DEFAULT_DATABASE;
	DefaultConnection.Database.Params.Params.emplace<SLocalParams>(LocalParams);
	auto Result = ConnectionsManager.GetActiveConnection();
	if (!Result) {
		LOG_CRITICAL("Failed to create database connection: %s", Result.error().Message.c_str());
		return;
	}

	if (!Result.value()->Connect()) {
		LOG_CRITICAL("Failed to connect to database");
		return;
	}

	auto LoadingResult = Result.value()->LoadWorkspace(Workspace);
	if (!LoadingResult) {
		LOG_CRITICAL("Failed to load workspace: %s", LoadingResult.error().Message.c_str());
		return;
	}

	CWorkspaceViewModel WorkspaceViewModel;
	WorkspaceViewModel.BindToSource(&Workspace);
	
	SApplicationContext Context = {
		.Application = *this,
		.WorkspaceViewModel = WorkspaceViewModel
	};

	switch(Params.Mode) {
	case EAppMode::TUI:
		Logger::SetLogType(ELogType::File, "LazyTODO.log");
		UserInterface = std::make_unique<CTUIUserInterface>(Context);
		break;
	case EAppMode::CLI:
	default:
		UserInterface = std::make_unique<CCLIUserInterface>(Context);
		break;
	}

	UserInterface->Run(Params);
}
