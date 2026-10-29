// Simulator member mapping only. Target registration is in the package manifest.
#pragma once
#include "language.h"
#include <string>
namespace TeamSample
{
constexpr auto SHELL_ID = LanguageTest::HOME_ID;
enum class Member
{
  None,
  Home,
  Buxby,
  View
};
struct MemberSpec
{
  const char* id;
  const char* name;
};
inline MemberSpec Spec(Member kind)
{
  if(kind == Member::Buxby)
  {
    return {LanguageTest::BUXBY_ID, "Buxby"};
  }
  if(kind == Member::View)
  {
    return {LanguageTest::VIEW_ID, "View"};
  }
  return {LanguageTest::HOME_ID, "Main"};
}
inline Member FindMember(const std::string& id)
{
  if(id == LanguageTest::HOME_ID)
  {
    return Member::Home;
  }
  if(id == LanguageTest::BUXBY_ID)
  {
    return Member::Buxby;
  }
  if(id == LanguageTest::VIEW_ID)
  {
    return Member::View;
  }
  return Member::None;
}
}
