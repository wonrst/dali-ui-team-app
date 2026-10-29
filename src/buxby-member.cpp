#include "member-panel.h"
#include "team-helpers.h"
#include <dali/public-api/adaptor-framework/timer.h>
#include <team_ui_application.hpp>
#include <team_view_manager.hpp>
#include <memory>
namespace LanguageTest
{
class BuxbyMember final : public tizen_appfw::TeamUIApplication, public Dali::ConnectionTracker
{
  std::unique_ptr<MemberPanel> mPanel;
  Dali::Ui::StackLayout        mRoot;
  Dali::Ui::View               mAttachedView;
  Dali::Timer                  mPoll;
  bool                         mRestarting{false};
  unsigned                     mWaitTicks{0};
  void                         OnPreCreate() override
  {
    ConfigureUi();
    Dali::BoundsInteger bounds(960, 0, 960, 1080);
    GetDefaultWindowData().SetPositionSize(bounds);
  }
  void OnCreate() override
  {
    using namespace Dali::Ui;
    mRoot = StackLayout::New(StackOrientation::VERTICAL);
    mRoot.SetRequestedWidth(MATCH_PARENT);
    mRoot.SetRequestedHeight(MATCH_PARENT);
    GetDefaultWindow().Add(mRoot);
    mPanel         = std::make_unique<MemberPanel>("BUXBY", false,
                                                   PanelActions{[this](const std::string& target)
    {
      SendMessage(target == HOME_ID ? HOME_ID : BUXBY_ID, {{"event", "focus"}, {"target", target}});
    },
                                                        [this]
    {
      RestartView();
    }, [this]
    {
      SendMessage(HOME_ID, {{"event", "quit"}});
    }});
    auto panelRoot = mPanel->Root();
    panelRoot.SetRequestedHeight(540.f);
    mRoot.Add(panelRoot);
    mPanel->AttachWindow(GetDefaultWindow());
    mPanel->Focus();
    mPoll = Dali::Timer::New(50);
    mPoll.TickSignal().Connect(this, &BuxbyMember::Poll);
    Launch(VIEW_ID);
    mPoll.Start();
  }
  bool Poll()
  {
    if(++mWaitTicks > 200)
    {
      std::fprintf(stderr, "[LANG-TEST][BUXBY] View %s timeout\n", mRestarting ? "termination" : "startup");
      mRestarting = false;
      return false;
    }
    if(mRestarting)
    {
      if(tizen_appfw::TeamManager::FindRunningApplication(VIEW_ID))
      {
        return true;
      }
      mRestarting = false;
      mWaitTicks  = 0;
      Launch(VIEW_ID);
    }
    auto view = tizen_appfw::TeamViewManager::FindView(VIEW_ID);
    if(!view)
    {
      return true;
    }
    view.SetRequestedWidth(Dali::Ui::MATCH_PARENT);
    view.SetRequestedHeight(540.f);
    mRoot.Add(view);
    mAttachedView = view;
    std::puts("[LANG-TEST][BUXBY] independent Team View attached");
    SendMessage(HOME_ID, {{"event", "focus"}, {"target", HOME_ID}});
    return false;
  }
  void RestartView()
  {
    if(mRestarting)
    {
      return;
    }
    mPanel->Focus();
    if(mAttachedView)
    {
      mAttachedView.Unparent();
    }
    mAttachedView.Reset();
    Terminate(VIEW_ID);
    mRestarting = true;
    mWaitTicks  = 0;
    mPoll.Start();
  }
  void OnLanguageChanged(const std::string&) override
  {
    if(mPanel)
    {
      mPanel->SystemChanged();
    }
  }
  void OnMessageReceived(const std::string&, const tizen_base::Bundle& data) override
  {
    if(!mPanel)
    {
      return;
    }
    if(data.GetString("event") == "focus")
    {
      GetDefaultWindow().Activate();
      if(data.GetString("target") == VIEW_ID)
      {
        SendMessage(VIEW_ID, {{"event", "focus"}});
      }
      else
      {
        mPanel->Focus();
      }
    }
  }
  void OnTerminate() override
  {
    if(mPoll)
    {
      mPoll.Stop();
    }
    DisconnectAll();
    if(mAttachedView)
    {
      mAttachedView.Unparent();
    }
    mAttachedView.Reset();
    Terminate(VIEW_ID);
    mPanel.reset();
    mRoot.Unparent();
    mRoot.Reset();
  }
};
}
TEAM_UI_APPLICATION_REGISTER(LanguageTest::BuxbyMember)
