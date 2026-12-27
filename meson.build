project('pc-power-metrics', 'c', version: '0.0.1', meson_version: '>=1.1.0')

include_dirs = include_directories('include')

sources = files(
  'src/main.c',

  'src/checks.c',
  'src/io.c',
  'src/pcie.c',
  'src/proc.c',
  'src/sample.c',
  'src/zones.c',
)

if get_option('enable_mmio')
  add_project_arguments('-DENABLE_MMIO=1', language: 'c')

  sources += files(
    'src/mmio.c',
    'src/reading_mmio.c'
  )
else
  sources += files(
    'src/msr.c',
    'src/reading_msr.c'
  )
endif

if get_option('buildtype').contains('debug')
  add_project_arguments(
    ['-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-g'],
    language: 'c',
    )
  add_global_link_arguments(['-fsanitize=address,undefined'], language: 'c')
endif

executable(
  'pc-power-metrics',
  sources,
  include_directories: include_dirs,
  install: true,
  c_args: ['-Wall', '-Wextra'],
)
