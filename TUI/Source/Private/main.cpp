#include "App/Application.h"

int main(int argc, char* argv[]) {
	Application app;
	app.Initialize();
	app.Run(argc, argv);
    return 0;
}
