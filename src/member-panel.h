// Copyright (c) 2026 Samsung Electronics Co., Ltd. SPDX-License-Identifier: Apache-2.0
#pragma once
#include "language.h"
#include <dali-ui-foundation/public-api/layouts/stack-layout.h>
#include <dali-ui-foundation/public-api/views/interactive-view.h>
#include <dali-ui-foundation/public-api/views/scroll/scroll-view.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali/public-api/adaptor-framework/window.h>
#include <dali/public-api/object/weak-handle.h>
#include <functional>
#include <vector>

namespace LanguageTest
{
struct PanelActions
{
  std::function<void(const std::string&)> focus;
  std::function<void()>                   restartView;
  std::function<void()>                   quit;
};
class MemberPanel : public Dali::ConnectionTracker
{
public:
  MemberPanel(std::string name, bool systemDefault, PanelActions actions);
  ~MemberPanel();
  Dali::Ui::View Root() const
  {
    return mRoot;
  }
  void AttachWindow(Dali::Window window);
  void Focus();
  void SystemChanged();

private:
  enum class Role
  {
    Ui,
    Localized,
    Fixed,
    Input,
    Diagnostic
  };
  struct TextEntry
  {
    Dali::WeakHandle<Dali::Ui::View> weak;
    std::string                      id;
    Role                             role;
  };
  Dali::Ui::Label           Text(Dali::Ui::View parent, const std::string& id, float size = 24.f, Role role = Role::Ui,
                                 bool async = false, float height = 46.f, const std::string& name = "", unsigned weight = 0);
  Dali::Ui::InteractiveView Button(Dali::Ui::StackLayout row, const std::string& id, const std::string& name,
                                   std::function<void()> action);
  Dali::Ui::StackLayout     Row(Dali::Ui::View parent);
  void                      Register(Dali::Ui::View view, std::string id, std::string name, Role role);
  void                      Prune();
  void                      BuildPage();
  void                      ShowPage(unsigned page);
  void                      Translate(TextEntry& entry);
  void                      UpdateLanguage(const std::string& language);
  void                      UpdateDirection(bool rtl);
  void                      Edit(const std::string& selector);
  void                      Step(int direction);
  bool                      OnKey(Dali::Window window, Dali::KeyEvent key);
  bool                      Owns(Dali::Ui::View view) const;
  void                      UpdateStatus();
  void                      ApplyFont();
  void                      FocusChanged(Dali::Ui::View view, bool focused);
  std::string               Tr(const std::string& id) const;
  std::string               EffectiveLanguage() const;
  std::string               mName, mLanguage, mEditing, mStatusText;
  bool                      mDefault, mRtl{false};
  PanelActions              mActions;
  Dali::Window              mWindow;
  Dali::Ui::StackLayout     mRoot, mBody;
  Dali::Ui::ScrollView      mScroll;
  Dali::Ui::Label           mStatus, mHint;
  Dali::WeakHandle<Dali::Ui::View>              mLastFocus;
  Dali::Ui::InteractiveView                     mFocusEntry;
  std::vector<TextEntry>                        mTexts;
  std::vector<Dali::WeakHandle<Dali::Ui::View>> mPageTabs;
  unsigned                                      mPage{0}, mAliasWeight{400}, mSerial{0};
};
}
