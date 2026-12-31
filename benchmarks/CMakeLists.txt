# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Hexminds Technology Co., Ltd.
add_executable(bench_optix benchmark.c)
target_link_libraries(bench_optix PRIVATE optix::optix-alias)

if(UNIX AND NOT APPLE)
  target_link_libraries(bench_optix PRIVATE rt)
endif()
