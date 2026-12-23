// SPDX-License-Identifier: Apache-2.0
#include <dali-ui-foundation/dali-ui-foundation.h>
// #include <dali/public-api/actors/actor.h>                          // Actor::SetLanguage(), Actor::GetEffectiveLanguage()
// #include <dali/public-api/adaptor-framework/locale/locale-utils.h> // LocaleUtils::GetLayoutDirection()

#include <team_application_locale.hpp>
#include <team_exception.hpp>
#include <team_ui_application.hpp>

#include <array>
#include <cstdio>
#include <iterator>

namespace
{
using namespace Dali;
using namespace Dali::Ui;
using namespace tizen_appfw;

constexpr char DOMAIN[]  = "dali-ui-team-window";
constexpr char MAIN_ID[] = "dali-ui-team-app";

struct Language
{
  const char* locale;
  const char* name;
};

constexpr Language LANGUAGES[] = {
  {"en_US.UTF-8", "English"},
  {"ko_KR.UTF-8", "Korean"},
  {"ar_AE.UTF-8", "Arabic"},
};

// This UI Member lets the user choose a language for a separate window.
// Setting the language on GetDefaultWindow().GetRootLayer() applies it to the entire window.
class WindowMember final : public TeamUIApplication, public ConnectionTracker
{
  void OnCreate() override
  {
    auto window = GetDefaultWindow();
    if(!window)
    {
      Exit();
      return;
    }

    try
    {
      TeamLocale::BindDomainUTF8(DOMAIN, GetDirectoryInfo().GetResource() + "locale");
      TeamLocale::GetApplicationLocale(*this).SetDefaultDomain(DOMAIN);
    }
    catch(const TeamException& error)
    {
      std::fprintf(stderr, "Cannot bind the Window catalog: %s\n", error.what());
      Exit();
      return;
    }

    CreateMenu(window);
    ChangeLanguage(LANGUAGES[0].locale);
    window.Show();
    FocusManager::Get().SetCurrentFocusView(mButtons.front());

    // Return focus to MainMember after the new window opens.
    if(!SendMessage(MAIN_ID, {{"event", "focus"}}))
    {
      Exit();
    }
  }

  void ChangeLanguage(const char* language)
  {
    auto& locale    = TeamLocale::GetApplicationLocale(*this);
    auto  root      = GetDefaultWindow().GetRootLayer();
    bool  available = true;
    try
    {
      locale.SetLanguage(language);

      // Set the language and matching layout direction on the root layer so children inherit both.
      root.SetLanguage(language);
      root.SetLayoutDirection(Dali::LocaleUtils::GetLayoutDirection(language));
    }
    catch(const TeamException& error)
    {
      available = false;
      std::fprintf(stderr, "Cannot select %s: %s\n", language, error.what());
    }

    mTitle.SetText(locale.GetText("Window Member"));
    mLanguage.SetText(root.GetEffectiveLanguage());
    mGreeting.SetText(locale.GetText("Hello, world!"));
    const char* instructions =
      available ? "Use Up and Down to choose a language, then press Enter." : "This language is unavailable.";
    mHint.SetText(locale.GetText(instructions));

    const auto selected = root.GetLanguage();
    for(std::size_t i = 0; i < mButtons.size(); ++i)
    {
      mButtons[i].SetText(locale.GetText(LANGUAGES[i].name));
      mButtons[i].SetBackgroundColor(UiColor(selected == LANGUAGES[i].locale ? 0x13715D : 0x293E52));
    }
  }

  void OnPreCreate() override
  {
    // An independent window lets the TV compositor activate each window separately.
    const auto screen    = WindowSystem::GetMainScreenSize();
    const auto leftWidth = screen.GetWidth() / 2;
    GetDefaultWindowData().SetPositionSize({leftWidth, 0, screen.GetWidth() - leftWidth, screen.GetHeight()});
  }

  void CreateMenu(Window window)
  {
    auto panel = View::New();
    panel.SetRequestedWidth(MATCH_PARENT);
    panel.SetRequestedHeight(MATCH_PARENT);
    panel.SetBackgroundColor(UiColor(0x142A32));
    window.Add(panel);

    panel.AttachLayoutManager(UniquePtr<LayoutManager>(new StackLayoutManager(StackOrientation::VERTICAL, 10.f)));
    panel.SetPadding(24.f);

    auto addLabel = [&panel](const char* family, float size)
    {
      auto label = Label::New();
      label.SetRequestedWidth(MATCH_PARENT);
      label.SetFontFamily(family);
      label.SetFontSize(size);
      label.SetTextColor(UiColor(0xEFF6FF));
      label.SetMultiLine(true);
      label.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
      panel.Add(label);
      return label;
    };
    mTitle    = addLabel("SamsungOneUI_600", 24.f);
    mLanguage = addLabel("SamsungOneUI_500", 17.f);
    mLanguage.SetTextColor(UiColor(0x84E8CB));
    mGreeting = addLabel("SamsungOneUI_700", 30.f);
    mHint     = addLabel("SamsungOneUI_400", 17.f);

    for(std::size_t i = 0; i < mButtons.size(); ++i)
    {
      auto button = addLabel("SamsungOneUI_500", 20.f);
      button.SetRequestedHeight(104.f);
      button.SetVerticalTextAlignment(Text::Alignment::CENTER);
      button.SetPadding(20.f, 0.f);
      button.SetCornerRadius(10.f);
      button.SetBorderlineColor(UiColor(0x83E4FF));
      button.SetBorderlineOffset(-1.f);
      button.FocusChangedSignal().Connect(this, [](View view, bool focused)
      {
        view.SetBorderlineWidth(focused ? 4.f : 0.f);
      });
      button.AsInteractive().ClickedSignal().Connect(this, [this, i](View, InputEvent)
      {
        ChangeLanguage(LANGUAGES[i].locale);
      });
      // UiConfig can outlive the member library, so handle keypad Enter on the button.
      button.KeyEventSignal().Connect(this, [this, i](View, KeyEvent event)
      {
        if(event.GetKeyName() != "KP_Enter" || event.GetState() != KeyEvent::UP)
        {
          return false;
        }
        ChangeLanguage(LANGUAGES[i].locale);
        return true;
      });
      mButtons[i] = button;
    }

    window.InterceptKeyEventSignal().Connect(this, &WindowMember::OnKey);
  }

  void OnMessageReceived(const std::string& caller, const tizen_base::Bundle& message) override
  {
    if(caller == MAIN_ID && message.GetString("event") == "focus")
    {
      GetDefaultWindow().Activate();
    }
  }

  bool OnKey(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return false;
    }
    const auto& key = event.GetKeyName();
    if(key == "Escape" || key == "XF86Back")
    {
      return SendMessage(MAIN_ID, {{"event", "quit"}});
    }

    if(key == "Left" || event.GetLogicalKey() == "KP_Left")
    {
      return SendMessage(MAIN_ID, {{"event", "focus"}});
    }
    return false;
  }

  void OnTerminate() override
  {
    DisconnectAll();
  }

  Label                                   mTitle, mLanguage, mGreeting, mHint;
  std::array<Label, std::size(LANGUAGES)> mButtons;
};
} // namespace

TEAM_UI_APPLICATION_REGISTER(WindowMember)
