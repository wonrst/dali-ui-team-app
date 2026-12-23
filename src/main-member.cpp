// SPDX-License-Identifier: Apache-2.0

// Three members share one process and use two windows.
// MainMember attaches ViewMember to the lower half of its window.
//
// +----------------+----------------+
// | MainMember     |                |
// +----------------+ WindowMember   |
// | ViewMember     |                |
// +----------------+----------------+

#include <dali-ui-foundation/dali-ui-foundation.h>
// #include <dali/public-api/actors/actor.h> // Actor::GetEffectiveLanguage()

#include <team_app_control.hpp>
#include <team_manager.hpp>
#include <team_ui_application.hpp>
#include <team_view_manager.hpp>

#include <cstdio>
#include <libintl.h>

namespace
{
using namespace Dali;
using namespace Dali::Ui;
using namespace tizen_appfw;

constexpr char DOMAIN[]    = "dali-ui-team-main";
constexpr char VIEW_ID[]   = "dali-ui-team-app.view";
constexpr char WINDOW_ID[] = "dali-ui-team-app.window";

// This UI Member inherits the system language.
// When AppFW calls OnLanguageChanged(), refresh the translations with dgettext().
class MainMember final : public TeamUIApplication, public ConnectionTracker
{
  void OnCreate() override
  {
    auto window = GetDefaultWindow();
    if(!window)
    {
      Exit();
      return;
    }

    const auto directory = GetDirectoryInfo().GetResource() + "locale";
    if(!bindtextdomain(DOMAIN, directory.c_str()) || !bind_textdomain_codeset(DOMAIN, "UTF-8"))
    {
      std::perror("Cannot bind the main catalog");
      Exit();
      return;
    }

    CreateWindowContent(window);
    UpdateText();
    window.Show();
    Launch(VIEW_ID);
  }

  void OnLanguageChanged(const std::string&) override
  {
    UpdateText();
  }

  void UpdateText()
  {
    // The main panel follows the window's system layout direction.
    mMain.SetLayoutDirection(GetDefaultWindow().GetRootLayer().GetEffectiveLayoutDirection());
    mTitle.SetText(dgettext(DOMAIN, "System language"));
    mLanguage.SetText(mMain.GetEffectiveLanguage());
    mGreeting.SetText(dgettext(DOMAIN, "Hello, world!"));
    mHint.SetText(dgettext(DOMAIN,
                          "This app has a main window, an embedded view, and a separate window. "
                          "The main window follows the system language. The other two use their own app languages."));
  }

  void OnPreCreate() override
  {
    const auto screen = WindowSystem::GetMainScreenSize();
    GetDefaultWindowData().SetPositionSize({0, 0, screen.GetWidth() / 2, screen.GetHeight()});

    if(!UiConfig::HasCurrent())
    {
      auto config = UiConfig::New();
      config.SetDefaultFocusIndicatorEnabled(false);
      config.Apply();
    }
  }

  void Launch(const char* id)
  {
    try
    {
      TeamAppControl control;
      control.SetAppId(id);
      control.SetOperation("http://tizen.org/appcontrol/operation/view");
      control.SendLaunchRequest();
    }
    catch(const TeamException& error)
    {
      std::fprintf(stderr, "Cannot launch %s: %s\n", id, error.what());
      Exit();
    }
  }

  void OnMessageReceived(const std::string& caller, const tizen_base::Bundle& message) override
  {
    const auto event = message.GetString("event");
    if(caller == VIEW_ID && event == "view-ready")
    {
      auto view = TeamViewManager::FindView(caller);
      if(!view)
      {
        Exit();
        return;
      }

      auto window = GetDefaultWindow();
      view.SetRequestedWidth(MATCH_PARENT);
      view.SetRequestedHeight(window.GetPositionSize().height / 2);
      mColumn.Add(view);
      mView = view;
      window.ResizedSignal().Connect(this, [view](Window parent, Window::WindowSize) mutable
      {
        view.SetRequestedHeight(parent.GetPositionSize().height / 2);
      });
      Launch(WINDOW_ID);
    }
    else if(caller == VIEW_ID && event == "focus")
    {
      FocusManager::Get().SetCurrentFocusView(mMain);
    }
    else if(caller == WINDOW_ID && event == "focus")
    {
      GetDefaultWindow().Activate();
    }
    else if(caller == WINDOW_ID && event == "quit")
    {
      Exit();
    }
  }

  void CreateWindowContent(Window window)
  {
    mColumn = StackLayout::New(StackOrientation::VERTICAL);
    mColumn.SetRequestedWidth(MATCH_PARENT);
    mColumn.SetRequestedHeight(MATCH_PARENT);
    window.Add(mColumn);

    mMain = StackLayout::New();
    mMain.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
    mMain.SetRequestedWidth(MATCH_PARENT);
    mMain.SetPadding(32.f);
    mMain.SetSpacing(16.f);
    mMain.SetBackgroundColor(UiColor(0x142238));
    mMain.SetFocusable(true);
    mMain.SetBorderlineColor(UiColor(0x83E4FF));
    mMain.SetBorderlineOffset(-1.f);
    mMain.FocusChangedSignal().Connect(this, [](View panel, bool focused)
    {
      panel.SetBorderlineWidth(focused ? 4.f : 0.f);
    });
    mColumn.Add(mMain);

    auto addLabel = [this](const char* family, float size)
    {
      auto label = Label::New();
      label.SetRequestedWidth(MATCH_PARENT);
      label.SetFontFamily(family);
      label.SetFontSize(size);
      label.SetTextColor(UiColor(0xEFF6FF));
      label.SetMultiLine(true);
      label.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
      mMain.Add(label);
      return label;
    };
    mTitle    = addLabel("SamsungOneUI_600", 26.f);
    mLanguage = addLabel("SamsungOneUI_500", 18.f);
    mLanguage.SetTextColor(UiColor(0x83E4FF));
    mGreeting = addLabel("SamsungOneUI_700", 36.f);
    mHint     = addLabel("SamsungOneUI_400", 18.f);

    window.InterceptKeyEventSignal().Connect(this, &MainMember::OnKey);
    FocusManager::Get().SetCurrentFocusView(mMain);
  }

  bool OnKey(Window window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return false;
    }
    const auto& key = event.GetKeyName();
    if(key == "Escape" || key == "XF86Back")
    {
      Exit();
      return true;
    }

    if(key == "Right" || event.GetLogicalKey() == "KP_Right")
    {
      return SendMessage(WINDOW_ID, {{"event", "focus"}});
    }
    if((key == "Down" || event.GetLogicalKey() == "KP_Down") && mView)
    {
      auto focus   = FocusManager::Get();
      auto current = focus.GetCurrentFocusView(window);
      if(!current || current == mMain)
      {
        return focus.RequestFocus(mView);
      }
    }
    return false;
  }

  void OnTerminate() override
  {
    DisconnectAll();
    if(!mColumn)
    {
      return;
    }
    mColumn.Unparent();

    for(const char* id : {WINDOW_ID, VIEW_ID})
    {
      try
      {
        if(auto member = TeamManager::FindRunningApplication(id))
        {
          member->Terminate();
        }
      }
      catch(const TeamException& error)
      {
        std::fprintf(stderr, "Cannot terminate %s: %s\n", id, error.what());
      }
    }
  }

  StackLayout mColumn;
  StackLayout mMain;
  View        mView;
  Label       mTitle, mLanguage, mGreeting, mHint;
};
} // namespace

TEAM_UI_APPLICATION_REGISTER(MainMember)
