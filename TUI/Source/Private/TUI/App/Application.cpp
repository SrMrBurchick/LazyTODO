#include "TUI/App/Application.h"
#include "TUI/System/Logger.h"
#include "TUI/Utils/ApplicationPaths.h"
#include "TUI/App/UserInterface/CLIUserInterface.h"
#include "TUI/App/UserInterface/TUIUserInterface.h"
#include "TUI/Database/SQLiteDatabase.h"
#include "TUI/Serialization/JSONConfigSerializer.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "Core/UI/ViewModel/Components/SavingComponentViewModel.h"
#include "TUI/Serialization/JSONWorkspaceSerialzier.h"

CTUIApplication::CTUIApplication()
{
	
}

CTUIApplication::~CTUIApplication()
{
	Logger::Close();
}


TResult<void> CTUIApplication::InitializePlatform()
{
	ApplicationPaths::CreateDirectories();
	const auto LogPath = ApplicationPaths::ToUtf8(ApplicationPaths::GetLogsDirectory() / "LazyTODO.log");
	Logger::SetLogType(ELogType::File, LogPath.c_str());
	DatabaseManager.RegisterDatabaseType<CSQLiteDatabase>();
	if (!Config.Initialize(new CJSONConfigSerializer(ApplicationPaths::GetConfigPath()))) {
		return TError(SError{
			.Code = EErrorCode::ConfigError,
			.Message = "Failed to initialize config"
		});
	}

	WorkspaceSerializer = std::make_shared<CJSONWorkspaceSerializer>();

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

	// TUI restoration uses its existing connect/load callback so failures can show the menu.
	if (Params.Mode == EAppMode::CLI && Config.LastActiveConnection.IsValid()) {
		auto Result = Connect(Config.LastActiveConnection);
		if (!Result) {
			LOG_CRITICAL("Failed to create database connection: %s", Result.error().Message.c_str());
			return;
		}
	}

	CWorkspaceViewModel WorkspaceViewModel;
	WorkspaceViewModel.BindToSource(&Workspace);

	CSavingComponentViewModel SavingComponentViewModel;
	SavingComponentViewModel.BindToSource(&SavingComponent);
	
	SApplicationContext Context = {
		.Application = *this,
		.WorkspaceViewModel = WorkspaceViewModel,
		.SavingComponentViewModel = SavingComponentViewModel
	};

	switch(Params.Mode) {
	case EAppMode::TUI:
		UserInterface = std::make_unique<CTUIUserInterface>(Context, Config);
		break;
	case EAppMode::CLI:
	default:
		UserInterface = std::make_unique<CCLIUserInterface>(Context);
		break;
	}

	UserInterface->Run(Params);
}
