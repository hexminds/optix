set(C_EXAMPLES
  basic
  completion
  flags
  options
  subcommands
  validators
  groups
  enums
  arrays
  env_config
  advanced
  advanced_features
  error_handling
  large_cli
)

foreach(example IN LISTS C_EXAMPLES)
  add_executable(example_${example} "${example}.c")
  target_link_libraries(example_${example} PRIVATE optix::optix-alias)
  set_target_properties(example_${example} PROPERTIES
    OUTPUT_NAME "${example}"
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/examples"
  )
endforeach()

add_executable(example_cpp_basic cpp_basic.cpp)
target_link_libraries(example_cpp_basic PRIVATE optix::optix-alias)
target_compile_features(example_cpp_basic PRIVATE cxx_std_20)
set_target_properties(example_cpp_basic PROPERTIES
  OUTPUT_NAME "cpp_basic"
  CXX_EXTENSIONS NO
  RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/examples"
)
