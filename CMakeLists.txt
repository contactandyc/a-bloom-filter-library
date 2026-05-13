# SPDX-FileCopyrightText: 2026 Andy Curtis <contactandyc@gmail.com>
# SPDX-License-Identifier: Apache-2.0
#
# Maintainer: Andy Curtis <contactandyc@gmail.com>

# CMakeLists.txt for libraries (regular or header-only)
cmake_minimum_required(VERSION 3.20)

project(a_bloom_filter_library
  VERSION 0.1.1
  LANGUAGES C
)

if(CMAKE_PREFIX_PATH)
  include_directories("${CMAKE_PREFIX_PATH}/include")
  link_directories("${CMAKE_PREFIX_PATH}/lib")
endif()
# ── Header-only target ─────────────────────────────────────────────────────────
add_library(a_bloom_filter_library INTERFACE)
add_library(a_bloom_filter_library::a_bloom_filter_library ALIAS a_bloom_filter_library)

target_include_directories(a_bloom_filter_library INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# Optional: expose required features
target_compile_features(a_bloom_filter_library INTERFACE
  c_std_23
)

include(GNUInstallDirs)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Export + install targets
install(TARGETS a_bloom_filter_library EXPORT a_bloom_filter_libraryTargets)
install(EXPORT a_bloom_filter_libraryTargets
  FILE a_bloom_filter_libraryTargets.cmake
  NAMESPACE a_bloom_filter_library::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/a_bloom_filter_library)

# ---- Package config with dynamic generation ----------------------------------
set(_CFG_IN "${CMAKE_CURRENT_BINARY_DIR}/config.cmake.in")
file(WRITE "${_CFG_IN}" [=[
@PACKAGE_INIT@
include(CMakeFindDependencyMacro)

set(_deps "@A_BUILD_DEPS@")
foreach(_dep IN LISTS _deps)
  if(_dep)
    find_dependency("${_dep}" REQUIRED)
  endif()
endforeach()

include("${CMAKE_CURRENT_LIST_DIR}/a_bloom_filter_libraryTargets.cmake")
check_required_components(a_bloom_filter_library)
]=])

set(A_BUILD_DEPS "the_lz4_library;a_memory_library;the_macro_library")

include(CMakePackageConfigHelpers)
configure_package_config_file(
  "${_CFG_IN}"
  "${CMAKE_CURRENT_BINARY_DIR}/a_bloom_filter_libraryConfig.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/a_bloom_filter_library
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/a_bloom_filter_libraryConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/a_bloom_filter_libraryConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/a_bloom_filter_libraryConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/a_bloom_filter_library
)
# Extra project-specific targets


if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  enable_testing()
  add_subdirectory("tests")
endif()

# Dynamically mount all subprojects (apps, examples, tests, etc.)
# # add_subdirectory(tests)
# 
