#pragma once
#include "team-sim.hpp"
#include <dali/devel-api/adaptor-framework/application.h>
#include <dali/public-api/adaptor-framework/timer.h>
#include <deque>
#include <filesystem>

namespace TeamSimulator
{
class Runtime : public Dali::ConnectionTracker
{
public:
  Runtime(Dali::Application application, std::filesystem::path libraries);
  ~Runtime();
  void Start();
  void Launch(std::string id, tizen_base::Bundle data);
  void Terminate(const std::string& id, uint64_t generation = 0);
  bool Send(const std::string& caller, const std::string& destination, tizen_base::Bundle data);
  std::shared_ptr<tizen_appfw::RunningState> Find(const std::string& id) const;
  Dali::Ui::View                             FindView(const std::string& id) const;
  static Runtime&                            Get();

private:
  struct Instance
  {
    void*                                             library{nullptr};
    std::unique_ptr<tizen_appfw::TeamCoreApplication> member;
    std::shared_ptr<tizen_appfw::RunningState>        state;
    Dali::ConnectionTracker                           tracker;
    bool                                              bound{false}, resumed{false}, exiting{false};
  };
  struct Task
  {
    int64_t               due;
    std::function<void()> callback;
  };
  void                                             Post(std::function<void()> callback, int delayMs = 0);
  void                                             Load(const std::string& id, const tizen_base::Bundle& data);
  void                                             Destroy(std::string id, uint64_t generation);
  void                                             SyncView(const std::string& id);
  bool                                             Tick();
  static int64_t                                   Now();
  Dali::Application                                mApplication;
  std::filesystem::path                            mLibraries;
  Dali::Timer                                      mTimer;
  std::map<std::string, std::unique_ptr<Instance>> mInstances;
  std::deque<Task>                                 mTasks;
  uint64_t                                         mGeneration{0};
  bool                                             mStarted{false};
  static Runtime*                                  sCurrent;
};
}
