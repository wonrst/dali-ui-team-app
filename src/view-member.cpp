#include "member-panel.h"
#include <dali-ui-foundation/public-api/layouts/stack-layout-manager.h>
#include <team_view_application.hpp>
#include <memory>
namespace LanguageTest
{
class IndependentViewMember final : public tizen_appfw::TeamViewApplication
{
  std::unique_ptr<MemberPanel> mPanel;
  void                         OnCreate() override
  {
    using namespace Dali::Ui;
    mPanel    = std::make_unique<MemberPanel>("VIEW", false,
                                              PanelActions{[this](const std::string& target)
    {
      SendMessage(target == HOME_ID ? HOME_ID : BUXBY_ID, {{"event", "focus"}, {"target", target}});
    },
                                                        {}, [this]
    {
      SendMessage(HOME_ID, {{"event", "quit"}});
    }});
    auto root = GetDefaultView();
    root.AttachLayoutManager(Dali::UniquePtr<LayoutManager>(new StackLayoutManager(StackOrientation::VERTICAL, 0.f)));
    root.Add(mPanel->Root());
  }
  void OnResume() override
  {
    if(mPanel && mPanel->Root().IsConnectedToScene())
    {
      mPanel->AttachWindow(Dali::Window::Get(mPanel->Root()));
    }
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
    if(mPanel && data.GetString("event") == "focus")
    {
      mPanel->Focus();
    }
  }
  void OnTerminate() override
  {
    mPanel.reset();
  }
};
}
TEAM_VIEW_APPLICATION_REGISTER(LanguageTest::IndependentViewMember)
