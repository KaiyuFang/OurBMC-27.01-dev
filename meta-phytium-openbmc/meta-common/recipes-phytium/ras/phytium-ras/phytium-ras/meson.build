project(
    'libcper',
    ['c', 'cpp'],
    version: '0.1',
    meson_version: '>=1.1.1',
    default_options: [
        'c_std=c18',
        'cpp_std=c++20',
        'warning_level=2',
        'werror=true',
    ],
)

sdbusplus_dep = dependency('sdbusplus')
json_c_dep = dependency('json-c')
cper_parse_dep = dependency('libcper')
phosphor_dbus_interfaces_dep = dependency('phosphor-dbus-interfaces')
nlohmann_json_dep = dependency('nlohmann_json')
sdeventplus_dep = dependency('sdeventplus')
phosphor_logging_dep = dependency('phosphor-logging')
stdplus_dep = dependency('stdplus')
fmt_dep = dependency('fmt')

add_project_arguments('-std=c++20', language: 'cpp')
add_project_arguments('-Wall', '-Werror', language: 'cpp')
add_project_arguments('-D_POSIX_C_SOURCE=200809L', language: 'c')

library_is_share = get_option('default_library') == 'shared'
include_dir = include_directories('.')

lib_phytium_ras_parse = library(
  'phytium-ras-parse',
  'phytium-ras-parse.cpp',
  include_directories: include_dir,
  version: meson.project_version(),
  dependencies: [
    phosphor_dbus_interfaces_dep,
    nlohmann_json_dep,
    sdbusplus_dep
  ],
  install: true
)

lib_phytium_cper_parse = library(
  'phytium-cper-parse',
  'phytium-cper-parse.c',
  version: meson.project_version(),
  dependencies: [json_c_dep, cper_parse_dep],
  install: true
)

executable(
  'phytium-ras-parse-cli',
  'phytium-ras-parse-cli.c',
  link_with: [lib_phytium_ras_parse, lib_phytium_cper_parse],
  install: true,
  install_dir: get_option('bindir'),
)

executable(
  'phytium-ras-monitor',
  'phytium-ras-monitor.cpp',
  dependencies: [
    sdbusplus_dep,
    sdeventplus_dep,
    phosphor_logging_dep,
    phosphor_dbus_interfaces_dep,
    fmt_dep,
    stdplus_dep
  ],
  link_with: [lib_phytium_cper_parse],
  link_args: ['-lstdc++fs'],
  install: true,
  install_dir: get_option('bindir'),
)

install_headers('phytium-ras-parse.h', 'phytium-cper-parse.h', subdir: 'include')
