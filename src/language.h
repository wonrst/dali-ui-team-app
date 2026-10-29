// Copyright (c) 2026 Samsung Electronics Co., Ltd. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <array>
#include <string>

namespace LanguageTest
{
inline constexpr const char* HOME_ID  = "dali-ui-team-app";
inline constexpr const char* BUXBY_ID = "dali-ui-team-app.buxby";
inline constexpr const char* VIEW_ID  = "dali-ui-team-app.view";
inline constexpr const char* DOMAIN   = "dali-team-language-test";
struct Locale
{
  const char* tag;
  const char* gettext;
  const char* fontconfig;
};
inline constexpr std::array<Locale, 11> LOCALES{{{"en-US", "en_US", "en"},
                                                 {"ko-KR", "ko_KR", "ko"},
                                                 {"ja-JP", "ja_JP", "ja"},
                                                 {"zh-CN", "zh_CN", "zh-cn"},
                                                 {"zh-TW", "zh_TW", "zh-tw"},
                                                 {"ar-SA", "ar_SA", "ar"},
                                                 {"fa-IR", "fa_IR", "fa"},
                                                 {"hi-IN", "hi_IN", "hi"},
                                                 {"th-TH", "th_TH", "th"},
                                                 {"ru-RU", "ru_RU", "ru"},
                                                 {"sr-Cyrl-RS", "sr_RS", "sr"}}};
// Known UI choices; unknown system locales stay untouched in the DALi default path.
int         LocaleIndex(const std::string& language);
std::string CatalogLocale(const std::string& language);
std::string GetText(const std::string& domain, const std::string& id, const std::string& language);
void        InitializeTranslations(const std::string& directory);
}
