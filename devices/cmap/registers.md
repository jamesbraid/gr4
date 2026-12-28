<!-- generated from devices/cmap/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 6fed4eff1e07382b97e615467d7904841ef5c30cb28bca21b2104f0165deccb8 -->

# CMAP colour map chips of the Impact graphics subsystem

The two colour map chips (CMAP0 and CMAP1), each a table of 8192 entries of 24-bit colour that
turns colour-index pixels into RGB. Every register is a port in the chip's display-bus window,
so the offsets are bytes from the window start and each port's offset encodes its register
select and access width. The window address depends on the board's map and is not given here;
the broadcast window writes both chips at once. The DAC and the XMAP router on the same bus are
not covered here. Grades follow the repository legend.

Unit `cmap`, macro prefix `CMAP`.
Default source: irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Registers

| Register | Offset | Access | Width | Count | Space | Reset | Grade | Source |
|---|---|---|---|---|---|---|---|---|
| `addr_lo` | 0x8 | rw | 8 |  |  | unknown | inferred | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `addr` | 0x30 | rw | 16 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `addr_hi` | 0x88 | rw | 8 |  |  | unknown | inferred | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `pal` | 0x118 | rw | 32 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `cmd` | 0x188 | rw | 8 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `status` | 0x208 | r | 8 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `rev` | 0x308 | r | 8 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |
| `reserved` | 0x388 | rw | 8 |  |  | unknown | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |

### Register `addr_lo`

Port: low byte of the palette address, sent first on the wire. The sixteen-bit address port at 0x30 is this port followed by addr_hi in one store. No store to it was found in the diagnostic, the library source or the shipped kernel objects.

### Register `addr`

Port: palette entry address, a sixteen-bit store that the bus splits into the low byte for addr_lo and then the high byte for addr_hi, so software stores the entry number byte-swapped. Every shipped loader (library, diagnostic and kernel) uses this port. The diagnostic and the loaders write it before a run of colour writes or reads, twice in a row as a workaround for the address being lost at random when the bus turns between writing and reading. The loaders set the address once per run of colour writes, so a write is read as stepping the address (inferred); a comment in the diagnostic says the counter wraps to zero after the last entry, and that the first read right after a write is not guaranteed, so it starts reading at the last entry and discards the first value.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 12:0 | `entry` | inferred |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Palette entry number as the chip receives it (low byte first); these bit positions are not those of the halfword software stores, which has the two bytes swapped. The address tests use bit 12 as the top bit. |

### Register `addr_hi`

Port: high byte of the palette address, sent second on the wire. Reached by the second byte of the sixteen-bit address store. No separate store to it was found in the diagnostic, the library source or the shipped kernel objects.

### Register `pal`

Port: palette entry data, a three-byte access. A write stores one entry at the current address and steps it; a read returns one entry. The loaders pack red in bits 31:24, green in 23:16 and blue in 15:8, and the diagnostic's read helper unpacks the same bytes.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:24 | `red` | established |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |  |
| 23:16 | `green` | established |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |  |
| 15:8 | `blue` | established |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |  |

### Register `cmd`

Port: command. The diagnostic, the PROM library and the kernel write 3 (the library's name is unmask pipes; the diagnostic says enable the timing pipes) before every palette load; flat-panel builds of the library clear one named bit (reset 1) from it, and the shipped kernels store 1 when blanking and 3 when unblanking, which makes reset 1 bit 1 (inferred). A read of each chip's own copy is defined in the header but no shipped code does it, so what a read returns is unknown. The other bit meanings, and what bit 1 does, are unknown.

### Register `status`

Port: status, read per chip. The loaders wait on it between runs of palette writes: the library, the shipped kernels and the Octane PROM wait until bit 3 is set; only the diagnostic's Octane build waits until bit 2 is clear. Other bits are not read.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 3 | `ready` | inferred |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Waited on for set by the library, kernels and PROM; read as FIFO ready. |
| 2 | `busy` | inferred |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Waited on for clear by the diagnostic's Octane build; read as FIFO busy. |

### Register `rev`

Port: chip revision, read per chip. The diagnostic masks the low three bits, requires each chip to be at least REVISION_MIN, checking each one separately with no test that the two agree, and warns when either is above REVISION_MAX_EXPECTED. Values 2, 3 and 4 are revisions D, E and F.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 2:0 | `revision` | established |  | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header |  |

### Register `reserved`

Port: the last select. The diagnostic's read-back writes 0 to it before reading a palette and reads it once afterwards, with a comment that this puts a revision 2.0 chip in its diagnostic read mode and takes it out again. Nothing else is known of the register; see devices/cmap/behaviour.md.

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `CMD_ENABLE_TIMING_PIPES` | 0x3 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Value the diagnostic's timing initialisation writes to the command port; its debug message calls it enabling the timing pipes. |
| `DCB_DEVICE_ALL` | 0x3 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Display-bus device number of the broadcast window that writes both chips: the cmapall window in the diagnostic header. The diagnostic writes the palette and command through it and reads each chip separately. |
| `DCB_DEVICE_CMAP0` | 0x4 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Display-bus device number of the first chip. The board's start-up stores give device 4 its own control word, and the chip's revision byte is read from its window. |
| `DCB_DEVICE_CMAP1` | 0x5 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Display-bus device number of the second chip, read the same way. |
| `ENTRIES` | 0x2000 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Palette entries per chip. The diagnostic's address tests span all 8192. A diagnostic comment says the entry counter wraps to zero after the last (software expectation, no measurement). |
| `ENTRY_BITS` | 0x18 | inferred | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Width of a palette entry: the diagnostic compares 24 bits of each entry read back (8 bits each of red, green and blue). |
| `REVISION_MAX_EXPECTED` | 0x4 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Highest revision value the diagnostic knows; above it the diagnostic warns that the software may not be compatible. |
| `REVISION_MIN` | 0x2 | established | irix-6.5.7 standalone graphics diagnostic: hardware-structure header, simulation header, VC3 module, CMAP module, macro header | Lowest revision value the diagnostic accepts; below it the diagnostic fails the check. |

## Test vectors

A vector is a value recorded from a source. An example only shows the layout.

| Target | Value | Kind | Decoded |
|---|---|---|---|
| `pal` | 0x12345600 | vector | red=18, green=52, blue=86 |
