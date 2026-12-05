# Vendored cmocka 2.0.2 (Apache-2.0). Only the files needed to build a static
# library are kept; the upstream CMake machinery is replaced by the checks
# below so the CI matrix (GCC, Clang, MSVC) works without extra dependencies.

include(CheckIncludeFile)
include(CheckSymbolExists)
include(CheckStructHasMember)
include(CheckCSourceCompiles)

check_include_file(malloc.h HAVE_MALLOC_H)
check_include_file(inttypes.h HAVE_INTTYPES_H)
check_include_file(signal.h HAVE_SIGNAL_H)
check_include_file(strings.h HAVE_STRINGS_H)

check_c_source_compiles("
  int main(void) { static __thread int x; x = 1; return x - 1; }
" HAVE_GCC_THREAD_LOCAL_STORAGE)
check_c_source_compiles("
  int main(void) { static __declspec(thread) int x; x = 1; return x - 1; }
" HAVE_MSVC_THREAD_LOCAL_STORAGE)

check_symbol_exists(snprintf stdio.h HAVE_SNPRINTF)
check_symbol_exists(vsnprintf stdio.h HAVE_VSNPRINTF)
if(MSVC)
  check_symbol_exists(_snprintf_s stdio.h HAVE__SNPRINTF_S)
  check_symbol_exists(_snprintf stdio.h HAVE__SNPRINTF)
  check_symbol_exists(_vsnprintf_s stdio.h HAVE__VSNPRINTF_S)
  check_symbol_exists(_vsnprintf stdio.h HAVE__VSNPRINTF)
endif()
check_symbol_exists(siglongjmp setjmp.h HAVE_SIGLONGJMP)
check_symbol_exists(strsignal string.h HAVE_STRSIGNAL)
check_symbol_exists(clock_gettime time.h HAVE_CLOCK_REALTIME)
check_struct_has_member("struct timespec" tv_sec time.h HAVE_STRUCT_TIMESPEC)
check_c_source_compiles("
  int main(void) { void *p = 0; return (int)(long)__builtin_align_down(p, 16); }
" HAVE_BUILTIN_ALIGN_DOWN)

configure_file(config.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config.h)

add_library(optix-cmocka STATIC src/cmocka.c)
target_include_directories(optix-cmocka
  PRIVATE ${CMAKE_CURRENT_BINARY_DIR}
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(optix-cmocka
  PRIVATE HAVE_CONFIG_H
  PUBLIC CMOCKA_STATIC
)
set_target_properties(optix-cmocka PROPERTIES
  C_STANDARD 99
  C_STANDARD_REQUIRED ON
  C_EXTENSIONS ON
  POSITION_INDEPENDENT_CODE ON
)

# cmocka is third-party code: keep project warning flags off it so that
# -DOPTIX_WERROR=ON audits optix sources only.
if(MSVC)
  target_compile_options(optix-cmocka PRIVATE /W3)
else()
  target_compile_options(optix-cmocka PRIVATE -w)
endif()

add_library(cmocka::cmocka ALIAS optix-cmocka)
