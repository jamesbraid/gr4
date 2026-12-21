/* generated from devices/cmap/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 8ce92bb3235bab5c4d22d69932a064b04c57c17ede12a7c146fa680b999344bd */
/* CMAP colour map chips of the Impact graphics subsystem */
#ifndef CMAP_GEN_H
#define CMAP_GEN_H

#include <stdint.h>


/*
 * Port: low byte of the palette address, sent first on the wire. The
 * sixteen-bit address port at 0x30 is this port followed by addr_hi in one
 * store. No store to it was found in the diagnostic, the library source or the
 * shipped kernel objects.
 */
/* addr_lo: rw8, reset unknown */
#define CMAP_ADDR_LO_OFFSET                          0x8u /* inferred */

/*
 * Port: palette entry address, a sixteen-bit store that the bus splits into the
 * low byte for addr_lo and then the high byte for addr_hi, so software stores
 * the entry number byte-swapped. Every shipped loader (library, diagnostic and
 * kernel) uses this port. The diagnostic and the loaders write it before a run
 * of colour writes or reads, twice in a row as a workaround for the address
 * being lost at random when the bus turns between writing and reading. The
 * loaders set the address once per run of colour writes, so a write is read as
 * stepping the address (inferred); a comment in the diagnostic says the counter
 * wraps to zero after the last entry, and that the first read right after a
 * write is not guaranteed, so it starts reading at the last entry and discards
 * the first value.
 */
/* addr: rw16, reset unknown */
/* software expectation */
#define CMAP_ADDR_OFFSET                             0x30u
#define CMAP_ADDR_ENTRY_SHIFT                        0 /* inferred */
#define CMAP_ADDR_ENTRY_MASK                         0x1fffu
#define CMAP_ADDR_ENTRY_INPLACE (CMAP_ADDR_ENTRY_MASK << CMAP_ADDR_ENTRY_SHIFT)

/*
 * Port: high byte of the palette address, sent second on the wire. Reached by
 * the second byte of the sixteen-bit address store. No separate store to it was
 * found in the diagnostic, the library source or the shipped kernel objects.
 */
/* addr_hi: rw8, reset unknown */
#define CMAP_ADDR_HI_OFFSET                          0x88u /* inferred */

/*
 * Port: palette entry data, a three-byte access. A write stores one entry at
 * the current address and steps it; a read returns one entry. The loaders pack
 * red in bits 31:24, green in 23:16 and blue in 15:8, and the diagnostic's read
 * helper unpacks the same bytes.
 */
/* pal: rw32, reset unknown */
/* software expectation */
#define CMAP_PAL_OFFSET                              0x118u
/* software expectation */
#define CMAP_PAL_RED_SHIFT                           24
#define CMAP_PAL_RED_MASK                            0xffu
#define CMAP_PAL_RED_INPLACE (CMAP_PAL_RED_MASK << CMAP_PAL_RED_SHIFT)
/* software expectation */
#define CMAP_PAL_GREEN_SHIFT                         16
#define CMAP_PAL_GREEN_MASK                          0xffu
#define CMAP_PAL_GREEN_INPLACE (CMAP_PAL_GREEN_MASK << CMAP_PAL_GREEN_SHIFT)
/* software expectation */
#define CMAP_PAL_BLUE_SHIFT                          8
#define CMAP_PAL_BLUE_MASK                           0xffu
#define CMAP_PAL_BLUE_INPLACE (CMAP_PAL_BLUE_MASK << CMAP_PAL_BLUE_SHIFT)

/*
 * Port: command. The diagnostic, the PROM library and the kernel write 3 (the
 * library's name is unmask pipes; the diagnostic says enable the timing pipes)
 * before every palette load; flat-panel builds of the library clear one named
 * bit (reset 1) from it, and the shipped kernels store 1 when blanking and 3
 * when unblanking, which makes reset 1 bit 1 (inferred). A read of each chip's
 * own copy is defined in the header but no shipped code does it, so what a read
 * returns is unknown. The other bit meanings, and what bit 1 does, are unknown.
 */
/* cmd: rw8, reset unknown */
/* software expectation */
#define CMAP_CMD_OFFSET                              0x188u

/*
 * Port: status, read per chip. The loaders wait on it between runs of palette
 * writes: the older builds wait until bit 3 is set and the Octane build waits
 * until bit 2 is clear. Other bits are not read.
 */
/* status: r8, reset unknown */
/* software expectation */
#define CMAP_STATUS_OFFSET                           0x208u
#define CMAP_STATUS_READY_SHIFT                      3 /* inferred */
#define CMAP_STATUS_READY_MASK                       0x1u
#define CMAP_STATUS_READY_INPLACE (CMAP_STATUS_READY_MASK << CMAP_STATUS_READY_SHIFT)
#define CMAP_STATUS_BUSY_SHIFT                       2 /* inferred */
#define CMAP_STATUS_BUSY_MASK                        0x1u
#define CMAP_STATUS_BUSY_INPLACE (CMAP_STATUS_BUSY_MASK << CMAP_STATUS_BUSY_SHIFT)

/*
 * Port: chip revision, read per chip. The diagnostic masks the low three bits,
 * requires each chip to be at least REVISION_MIN, checking each one separately
 * with no test that the two agree, and warns when either is above
 * REVISION_MAX_EXPECTED. Values 2, 3 and 4 are revisions D, E and F.
 */
/* rev: r8, reset unknown */
/* software expectation */
#define CMAP_REV_OFFSET                              0x308u
/* software expectation */
#define CMAP_REV_REVISION_SHIFT                      0
#define CMAP_REV_REVISION_MASK                       0x7u
#define CMAP_REV_REVISION_INPLACE (CMAP_REV_REVISION_MASK << CMAP_REV_REVISION_SHIFT)

/*
 * Port: the last select. The diagnostic's read-back writes 0 to it before
 * reading a palette and reads it once afterwards, with a comment that this puts
 * a revision 2.0 chip in its diagnostic read mode and takes it out again.
 * Nothing else is known of the register; see devices/cmap/behaviour.md.
 */
/* reserved: rw8, reset unknown */
/* software expectation */
#define CMAP_RESERVED_OFFSET                         0x388u

/* software expectation */
#define CMAP_CMD_ENABLE_TIMING_PIPES                 0x3u
/* software expectation */
#define CMAP_DCB_DEVICE_ALL                          0x3u
/* software expectation */
#define CMAP_DCB_DEVICE_CMAP0                        0x4u
/* software expectation */
#define CMAP_DCB_DEVICE_CMAP1                        0x5u
/* software expectation */
#define CMAP_ENTRIES                                 0x2000u
#define CMAP_ENTRY_BITS                              0x18u /* inferred */
/* software expectation */
#define CMAP_REVISION_MAX_EXPECTED                   0x4u
/* software expectation */
#define CMAP_REVISION_MIN                            0x2u

#endif /* CMAP_GEN_H */
