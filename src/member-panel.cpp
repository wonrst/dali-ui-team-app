#include "member-panel.h"
#include "text-language.h"
#include "font-alias.h"
#include <dali-ui-foundation/public-api/views/text-controls/input-field.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-editor.h>
#include <dali-ui-foundation/public-api/focus-manager/focus-manager.h>
#include <dali-ui-foundation/public-api/layouts/stack-layout-params.h>
#include <dali-ui-foundation/public-api/views/effects/overlay-effect.h>
#include <dali/public-api/events/key-event.h>
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <sstream>
#include <unistd.h>

namespace LanguageTest
{
using namespace Dali;
using namespace Dali::Ui;
namespace
{
constexpr const char* PAGES[]{"SID_OVERVIEW", "SID_FONTS", "SID_FEATURES"};
}
MemberPanel::MemberPanel(std::string name, bool systemDefault, PanelActions actions)
: mName(std::move(name)),
  mLanguage(mName == "BUXBY" ? "ja-JP" : "zh-CN"),
  mDefault(systemDefault),
  mActions(std::move(actions))
{
  InitializeTranslations(LOCALE_DIR);
  mRoot = StackLayout::New(StackOrientation::VERTICAL);
  mRoot.SetName((mName + "-root").c_str());
  mRoot.SetRequestedWidth(MATCH_PARENT);
  mRoot.SetRequestedHeight(MATCH_PARENT);
  mRoot.SetPadding(20.f, 20.f, 12.f, 12.f);
  mRoot.SetSpacing(8.f);
  mRoot.SetBackgroundColor(UiColor(mName == "HOME" ? 0x101C2E : mName == "BUXBY" ? 0x17283D : 0x18372F));
  if(!mDefault)
  {
    mRoot.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  }
  auto title = Text(mRoot, "SID_TITLE", 25.f, Role::Ui, false, 36.f, "title", 700);
  title.SetTextColor(UiColor(0xB7EAD9));
  mStatus = Text(mRoot, "", 14.f, Role::Diagnostic, false, 48.f, "status");
  mStatus.SetMultiLine(true);
  if(mDefault)
  {
    Text(mRoot, "SID_SYSTEM_READONLY", 17.f, Role::Ui, false, 42.f, "system-readonly", 500);
  }
  else
  {
    auto controls = Row(mRoot);
    mFocusEntry = Button(controls, "SID_LANGUAGE", "language", [this]
    {
      Edit("language");
    });
    Button(controls, "SID_DIRECTION", "direction", [this]
    {
      UpdateDirection(!mRtl);
    });
    if(mName == "BUXBY")
    {
      Button(controls, "SID_MEMBER", "restart-view", [this]
      {
        mActions.restartView();
      });
    }
  }
  auto tabs = Row(mRoot);
  for(unsigned i = 0; i < std::size(PAGES); ++i)
  {
    auto tab = Button(tabs, PAGES[i], "page-" + std::to_string(i), [this, i]
    {
      ShowPage(i);
    });
    if(mDefault && i == 0)
    {
      mFocusEntry = tab;
    }
    View v = tab;
    mPageTabs.emplace_back(v);
  }
  mScroll = ScrollView::New();
  mScroll.SetRequestedWidth(MATCH_PARENT);
  mScroll.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
  mScroll.SetScrollDirection(ScrollDirection::Vertical);

  mRoot.Add(mScroll);
  mHint = Text(mRoot, "SID_HINT", 14.f, Role::Ui, false, 32.f);
  mHint.SetMultiLine(true);
  BuildPage();
  UpdateStatus();
  std::printf("[LANG-TEST][%s] create type=%s pid=%ld system=%s explicit=%s\n", mName.c_str(),
              mName == "VIEW" ? "View" : "Window", long(getpid()), SystemLanguage().c_str(),
              mDefault ? "<default>" : mLanguage.c_str());
}
MemberPanel::~MemberPanel()
{
  DisconnectAll();
  mRoot.Unparent();
  mTexts.clear();
  std::printf("[LANG-TEST][%s] destroy pid=%ld\n", mName.c_str(), long(getpid()));
  std::fflush(stdout);
}
std::string MemberPanel::EffectiveLanguage() const
{
  return mDefault ? SystemLanguage() : mLanguage;
}
std::string MemberPanel::Tr(const std::string& id) const
{
  return GetText(DOMAIN, id, EffectiveLanguage());
}
void MemberPanel::Register(View view, std::string id, std::string name, Role role)
{
  view.SetName((mName + "/" + name).c_str());
  if(!mDefault)
  {
    SetTextLanguage(view, mLanguage);
  }
  mTexts.push_back({WeakHandle<View>(view), std::move(id), role});
}
Label MemberPanel::Text(View parent, const std::string& id, float size, Role role, bool async, float height,
                        const std::string& name, unsigned weight)
{
  auto label = Label::New();
  label.SetRequestedWidth(MATCH_PARENT);
  label.SetRequestedHeight(height);
  label.SetFontSize(size);
  label.SetTextColor(UiColor(0xEDF4FF));
  label.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
  SetFontAlias(label, weight ? weight : mAliasWeight);
  const bool sample = role == Role::Fixed || role == Role::Localized;
  if(sample)
  {
    label.SetFocusable(true);
    label.SetBorderlineColor(UiColor(0xA6F5D7));
    label.FocusChangedSignal().Connect(this, &MemberPanel::FocusChanged);
  }
  Register(label, id, name.empty() ? id + "-" + std::to_string(++mSerial) : name, role);
  if(!id.empty())
  {
    label.SetText(Tr(id).c_str());
  }
  if(async)
  {
    label.SetAsyncRendering(true);
  }
  if(parent)
  {
    parent.Add(label);
  }
  return label;
}
StackLayout MemberPanel::Row(View parent)
{
  auto row = StackLayout::New(StackOrientation::HORIZONTAL);
  row.SetRequestedWidth(MATCH_PARENT);
  row.SetSpacing(8.f);
  parent.Add(row);
  return row;
}
InteractiveView MemberPanel::Button(StackLayout row, const std::string& id, const std::string& name,
                                    std::function<void()> action)
{
  auto button = InteractiveView::New();
  button.SetName((mName + "/" + name).c_str());
  button.SetRequestedHeight(42.f);
  button.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
  button.SetBackgroundColor(UiColor(0x2A4257));
  button.SetCornerRadius(9.f);
  button.SetBorderlineColor(UiColor(0xA6F5D7));
  button.SetBorderlineOffset(-1.f);
  button.SetStateEffect(OverlayEffect::Plain().Configure().SetOverlayColor(UiColor(0xFFFFFF, 0.12f)).Build());
  button.FocusChangedSignal().Connect(this, &MemberPanel::FocusChanged);
  button.ClickedSignal().Connect(this, [action = std::move(action)](View, InputEvent)
  {
    action();
  });
  row.Add(button);
  auto caption = Text(button, id, 17.f, Role::Ui, false, 42.f, "", 500);
  caption.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  caption.SetVerticalTextAlignment(Text::Alignment::CENTER);
  return button;
}
void MemberPanel::Prune()
{
  mTexts.erase(std::remove_if(mTexts.begin(), mTexts.end(),
                              [](const auto& entry)
  {
    return !entry.weak.GetHandle();
  }),
               mTexts.end());
}
void MemberPanel::ShowPage(unsigned page)
{
  if(mPage == page)
  {
    return;
  }
  if(!mEditing.empty())
  {
    mEditing.clear();
    mHint.SetText(Tr("SID_HINT").c_str());
  }
  mAliasWeight = 400;
  mPage        = page;
  BuildPage();
}
void MemberPanel::BuildPage()
{
  // Page navigation may replace controls. Language updates never call this path.
  if(mBody)
  {
    mBody.Unparent();
  }
  mBody.Reset();
  mBody = StackLayout::New(StackOrientation::VERTICAL);
  mBody.SetRequestedWidth(MATCH_PARENT);
  mBody.SetSpacing(10.f);
  mScroll.SetContent(mBody);
  mScroll.SetScrollPosition(Vector2::ZERO);
  Prune();
  for(unsigned i = 0; i < mPageTabs.size(); ++i)
  {
    if(auto tab = mPageTabs[i].GetHandle())
    {
      tab.SetBackgroundColor(UiColor(i == mPage ? 0x437662 : 0x2A4257));
    }
  }
  if(mPage == 0)
  {
    Text(mBody, "SID_WELCOME", 32.f, Role::Localized, false, 64.f, "welcome", 600);
    auto description = Text(mBody, "SID_DESCRIPTION", 20.f, Role::Localized, false, 42.f, "description");
    description.SetMultiLine(true);
    auto     cards = Row(mBody);
    unsigned i     = 0;
    for(const char* id : {"SID_MOVIES", "SID_MUSIC", "SID_EXPLORE"})
    {
      auto card = StackLayout::New(StackOrientation::VERTICAL);
      card.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
      card.SetPadding(10.f);
      card.SetSpacing(6.f);
      card.SetBackgroundColor(UiColor(i++ == 0 ? 0x37556C : i == 2 ? 0x51465E : 0x2C5A50));
      card.SetCornerRadius(14.f);
      cards.Add(card);
      Text(card, id, 22.f, Role::Localized, false, 64.f, "", 600);
    }
    Text(mBody, "FIX_MIXED", 28.f, Role::Fixed, false, 44.f, "overview-fixed");
  }
  else if(mPage == 1)
  {
    auto row = Row(mBody);
    Button(row, "SID_ALIAS", "alias", [this]
    {
      Edit("alias");
    });
    for(const char* id : {"FIX_CJK", "FIX_CYRILLIC", "FIX_ARABIC", "FIX_COMPLEX", "FIX_BIDI", "FIX_NFC", "FIX_NFD"})
    {
      auto label = Text(mBody, id, 34.f, Role::Fixed, false, 64.f, id);
      label.SetMultiLine(true);
    }
  }
  else if(mPage == 2)
  {
    for(const char* id : {"FIX_CJK", "FIX_LONG", "FIX_MULTILINE", "FIX_EMOJI"})
    {
      auto row = Row(mBody);
      for(bool async : {false, true})
      {
        auto column = StackLayout::New(StackOrientation::VERTICAL);
        column.SetLayoutParams(StackLayoutParams::New().SetWeight(1.f));
        row.Add(column);
        auto heading = Text(column, "", 14.f, Role::Diagnostic, false, 22.f);
        heading.SetText(async ? "ASYNC" : "SYNC");
        auto label = Text(column, id, 28.f, Role::Fixed, async, std::string(id) == "FIX_MULTILINE" ? 86.f : 56.f,
                          std::string(id) + (async ? "-async" : "-sync"));
        label.SetMultiLine(std::string(id) == "FIX_MULTILINE");
        label.SetMaximumLines(std::string(id) == "FIX_MULTILINE" ? 2 : 1);
        label.SetTextOverflowMode(Text::OverflowMode::ELLIPSIS);
      }
    }
    auto field = InputField::New();
    field.SetRequestedWidth(MATCH_PARENT);
    field.SetRequestedHeight(62.f);
    field.SetFontSize(26.f);
    SetFontAlias(field, 400);
    field.SetTextColor(UiColor(0xFFFFFF));
    field.SetPlaceholderColor(UiColor(0xA8BAC8));
    field.SetCursorColor(UiColor(0xA6F5D7));
    field.SetSelectionEnabled(true);
    field.SetFocusable(true);
    field.SetPadding(12.f);
    field.SetBackgroundColor(UiColor(0x263E50));
    field.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
    field.FocusChangedSignal().Connect(this, &MemberPanel::FocusChanged);
    Register(field, "SID_PLACEHOLDER", "input-field", Role::Input);
    field.SetPlaceholder(Tr("SID_PLACEHOLDER").c_str());
    field.SetText(Tr("FIX_INPUT").c_str());
    mBody.Add(field);
    auto editor = InputEditor::New();
    editor.SetRequestedWidth(MATCH_PARENT);
    editor.SetRequestedHeight(100.f);
    editor.SetFontSize(26.f);
    SetFontAlias(editor, 400);
    editor.SetTextColor(UiColor(0xFFFFFF));
    editor.SetPlaceholderColor(UiColor(0xA8BAC8));
    editor.SetCursorColor(UiColor(0xA6F5D7));
    editor.SetSelectionEnabled(true);
    editor.SetFocusable(true);
    editor.SetPadding(12.f);
    editor.SetBackgroundColor(UiColor(0x263E50));
    editor.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
    editor.FocusChangedSignal().Connect(this, &MemberPanel::FocusChanged);
    Register(editor, "SID_PLACEHOLDER", "input-editor", Role::Input);
    editor.SetPlaceholder(Tr("SID_PLACEHOLDER").c_str());
    editor.SetText(Tr("FIX_MULTILINE").c_str());
    mBody.Add(editor);
  }
  UpdateStatus();
}
void MemberPanel::Translate(TextEntry& entry)
{
  auto view = entry.weak.GetHandle();
  if(!view || entry.id.empty() || entry.role == Role::Fixed || entry.role == Role::Diagnostic)
  {
    return;
  }
  auto value = Tr(entry.id == "SID_HINT" && !mEditing.empty() ? "SID_EDIT_HINT" : entry.id);
  if(auto label = Label::DownCast(view))
  {
    if(std::string(label.GetText().CStr()) != value)
    {
      label.SetText(value.c_str());
    }
  }
  else if(auto field = InputField::DownCast(view))
  {
    if(std::string(field.GetPlaceholder().CStr()) != value)
    {
      field.SetPlaceholder(value.c_str());
    }
  }
  else if(auto editor = InputEditor::DownCast(view))
  {
    if(std::string(editor.GetPlaceholder().CStr()) != value)
    {
      editor.SetPlaceholder(value.c_str());
    }
  }
}
void MemberPanel::UpdateLanguage(const std::string& language)
{
  if(mDefault)
  {
    return;
  }
  const int index = LocaleIndex(language);
  if(index < 0)
  {
    std::printf("[LANG-TEST][%s] invalid-language=%s\n", mName.c_str(), language.c_str());
    return;
  }
  if(mLanguage == LOCALES[index].tag)
  {
    return;
  }
  mLanguage = LOCALES[index].tag;
  Prune();
  for(auto& entry : mTexts)
  {
    auto view = entry.weak.GetHandle();
    if(!view)
    {
      continue;
    }
    SetTextLanguage(view, mLanguage);
    Translate(entry);
  }
  UpdateStatus();
}
void MemberPanel::UpdateDirection(bool rtl)
{
  if(mDefault || mRtl == rtl)
  {
    return;
  }
  mRtl = rtl;
  mRoot.SetLayoutDirection(rtl ? LayoutDirection::RIGHT_TO_LEFT : LayoutDirection::LEFT_TO_RIGHT);
  UpdateStatus();
}
void MemberPanel::Edit(const std::string& selector)
{
  mEditing = mEditing == selector ? "" : selector;
  mHint.SetText(Tr(mEditing.empty() ? "SID_HINT" : "SID_EDIT_HINT").c_str());
  UpdateStatus();
}
void MemberPanel::Step(int direction)
{
  if(mEditing == "language")
  {
    auto index = LocaleIndex(mLanguage);
    UpdateLanguage(LOCALES[(index + direction + LOCALES.size()) % LOCALES.size()].tag);
  }
  else if(mEditing == "alias")
  {
    mAliasWeight = 400 + ((int(mAliasWeight / 100) - 4 + direction + 4) % 4) * 100;
    ApplyFont();
  }
}
void MemberPanel::ApplyFont()
{
  Prune();
  for(const auto& entry : mTexts)
  {
    if(entry.role != Role::Fixed)
    {
      continue;
    }
    if(auto label = Label::DownCast(entry.weak.GetHandle()))
    {
      SetFontAlias(label, mAliasWeight);
    }
  }
  UpdateStatus();
}
void MemberPanel::UpdateStatus()
{
  if(!mStatus)
  {
    return;
  }
  std::ostringstream status;
  status << mName << " · " << (mDefault ? "System " : "") << EffectiveLanguage() << " · "
         << (mRoot.GetEffectiveLayoutDirection() == LayoutDirection::RIGHT_TO_LEFT ? "RTL" : "LTR") << "\n"
         << FontAlias(mAliasWeight);
  if(!mEditing.empty())
  {
    status << " · Edit";
  }
  if(mStatusText != status.str())
  {
    mStatusText = status.str();
    mStatus.SetText(mStatusText.c_str());
  }
}
void MemberPanel::AttachWindow(Window window)
{
  if(mWindow == window)
  {
    return;
  }
  mWindow = window;
  mWindow.SetAcceptFocus(true);
  mWindow.InterceptKeyEventSignal().Connect(this, &MemberPanel::OnKey);
  mRoot.LayoutDirectionChangedSignal().Connect(this, [this](Actor, LayoutDirection::Type)
  {
    UpdateStatus();
  });
  UpdateStatus();
}
bool MemberPanel::Owns(View view) const
{
  for(Actor actor = view; actor; actor = actor.GetParent())
  {
    if(actor == mRoot)
    {
      return true;
    }
  }
  return false;
}
void MemberPanel::Focus()
{
  if(!mWindow && mRoot.IsConnectedToScene())
  {
    AttachWindow(Window::Get(mRoot));
  }
  auto last = mLastFocus.GetHandle();
  FocusManager::Get().RequestFocus(last && last.IsConnectedToScene() ? last : View(mFocusEntry));
  UpdateStatus();
}
void MemberPanel::FocusChanged(View view, bool focused)
{
  view.SetBorderlineWidth(focused ? 3.f : 0.f);
  if(focused)
  {
    mLastFocus = WeakHandle<View>(view);
  }
}
bool MemberPanel::OnKey(Window window, KeyEvent event)
{
  if(event.GetState() != KeyEvent::DOWN)
  {
    return false;
  }
  auto current = FocusManager::Get().GetCurrentFocusView(window);
  if(!Owns(current))
  {
    return false;
  }
  const std::string key = event.GetKeyName().CStr();
  if(key == "F10")
  {
    mActions.quit();
    return true;
  }
  if(!mEditing.empty())
  {
    if(key == "Return" || key == "KP_Enter" || key == "Escape" || key == "BackSpace")
    {
      mEditing.clear();
      mHint.SetText(Tr("SID_HINT").c_str());
      UpdateStatus();
      return true;
    }
    if(key == "Left" || key == "Up")
    {
      Step(-1);
      return true;
    }
    if(key == "Right" || key == "Down")
    {
      Step(1);
      return true;
    }
  }
  if(key == "Escape")
  {
    if(InputField::DownCast(current) || InputEditor::DownCast(current))
    {
      FocusManager::Get().RequestFocus(mFocusEntry);
      return true;
    }
    ShowPage(0);
    FocusManager::Get().RequestFocus(mFocusEntry);
    return true;
  }
  if(key == "Tab" || key == "ISO_Left_Tab")
  {
    mActions.focus(mName == "HOME" ? BUXBY_ID : mName == "BUXBY" ? VIEW_ID : HOME_ID);
    return true;
  }
  // Editing keys reach the real input control. Escape returns to navigation.
  if(InputField::DownCast(current) || InputEditor::DownCast(current))
  {
    return false;
  }
  FocusDirection direction;
  if(key == "Left")
  {
    direction = FocusDirection::LEFT;
  }
  else if(key == "Right")
  {
    direction = FocusDirection::RIGHT;
  }
  else if(key == "Up")
  {
    direction = FocusDirection::UP;
  }
  else if(key == "Down")
  {
    direction = FocusDirection::DOWN;
  }
  else
  {
    return false;
  }
  // Cross the physical shared window edge before the spatial search can jump
  // to an unrelated control several rows away. Coordinates are window-local.
  const auto bounds = current.CalculateScreenBounds();
  if(mName == "HOME" && key == "Right" && bounds.x + bounds.width >= window.GetPositionSize().width - 24.f)
  {
    mActions.focus(bounds.y + bounds.height * 0.5f >= 540.f ? VIEW_ID : BUXBY_ID);
    return true;
  }
  if(mName != "HOME" && key == "Left" && bounds.x <= 24.f)
  {
    mActions.focus(HOME_ID);
    return true;
  }
  if(!FocusManager::Get().MoveFocus(window, direction))
  {
    if(mName == "HOME" && key == "Right")
    {
      const float y = bounds.y + bounds.height * 0.5f;
      mActions.focus(y >= 540.f ? VIEW_ID : BUXBY_ID);
    }
    else if(mName != "HOME" && key == "Left")
    {
      mActions.focus(HOME_ID);
    }
    else if(mName == "BUXBY" && key == "Down")
    {
      mActions.focus(VIEW_ID);
    }
    else if(mName == "VIEW" && key == "Up")
    {
      mActions.focus(BUXBY_ID);
    }
  }
  return true;
}
void MemberPanel::SystemChanged()
{
  if(mDefault)
  {
    for(auto& entry : mTexts)
    {
      Translate(entry);
    }
  }
  UpdateStatus();
}
}
