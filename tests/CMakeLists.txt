# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

add_subdirectory(vendor/cmocka)



set(TEST_SOURCES
  test_basic.c
  test_options.c
  test_optional_arg.c
  test_double_dash.c
  test_greedy_positional.c
  test_negative_positional.c
  test_positional.c
  test_types.c
  test_actions.c
  test_groups.c
  test_commands.c
  test_subcommand_memory.c
  test_errors.c
  test_suggestions.c
  test_abbreviation.c
  test_format.c
  test_memory.c
  test_i18n.c
  test_unicode.c
  test_main.c
)

set(TEST_TARGETS "")

foreach(test_source IN LISTS TEST_SOURCES)
  get_filename_component(test_name "${test_source}" NAME_WE)

  add_executable(${test_name} "${test_source}")
  target_link_libraries(${test_name} PRIVATE optix::optix-alias cmocka::cmocka)
  add_test(NAME ${test_name} COMMAND ${test_name})

  list(APPEND TEST_TARGETS ${test_name})
endforeach()

add_custom_target(run_tests
  COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
  DEPENDS ${TEST_TARGETS}
  WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
  USES_TERMINAL
)
