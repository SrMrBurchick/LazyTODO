#include "TUI/App/Application.h"
#include "TUI/System/Logger.h"
#include <iostream>

int main(int argc, char* argv[])
{
 try {
  CTUIApplication App;
  if (auto Result = App.Initialize(); !Result) {
   std::cerr << "LazyTODO: " << Result.error().Message << '\n';
   return 1;
  }
  App.Run(argc, argv);
  return 0;
 } catch (const std::exception& Error) {
  std::cerr << "LazyTODO: " << Error.what() << '\n';
  return 1;
 }
}
