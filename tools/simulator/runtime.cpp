#include "runtime.h"
#include "member-spec.h"
#include <chrono>
#include <cctype>
#include <cstdio>
#include <dlfcn.h>
void FocusNativeWindow(int id);
void PlaceNativeWindow(int id, int x, int y, int width, int height);
#include <stdexcept>

namespace TeamSimulator
{
using namespace tizen_appfw;
Runtime* Runtime::sCurrent = nullptr;
Runtime& Runtime::Get()
{
  if(!sCurrent)
  {
    throw std::runtime_error("No simulator runtime");
  }
  return *sCurrent;
}
int64_t Runtime::Now()
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
    .count();
}
Runtime::Runtime(Dali::Application application, std::filesystem::path libraries)
: mApplication(application),
  mLibraries(std::move(libraries))
{
  sCurrent = this;
}
Runtime::~Runtime()
{
  if(mTimer)
  {
    mTimer.Stop();
  }
  while(!mInstances.empty())
  {
    Destroy(mInstances.begin()->first, mInstances.begin()->second->state->generation);
  }
  mTasks.clear();
  sCurrent = nullptr;
}
void Runtime::Post(std::function<void()> callback, int delayMs)
{
  mTasks.push_back({Now() + delayMs, std::move(callback)});
}
void Runtime::Start()
{
  mApplication.GetWindow().Hide();
  mTimer = Dali::Timer::New(8);
  mTimer.TickSignal().Connect(this, &Runtime::Tick);
  mTimer.Start();
  Launch(TeamSample::SHELL_ID, {});
  std::puts("TEAM_SIMULATION: real DALi, simulated Team/appfw; two member Windows plus one hidden runtime Window");
}
void Runtime::Launch(std::string id, tizen_base::Bundle data)
{
  Post([this, id = std::move(id), data = std::move(data)]
  {
    Load(id, data);
  });
}
void Runtime::Load(const std::string& id, const tizen_base::Bundle& data)
{
  if(mInstances.count(id))
  {
    return;
  }
  const auto  kind = TeamSample::FindMember(id);
  std::string name = "main";
  if(kind != TeamSample::Member::None)
  {
    name = TeamSample::Spec(kind).name;
    for(auto& letter : name)
    {
      letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
  }
  else if(id != TeamSample::SHELL_ID)
  {
    throw std::runtime_error("Unknown simulator member");
  }
  auto instance     = std::make_unique<Instance>();
  auto path         = mLibraries / ("libdali-ui-team-" + name + ".so");
  instance->library = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if(!instance->library)
  {
    throw std::runtime_error(dlerror());
  }
  auto create = reinterpret_cast<TeamCoreApplication* (*)()>(dlsym(instance->library, "TEAM_SIM_CREATE"));
  if(!create)
  {
    dlclose(instance->library);
    throw std::runtime_error("Missing TEAM_SIM_CREATE");
  }
  instance->member.reset(create());
  instance->member->mId = id;
  instance->state       = std::make_shared<RunningState>(RunningState{id, ++mGeneration});
  auto* current         = instance.get();
  mInstances[id]        = std::move(instance);
  if(auto ui = dynamic_cast<TeamUIApplication*>(current->member.get()))
  {
    Dali::BoundsInteger bounds(0, 0, 1920, 1080);
    ui->mData.SetPositionSize(bounds);
    ui->OnPreCreate();
    ui->mWindow = Dali::Window::New(("DALi Language " + name).c_str(), "", ui->mData);
    ui->mWindow.FocusChangedSignal().Connect(&current->tracker, [ui](Dali::Window, bool focused)
    {
      if(focused)
      {
        ui->OnResume();
      }
      else
      {
        ui->OnPause();
      }
    });
    ui->OnCreate();
    ui->mWindow.Show();
    const auto requested = ui->mData.GetPositionSize();
    PlaceNativeWindow(ui->mWindow.GetNativeId(), requested.x, requested.y, requested.width, requested.height);
    // A desktop WM may place the window after mapping; repeat after it handles hints.
    const auto generation = current->state->generation;
    Post([this, id, generation, requested]
    {
      auto found = mInstances.find(id);
      if(found != mInstances.end() && found->second->state->generation == generation)
      {
        if(auto member = dynamic_cast<TeamUIApplication*>(found->second->member.get()))
        {
          PlaceNativeWindow(member->GetDefaultWindow().GetNativeId(), requested.x, requested.y, requested.width,
                            requested.height);
        }
      }
    }, 300);

    ui->mWindow.Activate();
    ui->OnResume();
  }
  else if(auto view = dynamic_cast<TeamViewApplication*>(current->member.get()))
  {
    view->OnPreCreate();
    view->mView = Dali::Ui::View::New();
    view->mView.SceneConnectedSignal().Connect(&current->tracker, [this, id](Dali::Actor)
    {
      SyncView(id);
    });
    view->mView.SceneDisconnectedSignal().Connect(&current->tracker, [this, id](Dali::Actor)
    {
      SyncView(id);
    });
    view->mView.EffectiveVisibilityChangedSignal().Connect(&current->tracker, [this, id](Dali::Actor, bool)
    {
      SyncView(id);
    });
    view->OnCreate();
    current->bound = true; // Match automatic binding AFTER OnCreate returns.
    SyncView(id);
    if(!current->exiting)
    {
      view->OnAppControlReceived(TeamReceivedAppControl(data));
    }
  }
  mStarted = true;
  std::printf("SIM_LOAD %s generation=%llu\n", id.c_str(), static_cast<unsigned long long>(current->state->generation));
  std::fflush(stdout);
}
void Runtime::SyncView(const std::string& id)
{
  auto found = mInstances.find(id);
  if(found == mInstances.end())
  {
    return;
  }
  auto& instance = *found->second;
  if(!instance.bound || instance.exiting)
  {
    return;
  }
  auto       view    = dynamic_cast<TeamViewApplication*>(instance.member.get());
  const bool visible = view->mView.IsConnectedToScene() && view->mView.IsEffectivelyVisible();
  if(visible == instance.resumed)
  {
    return;
  }
  instance.resumed = visible;
  if(visible)
  {
    view->OnResume();
  }
  else
  {
    view->OnPause();
  }
}
void Runtime::Terminate(const std::string& id, uint64_t generation)
{
  auto found = mInstances.find(id);
  if(found == mInstances.end() || (generation && generation != found->second->state->generation))
  {
    return;
  }
  if(found->second->exiting)
  {
    return;
  }
  found->second->exiting = true;
  generation             = found->second->state->generation;
  Post([this, id, generation]
  {
    Destroy(id, generation);
  });
}
void Runtime::Destroy(std::string id, uint64_t generation)
{
  auto found = mInstances.find(id);
  if(found == mInstances.end() || generation != found->second->state->generation)
  {
    return;
  }
  auto instance = std::move(found->second);
  mInstances.erase(found);
  instance->tracker.DisconnectAll();
  instance->member->OnTerminate();
  instance->member.reset();
  dlclose(instance->library);
  std::printf("SIM_UNLOAD %s\n", id.c_str());
  std::fflush(stdout);
}
bool Runtime::Send(const std::string& caller, const std::string& destination, tizen_base::Bundle data)
{
  auto state = Find(destination);
  if(!state)
  {
    return false;
  }
  const auto generation = state->generation;
  Post([this, caller, destination, generation, data = std::move(data)]
  {
    auto found = mInstances.find(destination);
    if(found != mInstances.end() && !found->second->exiting && found->second->state->generation == generation)
    {
      found->second->member->OnMessageReceived(caller, data);
      if(data.GetString("event") == "focus")
      {
        if(auto ui = dynamic_cast<TeamUIApplication*>(found->second->member.get()))
        {
          FocusNativeWindow(ui->GetDefaultWindow().GetNativeId());
        }
      }
    }
  });
  return true;
}
std::shared_ptr<RunningState> Runtime::Find(const std::string& id) const
{
  auto found = mInstances.find(id);
  return found == mInstances.end() ? nullptr : found->second->state;
}
Dali::Ui::View Runtime::FindView(const std::string& id) const
{
  auto found = mInstances.find(id);
  if(found != mInstances.end() && found->second->bound)
  {
    if(auto view = dynamic_cast<TeamViewApplication*>(found->second->member.get()))
    {
      return view->mView;
    }
  }
  return {};
}
bool Runtime::Tick()
{
  const auto count = mTasks.size();
  for(std::size_t i = 0; i < count; ++i)
  {
    auto task = std::move(mTasks.front());
    mTasks.pop_front();
    if(task.due > Now())
    {
      mTasks.push_back(std::move(task));
      continue;
    }
    try
    {
      task.callback();
    }
    catch(const std::exception& error)
    {
      std::fprintf(stderr, "SIM_FATAL %s\n", error.what());
      mApplication.Quit();
      return false;
    }
  }
  if(mStarted && mInstances.empty())
  {
    std::puts("SIM_CLEAN_SHUTDOWN");
    mApplication.Quit();
    return false;
  }
  return true;
}
}

namespace tizen_appfw
{
TeamCoreApplication::~TeamCoreApplication() = default;
TeamUIApplication::~TeamUIApplication()     = default;
TeamViewApplication::~TeamViewApplication() = default;
bool TeamCoreApplication::SendMessage(const std::string& destination, tizen_base::Bundle envelope)
{
  return TeamSimulator::Runtime::Get().Send(mId, destination, std::move(envelope));
}
void TeamCoreApplication::Exit()
{
  TeamSimulator::Runtime::Get().Terminate(mId);
}
void TeamApplicationRunningContext::Terminate() const
{
  TeamSimulator::Runtime::Get().Terminate(mState->id, mState->generation);
}
std::optional<TeamApplicationRunningContext> TeamManager::FindRunningApplication(const std::string& id)
{
  auto state = TeamSimulator::Runtime::Get().Find(id);
  return state ? std::make_optional(TeamApplicationRunningContext(state)) : std::nullopt;
}
Dali::Ui::View TeamViewManager::FindView(const std::string& id)
{
  return TeamSimulator::Runtime::Get().FindView(id);
}
void TeamAppControl::SendLaunchRequest()
{
  TeamSimulator::Runtime::Get().Launch(mId, mData);
}
}
