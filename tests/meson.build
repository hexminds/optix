cmocka_conf = configuration_data()
cmocka_conf.set10('HAVE_MALLOC_H', cc.has_header('malloc.h'))
cmocka_conf.set10('HAVE_INTTYPES_H', cc.has_header('inttypes.h'))
cmocka_conf.set10('HAVE_SIGNAL_H', cc.has_header('signal.h'))
cmocka_conf.set10('HAVE_STRINGS_H', cc.has_header('strings.h'))
cmocka_conf.set10(
  'HAVE_GCC_THREAD_LOCAL_STORAGE',
  cc.compiles('int main(void) { static __thread int x; x = 1; return x - 1; }'),
)
cmocka_conf.set10(
  'HAVE_MSVC_THREAD_LOCAL_STORAGE',
  cc.compiles('int main(void) { static __declspec(thread) int x; x = 1; return x - 1; }'),
)
cmocka_conf.set10('HAVE_SNPRINTF', cc.has_function('snprintf', prefix: '#include <stdio.h>'))
cmocka_conf.set10('HAVE_VSNPRINTF', cc.has_function('vsnprintf', prefix: '#include <stdio.h>'))
if cc.get_id() == 'msvc'
  cmocka_conf.set10('HAVE__SNPRINTF_S', cc.has_function('_snprintf_s', prefix: '#include <stdio.h>'))
  cmocka_conf.set10('HAVE__SNPRINTF', cc.has_function('_snprintf', prefix: '#include <stdio.h>'))
  cmocka_conf.set10('HAVE__VSNPRINTF_S', cc.has_function('_vsnprintf_s', prefix: '#include <stdio.h>'))
  cmocka_conf.set10('HAVE__VSNPRINTF', cc.has_function('_vsnprintf', prefix: '#include <stdio.h>'))
endif
cmocka_conf.set10('HAVE_SIGLONGJMP', cc.has_function('siglongjmp', prefix: '#include <setjmp.h>'))
cmocka_conf.set10('HAVE_STRSIGNAL', cc.has_function('strsignal', prefix: '#include <string.h>'))
cmocka_conf.set10('HAVE_CLOCK_REALTIME', cc.has_function('clock_gettime', prefix: '#include <time.h>'))
cmocka_conf.set10(
  'HAVE_STRUCT_TIMESPEC',
  cc.has_header_symbol('time.h', 'struct timespec'),
)
cmocka_conf.set10(
  'HAVE_BUILTIN_ALIGN_DOWN',
  cc.links('int main(void) { void *p = 0; return (int)(long)__builtin_align_down(p, 16); }'),
)

configure_file(
  input: 'vendor/cmocka/config.h.cmake',
  output: 'config.h',
  configuration: cmocka_conf,
  format: 'cmake',
)

cmocka_inc = include_directories('vendor/cmocka/include')
cmocka_build_inc = include_directories('.')
cmocka_quiet_args = cc.get_id() == 'msvc' ? [] : ['-w']

cmocka_lib = static_library(
  'optix-cmocka',
  'vendor/cmocka/src/cmocka.c',
  include_directories: [cmocka_inc, cmocka_build_inc],
  c_args: ['-DHAVE_CONFIG_H', '-DCMOCKA_STATIC'] + cmocka_quiet_args,
  install: false,
)

test_sources = [
  'test_basic.c',
  'test_options.c',
  'test_optional_arg.c',
  'test_double_dash.c',
  'test_negative_positional.c',
  'test_positional.c',
  'test_types.c',
  'test_actions.c',
  'test_groups.c',
  'test_commands.c',
  'test_subcommand_memory.c',
  'test_errors.c',
  'test_suggestions.c',
  'test_abbreviation.c',
  'test_format.c',
  'test_memory.c',
  'test_arena.c',
  'test_color.c',
  'test_thread.c',
  'test_lazy.c',
  'test_json.c',
  'test_manpage.c',
  'test_i18n.c',
  'test_batch.c',
  'test_plugin.c',
  'test_validators_extra.c',
  'test_config.c',
  'test_config_precedence.c',
  'test_complete.c',
  'test_unicode.c',
  'test_main.c',
]

foreach source : test_sources
  name = source.split('.')[0]
  exe = executable(
    name,
    source,
    dependencies: optix_dep,
    link_with: cmocka_lib,
    include_directories: cmocka_inc,
    c_args: ['-DCMOCKA_STATIC'],
  )
  if name == 'test_thread'
    # Mirrors tests/CMakeLists.txt: the frozen-parser cases leak by contract.
    test(name, exe, env: ['ASAN_OPTIONS=detect_leaks=0'])
  else
    test(name, exe)
  endif
endforeach

test_cpp_exe = executable(
  'test_cpp',
  'test_cpp.cpp',
  dependencies: optix_dep,
  link_with: cmocka_lib,
  include_directories: cmocka_inc,
  cpp_args: ['-DCMOCKA_STATIC'],
)
test('test_cpp', test_cpp_exe)
