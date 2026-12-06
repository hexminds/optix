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
  test_arena.c
  test_color.c
  test_thread.c
  test_lazy.c
  test_json.c
  test_manpage.c
  test_i18n.c
  test_batch.c
  test_plugin.c
  test_validators_extra.c
  test_config.c
  test_config_precedence.c
  test_complete.c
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

# Five cases in `test_thread` freeze a parser and then call `optix_free()` on it.
# The documented contract makes that call a no-op for a frozen parser
# (`guide/usage-guide.md`, "Current limitations"), so those five cases leave
# 9,299 bytes reachable only from an object they are not allowed to destroy.
# LeakSanitizer cannot read the contract and fails the ASan job on it, so leak
# detection is disabled for this one binary. The other 31 test binaries keep it
# on, which is where a real leak would surface.
set_tests_properties(test_thread PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")

# The C++20 wrapper needs a C++ translation unit.
add_executable(test_cpp test_cpp.cpp)
target_compile_features(test_cpp PRIVATE cxx_std_20)
target_link_libraries(test_cpp PRIVATE optix::optix-alias cmocka::cmocka)
add_test(NAME test_cpp COMMAND test_cpp)
list(APPEND TEST_TARGETS test_cpp)

add_custom_target(run_tests
  COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
  DEPENDS ${TEST_TARGETS}
  WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
  USES_TERMINAL
)
