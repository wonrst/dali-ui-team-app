// Copyright (c) 2026 Samsung Electronics Co., Ltd. SPDX-License-Identifier: Apache-2.0
#include "language.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <libintl.h>
#include <locale.h>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>

namespace LanguageTest
{
namespace
{
std::thread::id      eventThread;
std::recursive_mutex mutex;
locale_t             translationLocale = nullptr;
std::string          Key(std::string value)
{
  auto suffix = value.find('.');
  if(suffix != std::string::npos)
  {
    value.resize(suffix);
  }
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c)
  {
    return c == '_' ? '-' : std::tolower(c);
  });
  return value;
}
struct EnvironmentScope
{
  std::optional<std::string> old;
  std::string                domain{textdomain(nullptr)};
  explicit EnvironmentScope(const std::string& language)
  {
    if(const char* value = std::getenv("LANGUAGE"))
    {
      old = std::string(value);
    }
    if(setenv("LANGUAGE", language.c_str(), 1))
    {
      throw std::runtime_error("setenv LANGUAGE failed");
    }
  }
  ~EnvironmentScope()
  {
    if(old)
    {
      setenv("LANGUAGE", old->c_str(), 1);
    }
    else
    {
      unsetenv("LANGUAGE");
    }
    // LANGUAGE is not part of glibc's gettext cache key. Invalidate again after
    // restoration so an ordinary dgettext call cannot reuse our temporary result.
    textdomain(domain.c_str());
  }
};
struct ThreadLocaleScope
{
  locale_t previous;
  ThreadLocaleScope()
  : previous(uselocale(translationLocale))
  {
    if(!previous)
    {
      throw std::runtime_error("uselocale failed");
    }
  }
  ~ThreadLocaleScope()
  {
    uselocale(previous);
  }
};
}
int LocaleIndex(const std::string& language)
{
  const auto key = Key(language);
  for(unsigned i = 0; i < LOCALES.size(); ++i)
  {
    if(key == Key(LOCALES[i].tag) || key == Key(LOCALES[i].gettext))
    {
      return i;
    }
  }
  if(key == "c" || key == "posix" || key.empty())
  {
    return 0;
  }
  for(unsigned i = 0; i < LOCALES.size(); ++i)
  {
    if(key == LOCALES[i].fontconfig)
    {
      return i;
    }
  }
  return -1;
}
std::string CatalogLocale(const std::string& language)
{
  auto index = LocaleIndex(language);
  if(index >= 0)
  {
    return LOCALES[index].gettext;
  }
  // Preserve arbitrary system locales for gettext's own fallback resolution.
  auto result = language.substr(0, language.find('.'));
  std::replace(result.begin(), result.end(), '-', '_');
  return result;
}
void InitializeTranslations(const std::string& directory)
{
  std::lock_guard<std::recursive_mutex> lock(mutex);
  if(translationLocale)
  {
    return;
  }
  eventThread = std::this_thread::get_id();
  for(const char* locale : {"C.UTF-8", "C.utf8", "en_US.UTF-8"})
  {
    if((translationLocale = newlocale(LC_MESSAGES_MASK, locale, nullptr)))
    {
      break;
    }
  }
  if(!translationLocale)
  {
    throw std::runtime_error("gettext needs a non-C UTF-8 LC_MESSAGES locale");
  }
  if(!bindtextdomain(DOMAIN, directory.c_str()) || !bind_textdomain_codeset(DOMAIN, "UTF-8"))
  {
    throw std::runtime_error("Cannot bind gettext catalog");
  }
}
std::string GetText(const std::string& domain, const std::string& id, const std::string& language)
{
  std::lock_guard<std::recursive_mutex> lock(mutex);
  if(!translationLocale || eventThread != std::this_thread::get_id())
  {
    throw std::logic_error("GetText must run synchronously on the initialized event thread");
  }
  EnvironmentScope  environment(CatalogLocale(language));
  ThreadLocaleScope locale;
  // glibc caches (domain, message, LC_MESSAGES), without LANGUAGE. Its public
  // textdomain setter invalidates that cache even when the default is unchanged.
  // Do not retain getenv/textdomain/dgettext pointers across another call.
  const std::string currentDomain(textdomain(nullptr));
  if(!textdomain(currentDomain.c_str()))
  {
    throw std::runtime_error("textdomain refresh failed");
  }
  std::string result(dgettext(domain.c_str(), id.c_str()));
  return result; // string copy precedes both RAII restorations
}
}
