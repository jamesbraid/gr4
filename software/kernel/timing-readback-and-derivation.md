# IMPACT video timing: what can be read back, and how to derive it

Written for a driver that must put an Origin 2000 or Octane IMPACT board back to 1280 x 1024 at 60 Hz
after a crash, without carrying SGI's timing tables. The approach: read whatever the board lets a
driver read at attach time, and generate the rest from rules and published numbers. The write
sequence this page leans on is [default video bring-up](default-video-bringup.md); the table formats
and clock arithmetic are in [display timing](display-timing.md).

## Sources and grades

- `mgras_init.o`, `mgras_retrace.o`, `mgras_tex.o`, `mgras.o`, `mgras_i2c.o` and `mgras_timing.o`
  from the 6.5.30 `IP27boot/mgras.a` and `IP30boot/mgras.a`, disassembled with the mips64 `objdump`.
  Addresses are text offsets in `mgras_init.o` (IP27 first) unless another object is named. The board-window
  loads that bear on timing are listed below; others exist (colormap, I2C, MCO) and are not timing state.
- The IO6 PROM 6.156: the gzip payload at file offset `0x1000` of `io6prom.img` (SHA-256 `024d2f28b526...`), which
  decompresses to 773,406 bytes with SHA-256 `bf341a71821541233cb96459f6b99f6f4ecd2cf90f7e9321d918686ee6c25047`,
  link base `0xc000000011c00000`, file offset = address minus base) and the Octane PROM 4.17
  (`IP30prom.bin`, SHA-256 `ee4722ca6f9b821ffadf156346c4d69bf5be71fc4b911cee75e36a1f51a49972`),
  disassembled linearly. Both were searched for the same stores and tables, not traced end to end.
- The shipped timing files `usr/gfx/ucode/MGRAS/vof/*.sdb` and `vof/2RSS/*.sdb` of the 6.5-base and
  6.5.30 media sets, parsed with the layout in [display timing](display-timing.md). They carry the
  format's own porch fields, which the derivation below is checked against.
- Linux `drivers/video/fbdev/core/modedb.c` (Library root `linux`, `vesa_modes[20]`) for the public
  1280 x 1024 at 60 Hz numbers.
- Device-window decode: an offset from the board base is `0x070000` plus the display-bus address
  (device in bits 14:10, register select in bits 9:7, access width in bits 4:3), as
  `DCB_ADDR` in `devices/mgras/registers.toml` has it (inferred there).
- IRIX source: the 6.5.7 PROM library for this board and the 6.5.7 diagnostic were read for the monitor-ID default, the
  pixel-clock doubler program, the display-bus control stores and the DAC reset; the rest of the page rests on the shipped objects.

Grades: **software expectation** is an instruction or constant at a named object and address, and what the shipped code assumes the hardware does; **established** is a document page; **inferred**
follows by stated reasoning; **unknown** is not derived. Nothing here was observed on a board.

## 1. What a driver can read back

### Read paths that exist in the kernel (software expectation)

| State | How the kernel reads it | Where |
|---|---|---|
| VC3 SRAM, any halfword (line table at 0, frame table at `0x380`, display-ID tables, cursor glyph) | store `0x07000000 \| (address << 8)` to `0x072038` (VC3 register 7, the SRAM address), then 16-bit loads from `0x072190`. One address store, then consecutive loads; the loop never re-stores the address between entries, so the read pointer advances by itself on each read (software expectation). Before the first load, and before every eighth, it waits for the bus-status fill (low five bits of `0x020100`, as `((n + 1) >> 1)`) to reach 0. | `MgrasVerifyVC3SRAM` 0x86d8 |
| VC3 register `0x1f` (revision, bits 7:6) | byte store of the index `0x1f` to `0x072008`, then a 16-bit load from `0x0720b0` | `MgrasStart` in `mgras.o` 0x2570 to 0x2584 |
| VC3 register `0x0b` (vertical line counter) | same pair with index `0x0b` | `MgrasGetVertLineCnt` in `mgras_tex.o` 0x7ac |
| Monitor ID | byte at `0x071308`, bits 7:4 | `MgrasGatherInfo` 0xcec (load at 0xf54) |
| Board version words | top byte of the words at `0x072408` and `0x072488` | `MgrasGatherInfo` (loads at 0xe54 and 0xe04) |
| Two more option bytes | bytes at `0x071708` (bits 6:4, 2:0, 7) and, after XMAP index `4` is selected on `0x071c88`, the word at `0x071d00` (bits 2:0) | `MgrasGatherInfo` |
| XMAP index `8` | polled for non-zero before the mode word is written | `MgrasSetDisplayMode` in `mgras_retrace.o` 0x1468 |

`MgrasVerifyVC3SRAM` compares every halfword it reads with the buffer it just wrote, all 16 bits,
for the line table, the frame table, the cursor block and the display-ID tables alike, and on a
mismatch only logs the entry and reads it again after a 1 ms delay. So the SRAM returns what was
written, bit for bit (software expectation), and nothing in the SRAM is a write-only latch.

The kernel's bring-up never reads anything first. `MgrasStart` runs `MgrasInitRasterBackend`
(reset values, clock, tables, XMAP, RSS) unconditionally and keeps its own shadow of register `0x1e`
in the board record. No code in `mgras.a` saves or restores video timing state on a crash or a
context switch; the context switch saves HQ words only (`MgrasCtxsw`, `mgras.o`).

### Write-only as far as the kernel shows (software expectation as absence)

The scan matched load immediates and the addresses it could resolve; the monitor-ID read above is found by
the immediate match. About 5,000 loads per platform have bases it could not resolve, so these absences are
strong but not exhaustive.

- **DAC and its clock PLL** (registers `0x0c`, `0x0f`, `0x09`, the gamma ramp, the pixel mask).
  No load from the DAC window `0x071800` to `0x071bff` exists in any object of either platform.
  Whether the board's wiring lets the part be read is unknown.
- **The seven-byte clock program** shifted out to `0x070400`. No load with a resolvable address in that window; one `lhu a0,1024(a5)` in
  `mgras_mco_config_473_gamma` (0x16f4) has an argument-derived base and is not resolved.
- **VC3 registers 0 to 7, `0x1d` and `0x1e`**. Only stores. Whether they return their value
  through the `0x072008` / `0x0720b0` pair is unknown: no shipped code tries.
- **XMAP timing words** (indices `0`, `4`, `0x0c`, `0x10`, `0x14`, `0x18`, `0x20` and the word at
  `0x071d00`). Index 4 is read once, before any timing write, for its low three bits; index 8 is a
  readiness poll, not a compare. No code reads a timing word back to check it.
- **RSS (RE4) draw-buffer size and pointer words** written through `0x120400`. The command window
  is write-only in the kernel.

### What this means for a driver

1. After the PROM (below) the tables the PROM loaded are readable. A driver can read VC3 SRAM from
   `0x380` (frame table, up to the first pair with repeat count 0) and from 0 (line sequences the
   frame table names), decode them with the rules in section 2, and obtain line length, line
   count, porches and sync widths of the mode the board is actually showing. This needs the data
   port to behave as the verify loop assumes; it is the only readback path with proven kernel use.
2. The pixel clock cannot be read. Neither the PLL bytes nor the clock program are readable by any
   shipped code. The clock must come from the fallback in section 2.
3. The VC3 and XMAP register values and the draw-buffer words must be recomputed, or taken from
   the default values for the one mode. Section 2 lists what is formula and what is constant.
4. The monitor ID read tells the driver which record the kernel would pick, but only IDs `1`, `9`
   and `0x0b` pick anything other than record 0 (section 3).

### What the PROMs do

- **IO6 PROM 6.156 (Origin).** It contains the same graphics library as the kernel object:
  - the board-information routine (reads at `0x072488`, `0x072408`, `0x071308`, `0x071708`, `0x071d00`,
    at `0xc000000011c1d270`, `0xc000000011c1d29c`, `0xc000000011c1d344`);
  - the monitor-ID lookup (loop over the pair table at `0xc000000011c3d810`, two raster-engine
    selection by the count byte at `0xc000000011c3d83c`, then the record, screen-size, DCB-control
    and XMAP routines it calls);
  - the timing sequence with the same writes: XMAP index `0x20` and `0x0c` cleared, `0x072408` =
    `0xc8000000` then `0xe8000000`, `0x072038` = `0x1f000100`, the SRAM load and verify
    (`0xc000000011c1be28` onwards), and the XMAP word `0x071d00` formula
    (`0xc000000011c1d0b0` to `0xc000000011c1d0ec`);
  - the DCB control stores of `MgrasInitDCBctrl` at `0xc000000011c1d0f0`, with every value of the
    kernel's routine except the device 15 word.
  The line sequences and the frame table of 1RSS record 0 are present byte for byte as in
  `mgras_timing.o` (payload offsets `0xab5e0` for the line sequences and `0xab890` for the frame table). `mgras_install` (`0xc000000011c3d92c`) calls the
  init routine at `0xc000000011c3d738` for a board not yet initialised (call at `0xc000000011c3dad0`).
  So on an Origin the board comes out of the PROM timed by record 0 when the monitor ID is not 1, 9
  or `0x0b` and there is one raster engine. **Software expectation** for presence and equality of code and
  data; **software expectation** that the path runs as the kernel's does. The IO6 PROM's
  `console=d` test (in the existing [PROM hand-off](../../devices/mgras/prom-handoff.md)) skips
  `mgras_install` entirely, so with a serial console the board is not programmed at all.
- **Octane PROM 4.17.** The image holds the same table bytes (line sequences at `0xc9f68`, frame table at `0xca218`), 27 stores of the
  VC3 index word `0x072038` and the same halfword SRAM accesses. Whether its power-on diagnostics
  program a board with `console=d` was not traced (source-based statement in the PROM hand-off
  page stands; **software expectation**).
- The PROM version of `MgrasInitDCBctrl` omits the device 15 store (`0x061078`). Its VC3 setup
  ends with register `0x1d` = `0x0003` (cursor function and display on, `0xc000000011c1be08`) where the
  kernel's `MgrasInitVC3` writes `0xfffc`; both store `3` to `0x070d88`. A driver that wants no
  cursor after the PROM must clear register `0x1d` itself.

## 2. Deriving 1280 x 1024 at 60 Hz without the tables

### The parameters of 1RSS record 0

Decoded from the record's frame and line tables in `mgras_timing.o` with `tools/vc3-timing-derive.py`
(`--self-test` checks the numbers below) and, independently, read from the shipped
`1280x1024_60.sdb` format file, whose `FormatInfo` fields give the same porches.

| Quantity | Value | Grade |
|---|---|---|
| Pixels per line, active / front porch / sync / back porch | 1680 = 1280 + 40 + 120 + 240 | software expectation (tables; file fields agree) |
| Lines per frame, active / front porch / sync / back porch | 1065 = 1024 + 3 + 3 + 35 | software expectation (tables; file fields agree) |
| VC3 clocks per line, per frame | 840, 894,600 (the VC3 clock is half the pixel clock) | software expectation |
| Nominal pixel clock | 107.352 MHz = 60 x 1680 x 1065 (the file's requested frequency) | software expectation (file field) |
| Clock the PLL program actually gives | 107.25 MHz, so 59.943 Hz and 63.84 kHz line rate | inferred (needs a 33 MHz reference, which no binary names) |
| Record's clock byte | 107 (MHz, truncated) | software expectation |
| Sync polarity at the VC3 outputs | both sync outputs and the composite sync are low during the pulse (names end in `_N`, and the composite sync is declared active low in the format rules); `MON_HSYNC_N` keeps pulsing through the vertical sync lines | software expectation for the table levels; the polarity at the connector is **unknown** |
| Monitor-side line phase | the sync edge falls 23 VC3 clocks after the start of the line in this built-in record and 24 in the shipped file (27 on two raster engines); the pixel-side blank window sits that many clocks ahead of the monitor-side timeline | software expectation as table facts |

Default PLL program for record 0: `R = 2`, `V = 4`, control `0x91` (S = 2, PSEL = 1, enable). With the
data sheet formula `FVCO = PLLREF * (4 * (V + 2) + S) / (R + 2)` and `FOUT = FVCO / 2^PSEL` that is
`33 * 26 / 4 / 2 = 107.25` MHz for PLLREF = 33 MHz (formula **established**, data sheet page 18;
33 MHz **inferred**, see [display timing](display-timing.md#clocks)). The seven-byte program that the
kernel shifts to `0x070400` for a 107 MHz clock is the table's 133 MHz entry (existing
[bring-up page](default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets)). **Software expectation** from the
6.5.7 IRIX library: it is the serial configuration of the ICS1562 pixel-clock doubler chip on the HQ4 board, chosen by the pixel
clock range; nothing reads it back.

**Frame period from the guest-written tables** (q: can the true retrace period be decoded?). Yes, to the accuracy of the
reference clock: the line and frame tables give 1065 lines and 894,600 VC3 clocks per frame, each VC3 clock is two pixels
(the table's own `VideoClockRatio` 0.5), so a frame is 1,789,200 pixel clocks; at 107.25 MHz that is 16.683 ms, 59.94 Hz. The
PLL bytes the guest writes fix the clock only with the reference frequency, which is the inferred 33 MHz
([display timing](display-timing.md#clocks)). The IRIX library's own copy of the record carries the rounded figures 107 MHz and
60 Hz, which is why software that compares against the record sees 60, not 59.94.

### Cross-check against 1280 x 1024 at 60 Hz in public sources

Linux `modedb.c`, `vesa_modes[20]` (software expectation, public source; VESA's own text was not in the
Library, so the DMT column is Linux's transcription): pixel clock 108.000 MHz (9259 ps),
1280 + 48 + 112 + 248 = 1688 pixels, 1024 + 1 + 3 + 38 = 1066 lines, positive sync on both.

| | SGI record 0 | VESA (Linux table) | Difference |
|---|---|---|---|
| Pixel clock | 107.352 nominal, 107.25 achieved | 108.000 | -0.6 % |
| Total pixels x lines | 1680 x 1065 | 1688 x 1066 | -8 pixels, -1 line |
| Horizontal front porch / sync / back porch | 40 / 120 / 240 | 48 / 112 / 248 | +8 sync, -8 each porch |
| Vertical front porch / sync / back porch | 3 / 3 / 35 | 1 / 3 / 38 | +2 front, -3 back |
| Line rate | 63.84 kHz | 63.98 kHz | -0.2 % |
| Frame rate | 59.94 Hz (60.00 nominal) | 60.02 Hz | within 0.1 % |
| Sync polarity | low at the VC3 pins, connector unknown | positive | unresolved |

So the SGI mode is its own timing, not DMT: the active area, sync widths in lines and the line and frame
rates agree to well under 1 %, and the porch placement and the polarity do not. A multisync monitor will
lock to either; the polarity is the open item. Every difference above is measured on the tables, not
assumed from the name of the mode.

### Encoding rules

Both tables are 16-bit words in VC3 SRAM, written one halfword at a time through the data port. The
words below are numbered as bit positions of the halfword.

**Frame table** (SRAM address `0x380`). A list of pairs `(line sequence address, repeat count)`, the address
in halfwords from SRAM address 0. A pair with count 0 ends the table. Record 0 uses 18 pairs and a frame of 1065 lines is the sum of the counts. Register 0 of the VC3
holds `0x0380`, the address of this table. The count word loaded into SRAM is the table length including
the terminating pair (38 halfwords here).

**Line sequence** (anywhere from SRAM address 0; record 0 packs 18 of them back to back in 342
halfwords). A list of entries followed by one halfword equal to the sequence's own start address (true
for all 18 sequences of record 0; whether the VC3 reads it is unknown). An entry is one or two halfwords:

| Halfword | Bits | Meaning |
|---|---|---|
| first | 15 | end of line: set on the last entry |
| first | 14:8 | duration of this entry in VC3 clocks, 1 to 127 |
| first | 7 | 1: one-halfword entry; 0: a second halfword follows |
| first | 6:0 | group A levels, from bit 0: `VIS_LN_VC_N`, `HPOS_VC_N`, `DAC_CSYNC`, `UPDATE_EN_N`, `TRQ_N`, `VBLANK_PP_N`, `HBLANK_PP_N` |
| second | 15 | end of line, set together with the first halfword's |
| second | 14:8 | group B levels, from bit 8: `LDTOPSCAN_N`, `DAC_TRISYNC_N`, `MON_HSYNC_N`, `MON_VSYNC_N`, `ODDFIELD_VC_N`, `EOF_VC_N`, `VPOS_VC_N` |
| second | 7 | set in every entry of record 0 and of the files compared; meaning unknown |
| second | 6:0 | group C levels, from bit 0: `VINT_N`, `VSTAT_N`, `LEFT_LKOUT_N`, `VID_HDRIVE_N`, `VID_VDRIVE_N`, `FRAME_LOCK_N`, `MCO_VSYNC_N` |

Each entry sets the levels it carries at its own start and holds them for its duration. A one-halfword
entry changes group A only; B and C keep their last level, across lines too. The last entry of every
line in record 0 is a two-halfword entry. Durations of a line add to the line length (840).
Software expectation as a decode that reproduces the file fields below; the signal names are the format
compiler's (shipped rules file), the bit positions are from [display timing](display-timing.md#signals-the-line-table-drives).

**What was checked.** The decode was replayed for every one-field, non-interlaced file of the 6.5-base and
6.5.30 `vof` trees, both raster-engine counts (39 file instances; the two trees share most of the formats): sync width, back porch, front porch and active
width in pixels, and sync, back porch, active lines and front porch in lines, from `MON_HSYNC_N`,
`HBLANK_PP_N`, `MON_VSYNC_N` and `VBLANK_PP_N`, equal the file's `FormatInfo` fields in 39 of 39, horizontally and vertically. The built-in records 0 and 1 of the 1RSS set decode to 40 / 120 / 240 and 30 / 140 / 230 pixels,
the second matching the 72 Hz file.

### A generator, from formulas (T = pixels per line / 2)

Let `Ha, Hf, Hs, Hb` be active width, front porch, sync and back porch in pixels, and `Va, Vf, Vs, Vb` the
same in lines, with the sync edge placed at clock `L` (24 for one raster engine, 27 for two). With `h = x / 2`:

- Line `n` of the frame starts at clock 0; the frame starts with the first sync line (`n = 0`).
- `MON_HSYNC_N` low on `[L, L + hHs)` of every line.
- `MON_VSYNC_N` low from clock `L` of line 0 to clock `L` of line `Vs`.
- `HBLANK_PP_N` high on `[hHs + hHb, hHs + hHb + hHa)`, so back porch = start - sync width and front porch
  = `T` - end. `VBLANK_PP_N` high on lines `Vs + Vb` up to `Vs + Vb + Va - 1`.
- `DAC_CSYNC` low on `[L - 18, L - 18 + hHs)` of every line; during the vertical sync it stays low from
  line 0 to clock `T - hHf + 6` of line `Vs - 1`. (Shipped files, one raster engine; the 6 and 18 are the
  files' values, inferred as a fixed pipeline offset.)
- `VIS_LN_VC_N` low from 1 clock before to 1 clock before the end of the `HBLANK_PP_N` high window on
  active lines.
- `EOF_VC_N` low during line 0 only. `VSTAT_N` high from the first active line to the last, low otherwise. `VINT_N` low for the
  last 16 clocks (0.3 microseconds at this clock) of the last active line, high elsewhere.

Not reduced to a rule here (**unknown**, and this is the part a generator cannot yet do): `TRQ_N` and
`UPDATE_EN_N` strobes, `VID_HDRIVE_N`, `VID_VDRIVE_N`, `HPOS_VC_N`, `VPOS_VC_N`, `LDTOPSCAN_N`,
`MCO_VSYNC_N`, `FRAME_LOCK_N`. Their transitions move with the format and with the compile (the
`UPDATE_EN_N` window is 125 clocks in record 0 and 150 in the shipped file; the number of `TRQ_N` pulses
per active line is 3 for 1280 pixels and 6 for 1024, and the shipped format source supplies them as data,
not by rule). Whether the board needs them to display is not established. This is why section 1's
readback matters: after the PROM has loaded record 0, reading the tables back gives these strobes without
a rule.

### The other registers a restore writes

All from [default video bring-up](default-video-bringup.md); what is formula and what is constant:

- VC3 register 0 = `0x0380`; register 6 = `(Ha << 5) & 0xffff` (`0xa000`); registers 4 and 5 = `0x0500`
  and `0x093e`, the main and overlay display-ID frame table bases for a format of up to 1024 lines
  (the table room is `0x43e` words each); register `0x1f` = `0x0100` for a pixel clock of 85 MHz or more,
  `0x0300` below; register `0x1e` = `0x1e` then the enable write `0x1e001e00`. Software expectation stores;
  the formula for register 6 is inferred from two widths.
- DAC: the PLL bytes above, then the bring-up page's init list (constants).
- XMAP: eight record words and the `0x071d00` word `0x8073f | ((raster engines - 1) & 3) << 20`. The shipped
  format file names the record words (display-buffer pointer, skip, top scan, four control words, reference
  control); the values for 1280 x 1024 are constants of the default record. Whether they are formulas of
  the width is **unknown** (the records for other formats differ).
- RSS: the two draw-buffer words of section 3 (formula).

## 3. Open items from the bring-up page

### What the two 64-bit stores of `MgrasSetRSSTiming` program

Both go to `0x120400` (the raster command window) with the video timing turned off around them
(`MgrasSetRSSTiming`, IP27 0x2254; the IP30 routine has the same instructions, shifted). Each is a command word in the high half
and a 32-bit payload in the low half.

- **First store: the draw-buffer size word**, command word `0x00196e04` (the repository's `DRB_SIZE_COMMAND_WORD`).
  Payload fields, from the code at 0x22e8 to 0x2380 and the mask `~0x400`:

  | Bits | Value |
  |---|---|
  | 1:0 | `ceil(width / 768)`, modulo 4 |
  | 5:2 | `ceil(width / 192)`, modulo 16 |
  | 6 | 1 when the board has two raster engines |
  | 9:8 | 3 with one raster engine, 2 with two |
  | 10 | cleared |
  | 31:11 | not set by the routine: the word is loaded from an uninitialised stack slot (`lw` from `0(sp)` before any store to it) and these bits are whatever it held |

  For 1280 pixels and one engine the payload is `0x31e`, for two engines `0x25e`. **Software expectation** for
  the instruction sequence; the formula was then checked against the `DRBsize` field of every shipped
  format file that has one (56 of 56 over the two trees, widths 616, 640, 768, 1024, 1280, 1600 and 1920, one and two engines;
  none differs). Those files hold zero in bits 31:11, so zero is the intended value. What a "size" word
  means (the 192-pixel and 768-pixel steps look like tile counts of the framebuffer's page layout) is
  **inferred**; no register manual exists.
- **Second store: the draw-buffer pointer word**, command word `0x00196d04` (`DRB_POINTERS_COMMAND_WORD`),
  payload = the record's word at +0x6c (`0x240` for record 0), the main buffer's page. The overlay (+0x68)
  and auxiliary (+0x64) words are not written here. **Software expectation**. The shipped file's
  `DRBpointers_main` for the same format is `0x90240`, which has extra high bits the record does not
  carry; what sets them on the way to the board is **unknown**.

The video timing is off during both writes because they reconfigure how the raster side addresses the
framebuffer for the new line length; that reason is **inferred** from the order of the writes only.

### How a driver counts raster engines

The count is the info byte at +44 of the board information record, selected by `MgrasGatherInfo` (0xcec, stores at 0xe98 and later) from
two read-only bytes, the top byte of the words at `0x072488` (call it S) and `0x072408` (F):

- If S bits 6:5 (the product field) are 1 (Solid Impact): one engine.
- If the product field is 0: two engines, unless F bits 6:4 equal 7 or 3, which gives one.
- Otherwise (field 2 or 3): the count is S bits 1:0, unless a boot-time option string overrides that
  byte, and a second option (a single digit) can then override the count directly (a count of 0 or 1 also
  clears a flag at +51). For a count of 2 the code compares two presence masks built from F bits 1:0 and
  3:2 and logs a message when they disagree.
- The result selects `mgras_timing_tables_2RSS` when it is 2 and `1RSS` otherwise, and feeds the
  draw-buffer size word, the XMAP word `0x071d00` and `MgrasStart`'s revision read (which is skipped when it
  is 0).

**Software expectation** for the logic at the named addresses (IP27 and IP30 identical). Which product value is which
board, and what S bits 4:2 and F bits 1:0 and 3:2 mean physically, stays as `BDVERS2` in
`devices/mgras/registers.toml` has it (inferred). The same logic is present in the IO6 PROM at
`0xc000000011c1d270` and later.

### Size of the cursor zero block

`MgrasClearCursor` (0x8c20) zeroes a 256-byte stack buffer and loads **128 halfwords** (256 bytes) at VC3
SRAM address `0x400`, then stores register 1 = `0x0400`, register 2 = `0x0280` and register 3 = `0x0200`
(position 640, 512). **Software expectation**; it is the 32 by 32 two-bit glyph of
[the cursor page](../../devices/vc3/cursor-and-did.md).

### What a board with no monitor reads at `0x071308`

**Software expectation: `0xf`** (all four sense bits high). The 6.5.7 IRIX PROM library's default-timing table gives
type 15 the comment "default 1280x1024 at 60 Hz (or none)", and the diagnostic's board report prints a no-monitor-installed
message for the same value; neither is a measurement of the pins, so a pull-up on the four sense lines is **inferred**.
The library also skips adding a monitor component for type `0xf`, and picks the table entry by a loop that keeps the last match
for the monitor type, so only IDs 1, 9 and 11 leave the 60 Hz record. The effect: the lookup only departs from record 0 for the values 1, 9 and 0x0b (record 1,
72 Hz); the 4-bit field cannot reach 0x82 or 0x83. So a board that reads any other value, including
all-ones or all-zeros, is timed 1280 x 1024 at 60 Hz. Decode: `0x1308` is device 4 (the first colormap
chip) register select 6, one byte, by the display-bus address decode.

### Roles of the six stores

Offsets from the board base; the display-bus decode is `device = bits 14:10`, `register select = bits 9:7`
of the offset within `0x070000`.

| Store | Value | What is software expectation | Role |
|---|---|---|---|
| `0x061008` | `0x1088` | the control word for display-bus device 1 (slot = (offset - `0x061000`) / 8). The kernel's clock-program routine stores its seven bytes to `0x070400`, which is device 1's window | the control word of the pixel-clock doubler's serial port: **software expectation**, the 6.5.7 library stores it as the doubler's control word and its comment sends the serial bits to display-bus device 1 with the asynchronous, no-acknowledge protocol |
| `0x061078` | `0x14a58` | the control word for device 15. `mgras_i2c.o` loads `0x073c08` and `0x073c88`, device 15's window | the I2C master's control word; **inferred**. Its value has bits above bit 15 that no other word has; their meaning is unknown. The PROM does not store it |
| `0x011088` | `0x068f` | written once in the same routine as the control words; never loaded in any object | `ksync_ctl`, **software expectation** by value and place: the 6.5.7 library stores decimal 1679 (`0x068f`) to a register it calls `ksync_ctl` in the same routine, with a comment calling it a temporary hack to test ksync. What kernel sync does is **unknown: would be settled by the register's definition or by a board read after changing it**. No object reads it back |
| `0x060008` | `2` | written once there; never loaded. The Indigo2 object stores `6`, `2`, `140` at `0x050108`, `0x05010c`, `0x050110` instead; the middle value equals this one | the board-bus FIFO low-water level (`bfifo_lw`): **software expectation** by value and place, the library stores its low-water constant (2) there right after the control words. The Indigo2 object's middle value `2` is the same level; the high-water and delay stores (6 and 140 in the Indigo2 object) are absent on this board |
| `0x071988` | bytes `3`, `2`, `3` | device 6 (the DAC), register select 3, one byte; first access of `MgrasInitDac` (0x262c), before any address register write; in both builds | the DAC's mode register (register select 3): **software expectation**, the library writes its mode init value, then the same value with the reset bit cleared, then the init value again: a reset pulse, with the middle value `2` against `3` showing bit 0 as the reset bit |
| `0x070d88` | `3` | device 3 (colormap broadcast), register select 3, one byte; stored once in `MgrasInitVC3`, and by the IP30 `MgrasBlankScreen` as `3` (unblank) or `1` (blank); the IO6 PROM stores `3` next to its cursor-on write | **inferred**: bit 1 enables the colormap output stage (set when the screen is on, clear when blanked on IP30). Bit 0's role is unknown |

## What remains unknown

1. Whether VC3 registers other than `0x0b` and `0x1f` read back, and whether the SRAM read pointer advances
   by itself (the verify loop assumes it).
2. The polarity of the sync outputs at the connector, and the reference clock behind the 107.25 MHz figure.
3. The `TRQ_N` and related strobes' rules, and whether the board needs them for a picture.
4. Whether skipping the seven-byte pixel-clock doubler program matters after the PROM has run (what the program is
   is software expectation: [display timing](display-timing.md#write-sequence)).
5. The electrical level of the monitor sense pins with no monitor: `0xf` is the software expectation only.
6. Whether the Octane PROM programs the board when `console=d`.
7. The meaning of the extra high bits of the shipped files' `DRBpointers_main`, and of bits above 15 in the
   device 15 control word.
