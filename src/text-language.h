// Text-level language access through the current DALi development API.
#pragma once
#include <dali-ui-foundation/public-api/views/view.h>
#include <string>
namespace LanguageTest
{
bool        SetTextLanguage(Dali::Ui::View text, const std::string& language);
std::string SystemLanguage();
}
