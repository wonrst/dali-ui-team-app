// Host-only Team API test double. Never included by target builds or installed.
#pragma once
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali/public-api/adaptor-framework/window.h>
#include <dali/public-api/adaptor-framework/window-data.h>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace TeamSimulator
{
class Runtime;
}
namespace tizen_base
{
class Bundle
{
public:
  Bundle() = default;
  Bundle(std::initializer_list<std::pair<const std::string, std::string>> values)
  : mValues(values)
  {
  }
  std::string GetString(const std::string& key) const
  {
    auto found = mValues.find(key);
    return found == mValues.end() ? "" : found->second;
  }
  std::map<std::string, std::string> mValues;
};
}
namespace tizen_appfw
{
class TeamReceivedAppControl
{
public:
  explicit TeamReceivedAppControl(tizen_base::Bundle data)
  : mData(std::move(data))
  {
  }
  std::vector<std::string> GetExtraData(const std::string& key) const
  {
    auto value = mData.GetString(key);
    return value.empty() ? std::vector<std::string>{} : std::vector<std::string>{value};
  }

private:
  tizen_base::Bundle mData;
};
class TeamCoreApplication
{
public:
  virtual ~TeamCoreApplication();
  std::string GetAppId() const
  {
    return mId;
  }
  bool         SendMessage(const std::string& destination, tizen_base::Bundle envelope);
  void         Exit();
  virtual void OnCreate()
  {
  }
  virtual void OnTerminate()
  {
  }
  virtual void OnLanguageChanged(const std::string&)
  {
  }
  virtual void OnAppControlReceived(const TeamReceivedAppControl&)
  {
  }
  virtual void OnMessageReceived(const std::string&, const tizen_base::Bundle&)
  {
  }

private:
  friend class TeamSimulator::Runtime;
  std::string mId;
};
class TeamUIApplication : public TeamCoreApplication
{
public:
  ~TeamUIApplication() override;
  Dali::Window GetDefaultWindow() const
  {
    return mWindow;
  }
  Dali::WindowData& GetDefaultWindowData()
  {
    return mData;
  }
  virtual void OnPreCreate()
  {
  }
  virtual void OnResume()
  {
  }
  virtual void OnPause()
  {
  }

private:
  friend class TeamSimulator::Runtime;
  Dali::Window     mWindow;
  Dali::WindowData mData;
};
class TeamViewApplication : public TeamCoreApplication
{
public:
  ~TeamViewApplication() override;
  Dali::Ui::View GetDefaultView() const
  {
    return mView;
  }
  virtual void OnPreCreate()
  {
  }
  virtual void OnResume()
  {
  }
  virtual void OnPause()
  {
  }

private:
  friend class TeamSimulator::Runtime;
  Dali::Ui::View mView;
};
struct RunningState
{
  std::string id;
  uint64_t    generation;
};
class TeamApplicationRunningContext
{
public:
  explicit TeamApplicationRunningContext(std::shared_ptr<RunningState> state)
  : mState(std::move(state))
  {
  }
  std::string GetApplicationId() const
  {
    return mState->id;
  }
  void Terminate() const;

private:
  std::shared_ptr<RunningState> mState;
};
class TeamManager
{
public:
  static std::optional<TeamApplicationRunningContext> FindRunningApplication(const std::string& id);
};
class TeamViewManager
{
public:
  static Dali::Ui::View FindView(const std::string& id);
};
class TeamAppControl
{
public:
  void SetOperation(const std::string&)
  {
  }
  void SetAppId(const std::string& id)
  {
    mId = id;
  }
  void AddExtraData(const std::string& key, const std::string& value)
  {
    mData.mValues[key] = value;
  }
  void SendLaunchRequest();

private:
  std::string        mId;
  tizen_base::Bundle mData;
};
}
#define TEAM_UI_APPLICATION_REGISTER(Class)                                                             \
  extern "C" __attribute__((visibility("default"))) tizen_appfw::TeamCoreApplication* TEAM_SIM_CREATE() \
  {                                                                                                     \
    return new Class;                                                                                   \
  }
#define TEAM_VIEW_APPLICATION_REGISTER(Class) TEAM_UI_APPLICATION_REGISTER(Class)
