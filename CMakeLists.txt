cmake_minimum_required(VERSION 3.20)
project(dali-ui-team-app LANGUAGES CXX)

find_package(PkgConfig REQUIRED)
pkg_check_modules(TEAM REQUIRED IMPORTED_TARGET team-engine-dali>=1.4.0)
find_program(MSGFMT msgfmt REQUIRED)

foreach(member main view window)
  set(target dali-ui-team-${member})
  add_library(${target} SHARED src/${member}-member.cpp)
  target_compile_features(${target} PRIVATE cxx_std_17)
  target_link_libraries(${target} PRIVATE PkgConfig::TEAM)
  target_link_options(${target} PRIVATE -Wl,-z,defs)
  install(TARGETS ${target} LIBRARY DESTINATION bin)

  foreach(locale en_US ko_KR ar_AE)
    set(po "${CMAKE_CURRENT_SOURCE_DIR}/po/${member}/${locale}.po")
    set(mo "${CMAKE_CURRENT_BINARY_DIR}/${target}-${locale}.mo")
    add_custom_command(OUTPUT "${mo}"
      COMMAND "${MSGFMT}" --check -o "${mo}" "${po}"
      DEPENDS "${po}" VERBATIM)
    list(APPEND catalogs "${mo}")
    install(FILES "${mo}" DESTINATION "res/locale/${locale}/LC_MESSAGES" RENAME "${target}.mo")
  endforeach()
endforeach()

add_custom_target(catalogs ALL DEPENDS ${catalogs})
