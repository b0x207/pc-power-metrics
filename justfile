default:
    @just --list

run: build set-suid
    exec build/pc-power-metrics

run-debug: build set-suid
    exec gdb build/pc-power-metrics

build:
    meson compile -C build

setup:
    meson setup build --wipe

set-suid:
    sudo chown root build/pc-power-metrics
    sudo chmod u+s build/pc-power-metrics
