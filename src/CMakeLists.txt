set(OPTIX_SOURCES
  optix_memory.c
  optix_arena.c
  optix_error.c
  optix_version.c
  optix_unicode.c
  optix_argument.c
  optix_group.c
  optix_mutex.c
  optix_command.c
  optix_action.c
  optix_validator.c
  optix_validator_extra.c
  optix_color.c
  optix_lazy.c
  optix_namespace.c
  optix_format.c
  optix_config.c
  optix_complete.c
  optix_parser.c
  optix_internal.c
  optix_batch.c
  optix_thread.c
  optix_plugin.c
  optix_i18n.c
  optix_manpage.c
  optix_json.c
  optix_cpp.cpp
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
    PRIVATE cxx_std_20
  )

  optix_enable_warnings(${target})

  set_target_properties(
    ${target} PROPERTIES
      C_STANDARD 99
      C_STANDARD_REQUIRED YES
      C_EXTENSIONS NO
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED YES
      CXX_EXTENSIONS NO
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
      CXX_VISIBILITY_PRESET hidden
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
