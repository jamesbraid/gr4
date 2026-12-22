# Default video bring-up on an Origin or Octane IMPACT board

The writes the 6.5.22 and 6.5.30 kernel make to take an IMPACT board from reset to a displayed
1280 x 1024 text console, in order, for the Origin 2000 (IP27) and Octane (IP30) objects. This is
the sequence a console take-back repeats ([taking the board back](hq4-host-interface.md#taking-the-board-back-after-a-crash-or-a-lost-manager)).
The timing arithmetic, file layout and retrace behaviour are in [display-timing.md](display-timing.md).

## Sources and grades

- `mgras_init.o` and `mgras_timing.o` from `usr/cpu/sysgen/IP27boot/mgras.a` and
  `usr/cpu/sysgen/IP30boot/mgras.a` of IRIX 6.5.22 and 6.5.30. Archive SHA-256: 6.5.30 IP27
  `c3b1faac9a98280b...`, 6.5.30 IP30 `32a535dc59572759...`, 6.5.22 IP27 `3944f658d3b1fa91...`,
  6.5.22 IP30 `1185767b3a1ffce8...`. Disassembled with the mips64 `objdump`, relocations on. The
  `mgras_init.o` text of 6.5.22 and 6.5.30 disassembles identically per platform, and the data of
  `mgras_timing.o` is byte-identical across all four archives, so everything below holds for both
  releases.
- No IRIX source was read for this page. The IO6 and Octane PROM images were searched afterwards for the
  same stores and tables ([readback and derivation](timing-readback-and-derivation.md#what-the-proms-do)):
  they carry the same library and record 0 data, so the PROM's sequence is a software expectation that
  the code runs as here, with the differences that page lists.
- **Established** means a store, load or constant at the named object and address. Names of
  registers and fields are the ones used elsewhere in this repository; where a role is not settled
  the entry says so. Nothing here was observed on a board.
- Offsets are from the board's widget window (offset 0 is the widget identification word). All
  stores are the width stated. A "wait" is a poll of the word at `0x020100` (bus status): the code
  proceeds when `((bits 4:0) + 1) >> 1` is below a limit (3, 5, 6, 7 or 8 depending on the routine;
  `mgras_pcd_write` waits for it to be 0). No poll has a time limit.
- Object addresses are `mgras_init.o` text offsets, IP27 first then IP30.

## 1. Reset (`MgrasReset`, 0x1334 and 0x1248)

1. Link reset of the board's Crossbow port: `xwidget_reset` when the board record holds a widget
   handle; otherwise the direct write described in the chips repository's Crossbow page
   (`devices/xbow/family.md`, "Link reset").
2. Widget control word restore: one 32-bit store of the word kept at +0x30 of the board record to
   offset **0x20** of the board window (IP27 0x1388, IP30 0x129c). It sits in the delay slot of the
   call to `MgrasInitDCBctrl`, so it executes **before** the first store of step 3. The kept word is
   what the board window read at offset 0x20 when the board was first found (`MgrasFindBoardAddr`,
   load at 0x328 on IP27 and 0x2b8 on IP30, stored to the record at +0x30). The code does not give it
   a value of its own: what it restores is whatever the board held when IRIX first looked at it
   (value **unknown**; the diagnostic's expected value is 0x32f, see `devices/xtalk`). IRIX source confirms the mechanism: the first-probe routine keeps the word it read from the widget's control register in the board record, and every later reset writes that copy back; no constant is involved, so the value restored is whatever the PROM left. The access is at
   offset 0x20, not 0x24: the board's own widget block is reached at the slot offset, unlike the
   Crossbow's registers at slot + 4 (the identification word is likewise read at offset 0,
   `MgrasGatherInfo` 0xd28).
3. `MgrasInitDCBctrl` (0x153c and 0x1440; the 32-bit stores are identical in both builds and both
   releases), in code order:

   | Offset | Value | Device (by slot) | Grade |
   |---|---|---|---|
   | `0x061048` | `0x1090` | 9, board version | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061008` | `0x1088` | 1 | established store; control word of the clock-program port at `0x070400` (inferred) |
   | `0x061040` | `0x210a` | 8, VC3 | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061028` | `0x108c` | 5, CMAP1 | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061020` | `0x108c` | 4, CMAP0 | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061018` | `0x108c` | 3, CMAP broadcast | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061030` | `0x1084` | 6, DAC | established store; the 6.5.7 library names this word (board-version, VC3, CMAP, DAC) and the slot follows from the distinct value |
   | `0x061038` | `0x318c` | 7, PP1 (the XMAP sits inside it) | established store; the library calls this the PP1 control word |
   | `0x011088` | `0x068f` | not a display-bus slot | established store; the register is `ksync_ctl` in the 6.5.7 library (decimal 1679), function unknown |
   | `0x060008` | `0x0002` | not a display-bus slot | established store; the board-bus FIFO low-water level (`bfifo_lw`) in the 6.5.7 library |
   | `0x061078` | `0x14a58` | 15 | established store; control word of the I2C master at `0x073c00` (inferred) |

   The slot is `(offset - 0x061000) / 8`. On the Origin and Octane the display-bus control words
   are therefore 8 bytes apart from `0x061000` and the device windows start at `0x070000`
   (`0x070000 + 0x400 * device`; VC3 at `0x072000`, DAC at `0x071800`, XMAP at `0x071c00`). The
   Indigo2 kernel object (6.5.0 IP28, as disassembled under `software/kernel/disasm/mgras_init/`)
   stores the same values for devices 3 to 9 (`0x108c`, `0x1084`, `0x318c`, `0x210a`, `0x1090`) at
   `0x068000 + 4 * device`, which is the layout `MGRAS.h` lists. It has no stores for device 1,
   device 15 or the two non-slot rows; it stores 6, 2 and 140 at `0x050108`, `0x05010c` and
   `0x050110` instead. Field meanings of the words (CS setup, hold and width, ack
   mode) are in `registers.toml` as inferred.
4. Wait until bus-status fill is below 8 (no limit).
5. `0x072408` (board configuration word) = `0x40000000`; `0x011000` = `0x108d`; `0x011008` =
   `0x765b900f`; the board record's initialised flag (+0x20) = 0.

## 2. Which timing record: the monitor ID

- **Monitor ID read, established** (`MgrasGatherInfo`, IP27 0xf54 to 0xf84): byte at `0x071308`,
  bits 7:4, stored in the board info record at +41. Every captured Origin and Octane board
  printed 0xf ([board-identity.md](../../devices/mgras/board-identity.md)). `MgrasGatherInfo` runs
  on the first call for a board only; a later take-back reuses the stored byte.
- **Lookup, established** (`mgrasInitBoard`, IP27 0xb6c to 0xc84, IP30 same shape): the object
  `mgras_timing.o` holds `mgras_default_timing`, 18 pairs of (monitor type, record index), and
  `mgras_num_monitor_defaults` = 18. The loop compares the monitor byte with every pair's type
  and keeps the index of the last match (no early exit); with no match the index is 0. The monitor byte
  is masked to four bits, so the entries for `0x82` and `0x83` cannot be reached from this read. Types
  `1`, `9`, `0xb` give index 1; `0x82` gives 2; `0x83` gives 3; every other type, `0` and `0xf`
  included, gives 0. An info byte at +44 equal to 2 (two raster engines; how it is built from the board-version bytes is in
  [readback and derivation](timing-readback-and-derivation.md#how-a-driver-counts-raster-engines)) selects
  `mgras_timing_tables_2RSS`, otherwise `mgras_timing_tables_1RSS`; each holds four record
  pointers. `MgrasRecordTiming` copies the record (136 bytes, plus its two tables and the DAC
  triple) into kernel memory and keeps the copy's pointer per board; `MgrasSetTiming` and the
  other timing routines read that copy.
- **Default after reset:** monitor ID 0xf, one raster engine: 1RSS record 0, 1280 x 1024 at 60 Hz,
  pixel clock byte 107 MHz. Whether a board with no monitor reads 0xf is unknown; only IDs 1, 9 and 0xb leave record 0.
- Record words used by the bring-up (record 0 of 1RSS; the 2RSS record 0 differs as noted). Word offsets are
  into the 136-byte record:

  | Record offset | 1RSS rec 0 (default) | Use |
  |---|---|---|
  | +0x00 | `0` | flag word; bit 30 clear sends `MgrasSetTiming` through the RSS step (section 3 step 13); bit 5 is the clock-select flag below; bits 1 to 3 feed the VC3 control shadow |
  | +0x04, +0x08 | 1280, 1024 | width, height |
  | +0x0c, +0x10 | 60, 107 | rate (Hz), pixel clock (MHz) |
  | +0x18 / +0x20 | frame table, 38 halfwords | loaded at VC3 SRAM `0x380` |
  | +0x28 / +0x30 | line sequences, 342 halfwords | loaded at VC3 SRAM `0` |
  | +0x38 | pointer to DAC bytes `02 04 91` | PLL R, V, control |
  | +0x44, +0x48, +0x4c | `0x1c0c8240`, `0x003fffff`, `0x3ff` | XMAP words (section 3 step 14) |
  | +0x50, +0x54, +0x58, +0x5c | `0xbb`, `0x37bd`, `0x124`, `0x140` | XMAP words |
  | +0x60 | `0x013ff801` | XMAP word |
  | +0x64, +0x68, +0x6c | `0`, `0x1c0`, `0x240` | +0x6c goes to the raster step |

  2RSS record 0 differs in +0x50 `0x3bb`, +0x54 `0x3bdd`, +0x58 `0x1ee`, +0x5c `0x120`, the DAC
  pointer (same bytes `02 04 91`) and its tables. Records 1 to 3 differ as the table in
  [display-timing.md](display-timing.md#built-in-timing-records) says; their XMAP words differ too
  (the 1024 x 768 record has `0x280002e0` at +0x44, `0x2ff` at +0x4c, `0x166` at +0x50, `0xa4` at
  +0x58, `0xc0` at +0x5c and `0x160`, `0x280`, `0x2e0` at +0x64 to +0x6c).

## 3. `MgrasInitRasterBackend` (0x15a4 and 0x14a8), IP27 offsets

Calls, in order: `MgrasInitDac`, `MgrasSyncREPPs`, `MgrasSyncPPRDRAMs`, `MgrasSetTiming`,
`MgrasInitVC3`, `MgrasInitXMAP`, `MgrasInitCCR`, `MgrasInitRSS`, `MgrasInitCMAP`,
`MgrasBlankScreen(unblank)`. The raster-engine and RDRAM synchronisation, current calibration and raster state
routines are on [the Indigo2 cold-start page](indigo2-raster-cold-start.md), traced in the Indigo2 object (its offsets
are the Indigo2 ones, `0x10000` below these); the XMAP and CMAP routines are not covered here. The routines that touch
the DAC and VC3:

**`MgrasInitDac` (0x262c; identical stores on IP30).** The DAC address register is the byte pair
`0x071810` (high) and `0x071811` (low); a halfword store to `0x071810` writes both. Data goes to the
byte at `0x071910`; the gamma ramp goes to the halfword port `0x071890`.
1. bytes `3`, `2`, `3` to `0x071988` (role unknown).
2. address `0x05` (byte to `0x071811`), data `0x89`.
3. then address (halfword) / data byte: `0x0d00` / `0x40`; `0x0400` / `0xff`; `0x0500` / `0x89`;
   `0x0600` / `0xec`; `0x0700` / `0xc0`; `0x0800` / `0x06`; `0x0402` / `0x01`.
4. address halfword `0`, then for each `i` from 0 to 255 (loop bound `i < 256`) three halfword
   stores of `(i << 8) | 2` to `0x071890`: the 10-bit value `4 * i + 2` left-aligned, once per
   colour. This matches the 10-bit ramp in [prom-handoff.md](../../devices/mgras/prom-handoff.md).
No delay calls inside. That the address pair is a 16-bit register address and which DAC register
each address is are **inferred** (the ADV7162 address space; the PLL registers are the ones in
[display-timing.md](display-timing.md#clocks)).

**`MgrasSetTiming` (0x17bc; IP30 0x16c0)**, called with the board's timing record and with its
two optional arguments 0 (so the unconditional forms below are the ones taken):
1. wait fill < 5.
2. XMAP index port `0x071c88` (byte) = `0x20`, `0x071f00` (word) = `0`; index `0x0c`, `0x071f00` = `0`.
3. wait fill < 8.
4. `0x072408` = **`0xc8000000`**.
5. `MgrasSetDacTiming` (0x1c5c): wait fill < 3; DAC address `0x0c` then data = record R byte; address
   `0x0f` then data = V byte; address `0x09`, then data = control byte (stored in the delay slot of
   the first delay call); `us_delay(1000)`; `us_delay(100000)` (a 100 ms settle). For the default
   record: R = 2, V = 4, control = `0x91`.
6. Pixel-clock program lookup (established, IP27 0x18d4 to 0x1920): a table of 9 entries (12 bytes each:
   a threshold in MHz and an 8-byte program) starting 0x408 bytes into the object's `.data`; it
   picks the first entry whose threshold is at least the record's pixel clock byte (the last
   entry if none, after two `cmn_err` messages).

   | Threshold (MHz) | 12 | 16 | 25 | 32 | 50 | 64 | 100 | 133 | 160 |
   |---|---|---|---|---|---|---|---|---|---|
   | Program bytes 0 to 6 | `05 20 00 25 09 04 00` | `05 20 00 26 09 04 00` | `05 10 00 25 04 02 00` | `05 20 00 26 09 04 00` | `05 00 00 25 04 02 01` | `05 00 00 26 04 02 01` | `01 00 00 25 04 02 03` | `00 00 00 25 05 00 06` | `00 00 00 26 05 00 06` |

   107 MHz picks the 133 entry; 65 MHz the 100 entry.
7. `mgras_pcd_write` (0x16e4): for each of the 7 program bytes, wait until fill is 0, then store 8
   bytes to `0x070400`, one per bit, least significant bit first: value = the bit, and the very last bit
   of the seventh byte also has bit 1 set. The device behind `0x070400` is the ICS1562 pixel-clock doubler chip (display-bus device 1, the one the `0x061008` store configures) per the 6.5.7 IRIX library, **established**
   (the routine's name suggests a programmable clock; an inference from a name only).
8. wait fill < 7; `0x072408` = **`0xe8000000`**, or `(word | 0xe8) << 24` when the caller passes a
   per-board word (bit 0 of it is set from record flag bit 5, so `0xe9000000`). The same code
   is in the IP30 object (IP30 0x18a0 to 0x18b8).
9. Delay slot of the next call: `0x072038` = `0x1f000100` (VC3 register `0x1f`, value `0x0001`).
10. `MgrasSetVC3Timing` (0x1d1c; IP30 0x1c80): wait fill < 8; `0x072038` = `0x1f000300` when the
    record's pixel clock byte is below 85 MHz, else `0x1f000100`; load the line sequences at VC3 SRAM
    address 0; wait; `0x072038` = `0x00038000` (register 0, value `0x0380`: the frame table
    address); load the frame table at SRAM `0x380`; wait fill < 6; `0x072038` =
    `0x06000000 | ((width << 5) & 0xffff) << 8` (register 6, `0xa000` for 1280; `0x8000` for 1024);
    `0x072038` = `0x04050000` (register 4, value `0x0500`); `0x072038` = `0x05093e00` (register 5,
    value `0x093e`); then the register `0x1e` shadow is set to `0x1e` (flag bit 2 clear) or
    `0x9e`, with `0x20` added when flag bit 1 is set and `0x40` more when bit 3 is also set (shadow at
    +84 of the board record on IP27, +80 on IP30). The role of register 6's value as scan length is
    inferred.
    SRAM load (`MgrasLoadVC3SRAM`, 0x8a80): `0x072038` = `0x07000000 | (address << 8)`
    (register 7, the SRAM address), then one halfword store to `0x072190` per entry, waiting for the
    fill every eighth entry, then a read-back verify (`MgrasVerifyVC3SRAM`).
11. `MgrasEnableVideoTiming(1)` (0x8e84): wait fill < 8; `0x072038` = `0x1e000000 | (shadow << 8)`, for the
    default record `0x1e001e00`. With argument 0 it writes `0x1e000000`.
12. `MgrasCalcScreenSize` reads the record's width and height. They are stored later (step 15).
13. If record flag bit 30 is clear (the default): `MgrasSetRSSTiming` (0x2254) runs first. It turns video
    timing off (`0x1e000000`), issues two 64-bit numeric stores to `0x120400` (a word built from
    the width and the raster-engine count with the command header `0x00196e04`, then the record word at
    +0x6c ORed with the header `0x00196d04` in the high half), and turns video timing on again. They are
    the draw-buffer size and pointer words; the size formula, and the uninitialised stack slot that
    supplies its upper bits, are in
    [readback and derivation](timing-readback-and-derivation.md#what-the-two-64-bit-stores-of-mgrassetrsstiming-program).
    With flag bit 30 set the step is skipped.
14. `MgrasSetXMAPTiming` (0x1f44), flag bit 30 clear path: `0x071c08` (byte) = 1, `0x071c88` = 1,
    `0x071d08` (byte) = `0x48`; then through index port `0x071c88` and data port `0x071f00`:
    index `0x20` = record +0x60; index `0x08` = record +0x48; index `0` = record +0x44; index `4` =
    record +0x4c; index `0x0c` = (record +0x50) | `0x100`; index `0x10` = +0x54; index `0x14` = +0x58;
    index `0x18` = +0x5c; index `0` selected again; then the word `0x071d00` = `0x8073f |
    (((raster engine count - 1) & 3) << 20)`. The XMAP register meanings are mostly inferred
    (`devices/pp1`, [video-sync.md](../../devices/mgras/video-sync.md)).
15. `MgrasRecordTiming` runs again with the record (same copy as in section 2); then the board info
    record gets the rate byte at +42 and, when flag bit 30 is clear, the width and height halfwords at
    +32 and +34.

**`MgrasInitVC3` (0x2984; identical stores on IP30)**, all through `0x072038` and the SRAM data
port `0x072190`: register 7 = `0x0500`, then (record height) halfwords of `0x0d7c`; halfword `0xffff`; register
7 = `0x093e`, then (height) halfwords of `0x46be`; halfword `0xffff`; the two-halfword block
`0000 ffe0` loaded at SRAM `0x0d7c` and again at `0x46be`; `MgrasClearCursor` (a zero block of 128 halfwords at SRAM
`0x400`, then registers 1 = `0x0400`, 2 = `0x0280`, 3 = `0x0200`); register `0x1d` = `0xfffc`; byte
`3` to `0x070d88` (role unknown). What the `0x0d7c` and `0x46be` entries mean is **unknown** (display-ID table
contents; see [cursor-and-did.md](../../devices/vc3/cursor-and-did.md)).

**Unblank (`MgrasBlankScreen(0)`, 0x9d4c; IP30 0x9ee0):** DAC address `0x04` (byte `0x071811`), data
`0xff` (byte `0x071910`). Blank writes data `0`. The IP30 object also stores `3` (unblank) or `1`
(blank) to `0x070d88`, and calls the flat-panel on and off routines.

## 4. The default tables (1RSS record 0, 1280 x 1024 at 60 Hz)

The parameters these tables encode, and the rules for generating equivalents, are in
[readback and derivation](timing-readback-and-derivation.md#2-deriving-1280-x-1024-at-60-hz-without-the-tables).

Both tables are halfwords, big-endian, in `mgras_timing.o` `.data` (frame table at `.data+0x340`, line
sequences at `.data+0x90`). Decoding: [display-timing.md](display-timing.md#line-and-frame-tables).
The frame table is (line sequence halfword address, repeat count) pairs ending at repeat 0; its
counts sum to 1,065 lines.

Frame table, loaded at SRAM `0x380`, 38 halfwords:

```
0000 0001 0012 0001 0024 0001 0037 0001
004a 0002 005d 0001 0070 001e 0084 0001
009c 0001 00b8 0059 00d5 0080 00f2 0100
00b8 0200 00d5 0025 010f 0001 012e 0001
004a 0001 0143 0001 0000 0000
```

Line sequences, loaded at SRAM `0`, 342 halfwords:

```
1713 53c1 3c13 53c1 3d13 57c1 2413 57c9 7fd3 7fd3 7fd3 7fd3 7fd3 05d3 0e93 8613
d7c1 0000 1713 77c1 3c13 73c1 3d13 77c1 2413 77c9 7fd3 7fd3 7fd3 7fd3 7fd3 05d3
0e93 8613 f7c1 0012 1713 77c1 3c13 73c1 3d13 77c1 2413 77c9 7fd3 7fd3 7fd3 7fd3
60d3 2453 77d9 0e97 8617 f7d1 0024 1713 7fd1 2513 7bd1 1797 3d17 7fd1 2417 7fd9
7fd7 7fd7 7fd7 7fd7 7fd7 05d7 0e97 8617 ffd1 0037 1713 7fd1 2513 7bd1 1797 3d17
7fd1 2417 7fd9 7fd7 7fd7 7fd7 7fd7 7fd7 05d7 0e97 8617 ffd1 004a 1713 3fd1 2513
3bd1 1797 3d17 3fd1 2417 3fd9 7fd7 7fd7 7fd7 7fd7 7fd7 05d7 0e97 8617 bfd1 005d
1713 7fd1 2513 7bd1 1797 3d17 7fd1 1017 7fd9 1495 7fd5 7fd5 7fd5 7fd5 70d5 14d7
0e97 8617 ffd1 0070 1713 7fd1 2513 7bd1 1797 3d17 7fd1 1017 7fd9 1495 7fd5 7fd5
7fd5 7fd5 2dd5 3555 7ed9 0e55 7fd9 14d7 0e97 8617 ffd1 0084 1733 7fd3 0833 7bd3
0ba3 12b3 17b7 2f37 7fd3 0ebf 103f 7fdb 13bd 01bc 60fc 0aec 7ffc 36fc 0bec 7ffc
7ffc 44fc 13fe 01ff 0ebf 863f ffd3 009c 053b 7fd3 12b3 0833 7bd3 0ba3 12b3 17b7
2f37 7fd3 0ebf 103f 7fdb 13bd 01bc 60fc 0aec 7ffc 36fc 0bec 7ffc 7ffc 44fc 13fe
01ff 0ebf 863f ffd3 00b8 053b 7fd3 12b3 0833 7bd3 0ba3 12b3 17b7 2f37 7fd3 0ebf
103f 7fdb 13bd 01bc 60fc 0aec 7ffc 36fc 0bec 7ffc 7ffc 44fc 13fe 01ff 0ebf 863f
ffd3 00d5 053b 7fd3 12b3 0833 7bd3 0ba3 12b3 17b7 2f37 7fd3 0ebf 103f 7fdb 13bd
01bc 5ffc 0bec 7ffc 36fc 0bec 7ffc 7ffc 44fc 13fe 01ff 0ebf 863f ffd3 00f2 053b
7fd3 12b3 0833 7bd3 0ba3 12b3 17b7 2f37 7fd3 0ebf 103f 7fdb 13bd 01bc 60fc 0aec
7ffc 36fc 0bec 7ffc 7ffc 44fc 13fe 01ff 04bf 0a3f 7fda 863f ffd2 010f 051b 7fd1
1293 2513 7bd1 1797 3d17 7fd1 1017 7fd9 1495 7fd5 7fd5 7fd5 7fd5 70d5 14d7 0e97
8617 ffd1 012e 1713 7fd1 2513 7bd1 1797 3d17 7fd1 2417 7fd9 7fd7 7fd7 7fd7 7fd7
7fd7 05d7 0e93 8613 ffc1 0143
```

## Unknown

- The bit 0 of `0x070d88` and the I2C master's control word `0x061078`; `0x011088` (kernel sync control), `0x060008` (board-bus FIFO low
  water), `0x071988` (DAC mode reset pulse) and `0x061008` (pixel-clock doubler port) are named by the 6.5.7 library and
  `0x070d88` bit 1 looks like a colormap output enable
  ([the table](timing-readback-and-derivation.md#roles-of-the-six-stores)).
- The widget control word's value: it is restored from a copy, never set from a constant.
- The full XMAP word meanings, and what each field of the doubler's 56-bit program sets.
- What the PROM does on an Octane with `console=d`; the IO6 PROM's sequence is checked for presence only.
- The values the Indigo2-era `MGRAS.h` offsets give on an Origin: that header's display-bus control
  offsets are the Indigo2 map, not this one.
