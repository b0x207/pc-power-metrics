project('pc-power-metrics', 'c', version: '0.0.1')

include_dirs = include_directories('include')

sources = files(
  'src/main.c',
  'src/checks.c',
  'src/zones.c',
  'src/reading.c',
  'src/proc.c',
  'src/io.c',
)

executable(
  'pc-power-metrics',
  sources,
  include_directories: include_dirs,
  install: true,
  c_args: ['-Wall', '-Wextra', '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-g'],
  link_args: ['-fsanitize=address,undefined'],
)
