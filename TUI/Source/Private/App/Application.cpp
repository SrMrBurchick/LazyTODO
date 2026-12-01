#include "App/Application.h"
#include "Core/System/Logger.h"
#include "App/Config.h"
#include "App/Interfaces/CLIUserInterface.h"
#include "App/Interfaces/TUIUserInterface.h"


Application::Application()
{
	
}

Application::~Application()
{
	Config::Close();
	Logger::Close();
}


ApplicationParams Application::ParseArgs(int argc, char* argv[])
{
	ApplicationParams Params;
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

void Application::Initialize()
{
	Config::Init();
	auto Connections = Config::GetConfiguredDatabases();
	for (auto Connection : Connections) {
		if (!Manager.CreateNewConnection(Connection.first, Connection.second)) {
			LOG_WARNING("Failed to create connection: %s", Connection.second.Path.c_str());
		}
	}
}

void Application::Run(int argc, char* argv[])
{
	auto Params = ParseArgs(argc, argv);
	ApplicationContext Context = {
		.DBManager = Manager
	};

	switch(Params.Mode) {
	case EAppMode::TUI:
		Logger::SetLogType(ELogType::File, "LazyTODO.log");
		UserInterface = std::make_unique<TUIUserInterface>(Context);
		break;
	case EAppMode::CLI:
	default:
		UserInterface = std::make_unique<CLIUserInterface>(Context);
		break;
	}

	UserInterface->Run(Params);
}
