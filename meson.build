project(
  'optix',
  'c',
  'cpp',
  version: '0.1.0',
  license: 'MIT',
  default_options: [
    'c_std=c99',
    'cpp_std=c++20',
    'warning_level=3',
  ],
  meson_version: '>=0.60.0',
)

cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
build_shared = get_option('default_library') != 'static'
build_static = get_option('default_library') != 'shared'

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
optix_sources = files(
  'src/optix_memory.c',
  'src/optix_arena.c',
  'src/optix_error.c',
  'src/optix_version.c',
  'src/optix_unicode.c',
  'src/optix_argument.c',
  'src/optix_group.c',
  'src/optix_mutex.c',
  'src/optix_command.c',
  'src/optix_action.c',
  'src/optix_validator.c',
  'src/optix_namespace.c',
  'src/optix_format.c',
  'src/optix_config.c',
  'src/optix_complete.c',
  'src/optix_parser.c',
  'src/optix_internal.c',
  'src/optix_validator_extra.c',
  'src/optix_color.c',
  'src/optix_lazy.c',
  'src/optix_batch.c',
  'src/optix_thread.c',
  'src/optix_plugin.c',
  'src/optix_i18n.c',
  'src/optix_manpage.c',
  'src/optix_json.c',
  'src/optix_cpp.cpp',
)

optix_inc = include_directories('include')

optix_build_args = []
optix_consumer_args = []
if get_option('default_library') != 'static'
  optix_build_args += '-DOPTIX_BUILDING_LIBRARY'
else
  optix_build_args += '-DOPTIX_STATIC_DEFINE'
  optix_consumer_args += '-DOPTIX_STATIC_DEFINE'
endif

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------
optix_lib = library(
  'optix',
  optix_sources,
  include_directories: optix_inc,
  install: true,
  c_args: optix_build_args,
  cpp_args: optix_build_args,
  gnu_symbol_visibility: 'hidden',
  # CMake applies OPTIX_WERROR to library sources only; third-party and test
  # targets stay warning-only so the two mirrors keep the same contract.
  override_options: ['werror=true'],
)

optix_dep = declare_dependency(
  link_with: optix_lib,
  include_directories: optix_inc,
  compile_args: optix_consumer_args,
)

# ---------------------------------------------------------------------------
# Subdirectories
# ---------------------------------------------------------------------------
if get_option('tests')
  subdir('tests')
endif

if get_option('examples')
  subdir('examples')
endif

if get_option('benchmarks')
  subdir('benchmarks')
endif

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
install_subdir(
  'include/optix',
  install_dir: get_option('includedir'),
)

# pkg-config
pkg = import('pkgconfig')
pkg.generate(
  optix_lib,
  description: 'A full-featured argument parsing library for C',
  url: 'https://github.com/hexminds/optix',
)
