// SPDX-License-Identifier: Apache-2.0
#include <dali-ui-foundation/dali-ui-foundation.h>
// #include <dali/public-api/actors/actor.h>                          // Actor::SetLanguage(), Actor::GetEffectiveLanguage()
// #include <dali/public-api/adaptor-framework/locale/locale-utils.h> // LocaleUtils::GetLayoutDirection()

#include <team_application_locale.hpp>
#include <team_exception.hpp>
#include <team_view_application.hpp>

#include <array>
#include <cstdio>
#include <iterator>

namespace
{
using namespace Dali;
using namespace Dali::Ui;
using namespace tizen_appfw;

constexpr char DOMAIN[] = "dali-ui-team-view";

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

// This View Member lets the user choose a language for the embedded View.
// Setting the language on GetDefaultView() limits it to this View and its descendants.
class ViewMember final : public TeamViewApplication, public ConnectionTracker
{
  void OnCreate() override
  {
    auto root = GetDefaultView();
    if(!root)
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
      std::fprintf(stderr, "Cannot bind the View catalog: %s\n", error.what());
      Exit();
      return;
    }

    CreateMenu(root);
    ChangeLanguage(LANGUAGES[0].locale);
    if(!SendMessage("dali-ui-team-app", {{"event", "view-ready"}}))
    {
      Exit();
    }
  }

  void ChangeLanguage(const char* language)
  {
    auto& locale    = TeamLocale::GetApplicationLocale(*this);
    auto  root      = GetDefaultView();
    bool  available = true;
    try
    {
      locale.SetLanguage(language);

      // Set the language and matching layout direction on the View root so children inherit both.
      root.SetLanguage(language);
      root.SetLayoutDirection(Dali::LocaleUtils::GetLayoutDirection(language));
    }
    catch(const TeamException& error)
    {
      available = false;
      std::fprintf(stderr, "Cannot select %s: %s\n", language, error.what());
    }

    mTitle.SetText(locale.GetText("View Member"));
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

  void CreateMenu(View root)
  {
    root.SetBackgroundColor(UiColor(0x0E192A));
    root.AttachLayoutManager(UniquePtr<LayoutManager>(new StackLayoutManager(StackOrientation::VERTICAL, 10.f)));
    root.SetPadding(24.f);

    auto addLabel = [&root](const char* family, float size)
    {
      auto label = Label::New();
      label.SetRequestedWidth(MATCH_PARENT);
      label.SetFontFamily(family);
      label.SetFontSize(size);
      label.SetTextColor(UiColor(0xEFF6FF));
      label.SetMultiLine(true);
      label.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
      root.Add(label);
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
      button.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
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

    mButtons.front().KeyEventSignal().Connect(this, [this](View, KeyEvent event)
    {
      return event.GetState() == KeyEvent::DOWN &&
             (event.GetKeyName() == "Up" || event.GetLogicalKey() == "KP_Up") &&
             SendMessage("dali-ui-team-app", {{"event", "focus"}});
    });
  }

  Label                                   mTitle, mLanguage, mGreeting, mHint;
  std::array<Label, std::size(LANGUAGES)> mButtons;
};
} // namespace

TEAM_VIEW_APPLICATION_REGISTER(ViewMember)
