#include "font-alias.h"
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-field.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-editor.h>
#include <stdexcept>

namespace LanguageTest
{
const char* FontAlias(unsigned weight)
{
#ifdef TEAM_POC_SIMULATOR
  static const char* aliases[]{"Product Regular", "Product Medium", "Product SemiBold", "Product Bold"};
#else
  static const char* aliases[]{"SamsungOneUI_400", "SamsungOneUI_500", "SamsungOneUI_600", "SamsungOneUI_700"};
#endif
  if(weight < 400 || weight > 700 || weight % 100)
  {
    throw std::invalid_argument("Unsupported font alias weight");
  }
  return aliases[(weight - 400) / 100];
}
void SetFontAlias(Dali::Ui::View text, unsigned weight)
{
  using namespace Dali::Ui;
  const auto family = FontAlias(weight);
  // Weight belongs to the FontConfig alias. Do not override it on the control.
  if(auto label = Label::DownCast(text))
  {
    if(label.GetFontFamily() != family)
    {
      label.SetFontFamily(family);
    }
  }
  else if(auto field = InputField::DownCast(text))
  {
    if(field.GetFontFamily() != family)
    {
      field.SetFontFamily(family);
    }
  }
  else if(auto editor = InputEditor::DownCast(text))
  {
    if(editor.GetFontFamily() != family)
    {
      editor.SetFontFamily(family);
    }
  }
  else
  {
    throw std::logic_error("Unsupported text component for font alias");
  }
}
}
