#include "member-panel.h"
#include "team-helpers.h"
#include <team_ui_application.hpp>
#include <memory>
namespace LanguageTest
{
class HomeMember final : public tizen_appfw::TeamUIApplication
{
  std::unique_ptr<MemberPanel> mPanel;
  void                         OnPreCreate() override
  {
    ConfigureUi();
    Dali::BoundsInteger bounds(0, 0, 960, 1080);
    GetDefaultWindowData().SetPositionSize(bounds);
  }
  void OnCreate() override
  {
    mPanel = std::make_unique<MemberPanel>("HOME", true,
                                           PanelActions{[this](const std::string& target)
    {
      SendMessage(target == HOME_ID ? HOME_ID : BUXBY_ID, {{"event", "focus"}, {"target", target}});
    },
                                                        {}, [this]
    {
      Exit();
    }});
    GetDefaultWindow().Add(mPanel->Root());
    mPanel->AttachWindow(GetDefaultWindow());
    mPanel->Focus();
    Launch(BUXBY_ID);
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
      mPanel->Focus();
    }
    else if(data.GetString("event") == "quit")
    {
      Exit();
    }
  }
  void OnTerminate() override
  {
    Terminate(VIEW_ID);
    Terminate(BUXBY_ID);
    mPanel.reset();
  }
};
}
TEAM_UI_APPLICATION_REGISTER(LanguageTest::HomeMember)
