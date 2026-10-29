#pragma once
#include "language.h"
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <team_app_control.hpp>
#include <team_manager.hpp>
namespace LanguageTest
{
inline void ConfigureUi()
{
  if(!Dali::Ui::UiConfig::HasCurrent())
  {
    Dali::Ui::UiConfig::New().Apply();
  }
}
inline void Launch(const char* id)
{
  tizen_appfw::TeamAppControl control;
  control.SetAppId(id);
  control.SetOperation("http://tizen.org/appcontrol/operation/view");
  control.SendLaunchRequest();
}
inline void Terminate(const char* id)
{
  if(auto member = tizen_appfw::TeamManager::FindRunningApplication(id))
  {
    member->Terminate();
  }
}
}
