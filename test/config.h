// Host (Mac) build of the vendored ScummVM core: what common/scummsys.h
// would otherwise get from __RP2350__ / PICO_ON_DEVICE. Picked up through
// -DHAVE_CONFIG_H. Same answers as the device: little endian, and treat
// unaligned access as needing care (SCUMM then reads multi-byte values
// byte by byte, as it will on the M33).
#ifndef SCUMM_HOST_CONFIG_H
#define SCUMM_HOST_CONFIG_H

#define SCUMM_LITTLE_ENDIAN
#define SCUMM_NEED_ALIGNMENT

#endif
