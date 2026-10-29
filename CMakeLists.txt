cmake_minimum_required(VERSION 3.20)
project(dali-ui-team-app VERSION 1.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
option(TEAM_POC_SIMULATOR "Reuse the host Team runtime double with real DALi rendering" OFF)
find_package(PkgConfig REQUIRED)
pkg_check_modules(UI REQUIRED IMPORTED_TARGET dali3-ui-foundation-integration dali3-adaptor dali3-core)
find_program(MSGFMT msgfmt REQUIRED)
# Fail at configuration if this is a released SDK without the development boundary.
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_LIBRARIES PkgConfig::UI)
check_cxx_source_compiles("
#include <dali-ui-foundation/integration-api/label-impl.h>
#include <dali-ui-foundation/integration-api/input-field-impl.h>
#include <dali-ui-foundation/integration-api/input-editor-impl.h>
#include <dali/integration-api/adaptor-framework/locale-context.h>
int main() {
  Dali::Ui::Integration::LabelImpl* label = nullptr;
  Dali::Ui::Integration::InputFieldImpl* field = nullptr;
  Dali::Ui::Integration::InputEditorImpl* editor = nullptr;
  label->SetTextLanguage(Dali::String());
  field->SetTextLanguage(Dali::String());
  editor->SetTextLanguage(Dali::String());
  return Dali::Integration::LocaleContext::GetLocaleName().empty();
}" HAS_TEXT_LANGUAGE_API)
unset(CMAKE_REQUIRED_LIBRARIES)
if(NOT HAS_TEXT_LANGUAGE_API)
  message(FATAL_ERROR "The selected DALi SDK lacks the development text-language API. Supply matching Core/Adaptor/UI and Team DALi 3 packages; do not substitute text translation for language rendering.")
endif()

if(TEAM_POC_SIMULATOR)
  find_package(X11 REQUIRED)
  add_library(team-simulator-runtime SHARED tools/simulator/runtime.cpp tools/simulator/x11-focus.cpp)
  target_link_libraries(team-simulator-runtime PRIVATE X11::X11)
  target_include_directories(team-simulator-runtime PUBLIC tools/simulator/include PRIVATE src)
  target_link_libraries(team-simulator-runtime PUBLIC PkgConfig::UI PRIVATE ${CMAKE_DL_LIBS})
  add_executable(team-simulator tools/simulator/main.cpp)
  target_link_libraries(team-simulator PRIVATE team-simulator-runtime)
  set(TEAM_DEPENDENCY team-simulator-runtime)
  set(CATALOG_DIR "${CMAKE_CURRENT_BINARY_DIR}/locale")
else()
  pkg_check_modules(TEAM REQUIRED IMPORTED_TARGET team-application>=1.3.15)
  if("${TEAM_LINK_LIBRARIES}" MATCHES "dali2-")
    message(FATAL_ERROR "The multi-language development SDK uses DALi 3; its Team engine must also use DALi 3.")
  endif()
  set(TEAM_DEPENDENCY PkgConfig::TEAM)
  set(CATALOG_DIR "${CMAKE_INSTALL_PREFIX}/res/locale")
endif()
add_library(language-catalog STATIC src/language.cpp)
target_include_directories(language-catalog PUBLIC src)
add_library(dali-team-language-support SHARED src/text-language.cpp src/font-alias.cpp src/member-panel.cpp)
target_link_libraries(dali-team-language-support PUBLIC PkgConfig::UI language-catalog)
target_include_directories(dali-team-language-support PUBLIC src)
target_compile_definitions(dali-team-language-support PRIVATE LOCALE_DIR="${CATALOG_DIR}")
if(TEAM_POC_SIMULATOR)
  target_compile_definitions(dali-team-language-support PRIVATE TEAM_POC_SIMULATOR)
endif()
foreach(member main buxby view)
  add_library(dali-ui-team-${member} SHARED src/${member}-member.cpp)
  target_link_libraries(dali-ui-team-${member} PRIVATE dali-team-language-support ${TEAM_DEPENDENCY})
  target_compile_options(dali-ui-team-${member} PRIVATE -Wall -Wextra -Wpedantic)
  target_link_options(dali-ui-team-${member} PRIVATE -Wl,-z,defs)
  set_target_properties(dali-ui-team-${member} PROPERTIES INSTALL_RPATH "$ORIGIN")
  if(NOT TEAM_POC_SIMULATOR)
    install(TARGETS dali-ui-team-${member} LIBRARY DESTINATION bin)
  endif()
endforeach()
if(NOT TEAM_POC_SIMULATOR)
  install(TARGETS dali-team-language-support LIBRARY DESTINATION bin)
endif()
foreach(locale en_US ko_KR ja_JP zh_CN zh_TW ar_SA fa_IR hi_IN th_TH ru_RU sr_RS)
  set(mo "${CMAKE_CURRENT_BINARY_DIR}/locale/${locale}/LC_MESSAGES/dali-team-language-test.mo")
  add_custom_command(OUTPUT "${mo}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/locale/${locale}/LC_MESSAGES"
    COMMAND ${MSGFMT} --check --check-format -o "${mo}" "${CMAKE_CURRENT_SOURCE_DIR}/po/${locale}.po"
    DEPENDS "po/${locale}.po" VERBATIM)
  list(APPEND catalogs "${mo}")
  install(FILES "${mo}" DESTINATION "res/locale/${locale}/LC_MESSAGES")
endforeach()
add_custom_target(catalogs ALL DEPENDS ${catalogs})
