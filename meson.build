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

san_args = []
san_link = []
if get_option('buildtype').contains('debug')
  san_args = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']
  san_link = ['-fsanitize=address,undefined']
endif

executable(
  'pc-power-metrics',
  sources,
  include_directories: include_dirs,
  install: true,
  c_args: ['-Wall', '-Wextra'] + san_args,
  link_args: san_link,
)
