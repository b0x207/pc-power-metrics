#ifndef _MMIO_H_
#define _MMIO_H_

#define PCIE_CLASS_SIGNAL_PROCESSING_CONTROLLER 0x11
#define PCIE_SUBCLASS_SIGNAL_PROCESSING_CONTROLLER 0x80
#define PCIE_VENDOR_INTEL 0x8086

/**
 * Enumerates all available PCIe devices and searches for a matching one that
 * supports RAPL
 */
char *find_rapl_mmio();

/**
 * Unbinds the MMIO driver from the specified device. If the driver is already
 * unbound, this function completes without error.
 */
int unbind_mmio_driver(char *device_path);


/**
 * Rebinds the MMIO driver from the specified device. If the driver is already
 * rebound, this function completes without error.
 */
int rebind_mmio_driver(char *device_path);

#endif // _MMIO_H_
