#include "runtime.h"
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <cstdio>
#include <clocale>

class Launcher : public Dali::ConnectionTracker
{
public:
  std::unique_ptr<TeamSimulator::Runtime> runtime;
  std::filesystem::path                   libraries;
  void                                    Init(Dali::Application application)
  {
    runtime = std::make_unique<TeamSimulator::Runtime>(application, libraries);
    runtime->Start();
  }
  void Terminate(Dali::Application)
  {
    runtime.reset();
  }
};
int main(int argc, char** argv)
{
  // Honor the desktop process locale before DALi snapshots its default.
  std::setlocale(LC_ALL, "");
  Launcher launcher;
  launcher.libraries = std::filesystem::canonical(argv[0]).parent_path();
  Dali::WindowData    data;
  Dali::BoundsInteger bounds(0, 0, 1, 1);
  data.SetPositionSize(bounds);
  Dali::Ui::UiConfig::New().Apply();
  auto application = Dali::Application::New(&argc, &argv, "", false, data);
  application.InitSignal().Connect(&launcher, &Launcher::Init);
  application.TerminateSignal().Connect(&launcher, &Launcher::Terminate);
  application.MainLoop();
  return 0;
}
