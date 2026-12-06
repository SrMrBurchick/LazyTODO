#include "TUI/App/Application.h"
#include "TUI/System/Logger.h"

int main(int argc, char* argv[]) {
	CTUIApplication App;
	if (App.Initialize()) {
		App.Run(argc, argv);
	} else {
		LOG_WARNING("Failed to initialize application");
	}

    return 0;
}
