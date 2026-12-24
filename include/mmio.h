#ifndef _MMIO_H_
#define _MMIO_H_

// Some very magical values obtained by reading the driver source
#define RAPL_MMIO_STATUS_OFFSET 0x593c
#define RAPL_MMIO_UNITS_OFFSET 0x5938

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
