cmake_minimum_required(VERSION 3.23)

project(
  optix
  VERSION 0.1.0
  DESCRIPTION "A full-featured argument parsing library for C"
  HOMEPAGE_URL "https://github.com/hexminds/optix"
  LANGUAGES C CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(OPTIX_BUILD_SHARED "Build shared library" ON)
option(OPTIX_BUILD_STATIC "Build static library" ON)
option(OPTIX_BUILD_TESTS "Build tests" OFF)
option(OPTIX_BUILD_EXAMPLES "Build examples" OFF)
option(OPTIX_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(OPTIX_INSTALL "Generate install target" ON)
option(OPTIX_WERROR "Treat warnings as errors" OFF)

if(NOT OPTIX_BUILD_SHARED AND NOT OPTIX_BUILD_STATIC)
  message(FATAL_ERROR "At least one of OPTIX_BUILD_SHARED or OPTIX_BUILD_STATIC must be enabled")
endif()

# ---------------------------------------------------------------------------
# Warnings
# ---------------------------------------------------------------------------
function(optix_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    if(OPTIX_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(OPTIX_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
    if(NOT APPLE AND NOT CMAKE_CROSSCOMPILING)
      target_compile_options(${target} PRIVATE -fstack-protector-strong)
    endif()
  endif()
endfunction()

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------
add_subdirectory(src)

# ---------------------------------------------------------------------------
# Tests, examples, benchmarks
# ---------------------------------------------------------------------------
if(OPTIX_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(OPTIX_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(OPTIX_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
if(OPTIX_INSTALL)
  set(OPTIX_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/optix")

  if(OPTIX_BUILD_STATIC)
    install(
      TARGETS optix-static
      EXPORT optix-targets
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
  endif()

  if(OPTIX_BUILD_SHARED)
    install(
      TARGETS optix
      EXPORT optix-targets
      RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
      LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
  endif()

  install(
    DIRECTORY include/optix
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING
      PATTERN "*.h"
      PATTERN "*.hpp"
  )

  configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/optix-config.cmake.in"
    "${PROJECT_BINARY_DIR}/cmake/optix-config.cmake"
    INSTALL_DESTINATION "${OPTIX_INSTALL_CMAKEDIR}"
  )

  write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/cmake/optix-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
  )

  install(
    FILES
      "${PROJECT_BINARY_DIR}/cmake/optix-config.cmake"
      "${PROJECT_BINARY_DIR}/cmake/optix-config-version.cmake"
    DESTINATION "${OPTIX_INSTALL_CMAKEDIR}"
  )

  install(
    EXPORT optix-targets
    NAMESPACE optix::
    DESTINATION "${OPTIX_INSTALL_CMAKEDIR}"
  )

  configure_file(
    "${PROJECT_SOURCE_DIR}/optix.pc.in"
    "${PROJECT_BINARY_DIR}/optix.pc"
    @ONLY
  )

  install(
    FILES "${PROJECT_BINARY_DIR}/optix.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
  )
endif()
