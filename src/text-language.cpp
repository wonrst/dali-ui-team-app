#include "text-language.h"
#include <dali-ui-foundation/integration-api/label-impl.h>
#include <dali-ui-foundation/integration-api/input-field-impl.h>
#include <dali-ui-foundation/integration-api/input-editor-impl.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-field.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-editor.h>
#include <dali/integration-api/adaptor-framework/locale-context.h>
#include <stdexcept>
namespace LanguageTest
{
using namespace Dali::Ui;
bool SetTextLanguage(View text, const std::string& language)
{
  if(auto label = Label::DownCast(text))
  {
    return static_cast<Integration::LabelImpl&>(label.GetImplementation()).SetTextLanguage(language.c_str());
  }
  if(auto field = InputField::DownCast(text))
  {
    return static_cast<Integration::InputFieldImpl&>(field.GetImplementation()).SetTextLanguage(language.c_str());
  }
  if(auto editor = InputEditor::DownCast(text))
  {
    return static_cast<Integration::InputEditorImpl&>(editor.GetImplementation())
      .SetTextLanguage(language.c_str());
  }
  throw std::logic_error("Unregistered text component type");
}
std::string SystemLanguage()
{
  return Dali::Integration::LocaleContext::GetLocaleName();
}
}
