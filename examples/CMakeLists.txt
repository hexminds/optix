# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

set(C_EXAMPLES
  basic
  flags
  options
  subcommands
  groups
  enums
  arrays
  advanced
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
