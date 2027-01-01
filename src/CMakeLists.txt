# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

set(OPTIX_SOURCES
  optix_memory.c
  optix_error.c
  optix_version.c
  optix_unicode.c
  optix_argument.c
  optix_group.c
  optix_mutex.c
  optix_command.c
  optix_action.c
  optix_validator.c
  optix_namespace.c
  optix_format.c
  optix_parser.c
  optix_internal.c
  optix_i18n.c
)

function(optix_add_library target type)
  add_library(${target} ${type} ${OPTIX_SOURCES})

  target_include_directories(
    ${target}
    PUBLIC
      "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
      "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}"
  )

  target_compile_features(${target}
    PUBLIC c_std_99
  )

  optix_enable_warnings(${target})

  set_target_properties(
    ${target} PROPERTIES
      C_STANDARD 99
      C_STANDARD_REQUIRED YES
      C_EXTENSIONS NO
      POSITION_INDEPENDENT_CODE ON
  )
endfunction()

if(OPTIX_BUILD_STATIC)
  optix_add_library(optix-static STATIC)
  add_library(optix::static ALIAS optix-static)

  target_compile_definitions(optix-static PUBLIC OPTIX_STATIC_DEFINE)

  # On MSVC the import library of the DLL is also named optix.lib, so the
  # static archive needs a distinct name when both are built.
  if(MSVC AND OPTIX_BUILD_SHARED)
    set(OPTIX_STATIC_OUTPUT_NAME optix-static)
  else()
    set(OPTIX_STATIC_OUTPUT_NAME optix)
  endif()

  set_target_properties(
    optix-static PROPERTIES
      OUTPUT_NAME "${OPTIX_STATIC_OUTPUT_NAME}"
      EXPORT_NAME static
      ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
  )
endif()

if(OPTIX_BUILD_SHARED)
  optix_add_library(optix SHARED)
  add_library(optix::optix ALIAS optix)

  target_compile_definitions(
    optix
    PRIVATE OPTIX_BUILD_SHARED OPTIX_BUILDING_LIBRARY
  )

  set_target_properties(
    optix PROPERTIES
      VERSION "${PROJECT_VERSION}"
      SOVERSION "${PROJECT_VERSION_MAJOR}"
      C_VISIBILITY_PRESET hidden
      RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin"
      LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
      ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib"
  )
endif()

if(OPTIX_BUILD_STATIC)
  add_library(optix::optix-alias ALIAS optix-static)
else()
  add_library(optix::optix-alias ALIAS optix)
endif()
