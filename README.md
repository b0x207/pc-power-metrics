# PC Power Metrics

A simple program that displays metrics about the power consumtion of the device using Intel's RAPL technology.

## Building

You must first setup the project with meson. If you wish to use IOMMU, append `-Denable_mmio=true` to your `meson setup` invocation.

Then, build with `meson compile -C <your selected build dir>`.
If you are not using the IOMMU feature, you will need to make the binary an suid.
This can be done with something equivalent to the following:

```sh
sudo chown root build/pc-power-metrics
sudo chmod u+s build/pc-power-metrics
```

### Using the Justfile

If you have [just](https://just.systems) installed, some convenience commands are available such as `just run` which automatically builds and marks sets the suid.

## Usage

Run the binary `pc-power-metrics` either from your path or in the build directory.
If you pass `looped` as an extra argument, the program will show an infinite live view of the data.
