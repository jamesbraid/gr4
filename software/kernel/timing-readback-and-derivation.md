# IMPACT video timing: what can be read back, and how to derive it

Written for a driver that must put an Origin 2000 or Octane IMPACT board back to 1280 x 1024 at 60 Hz
after a crash, without carrying SGI's timing tables. The approach: read whatever the board lets a
driver read at attach time, and generate the rest from rules and published numbers. The write
sequence this page leans on is [default video bring-up](default-video-bringup.md); the table formats
and clock arithmetic are in [display timing](display-timing.md).

## Sources and grades

- `mgras_init.o`, `mgras_retrace.o`, `mgras_tex.o`, `mgras.o`, `mgras_i2c.o` and `mgras_timing.o`
  from the 6.5.30 `IP27boot/mgras.a` and `IP30boot/mgras.a`, disassembled with the mips64 `objdump`.
  Addresses are text offsets in `mgras_init.o` (IP27 first) unless another object is named. Every
  load from the board window was listed for both platforms; the sets are identical.
- The IO6 PROM 6.156 (`io6prom.bin`, SHA-256 `bf341a71821541233cb96459f6b99f6f4ecd2cf90f7e9321d918686ee6c25047`,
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
- IRIX source: none read for this page. Exposure by device is listed at the end of the report that
  accompanied it, not here.

Grades: **established** is an instruction or constant at a named object and address, or a document
page; **software expectation** is what the shipped code assumes the hardware does; **inferred**
follows by stated reasoning; **unknown** is not derived. Nothing here was observed on a board.

## 1. What a driver can read back

### Read paths that exist in the kernel (established)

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

### Write-only as far as the kernel shows (established as absence)

The check was run so a hit is possible: the same listing finds the SRAM, VC3-register, monitor-ID
and XMAP reads above.

- **DAC and its clock PLL** (registers `0x0c`, `0x0f`, `0x09`, the gamma ramp, the pixel mask).
  No load from the DAC window `0x071800` to `0x071bff` exists in any object of either platform.
  Whether the board's wiring lets the part be read is unknown.
- **The seven-byte clock program** shifted out to `0x070400`. No load from that window.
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
  `mgras_timing.o` (file offsets `0xab5e0` and later). `mgras_install` (`0xc000000011c3d92c`) calls the
  init routine at `0xc000000011c3d738` for a board not yet initialised (call at `0xc000000011c3dad0`).
  So on an Origin the board comes out of the PROM timed by record 0 when the monitor ID is not 1, 9
  or `0x0b` and there is one raster engine. **Established** for presence and equality of code and
  data; **software expectation** that the path runs as the kernel's does. The IO6 PROM's
  `console=d` test (in the existing [PROM hand-off](../../devices/mgras/prom-handoff.md)) skips
  `mgras_install` entirely, so with a serial console the board is not programmed at all.
- **Octane PROM 4.17.** The image holds the same table bytes (offset `0xc9f68`), 27 stores of the
  VC3 index word `0x072038` and the same halfword SRAM accesses. Whether its power-on diagnostics
  program a board with `console=d` was not traced (source-based statement in the PROM hand-off
  page stands; **software expectation**).
- The PROM version of `MgrasInitDCBctrl` omits the device 15 store (`0x061078`). Its VC3 setup
  ends with register `0x1d` = `0x0003` (cursor function and display on, `0xc000000011c1be08`) where the
  kernel's `MgrasInitVC3` writes `0xfffc`; both store `3` to `0x070d88`. A driver that wants no
  cursor after the PROM must clear register `0x1d` itself.
