# What the PROM leaves in an IMPACT board

What the Origin's I/O PROM and the Octane's PROM do to an IMPACT board before the operating system starts, what state
the text console leaves, and what changes with `console=d`. This is the state a boot-display backend can rely on, and
the list of registers a driver such as OpenBSD's rewrites after the firmware. The register names are in
[registers.toml](registers.toml) and the numeric-FIFO write form in
[2d-transactions.md](../re4/2d-transactions.md).

## Sources and grades

- IRIX 6.5.7 source tree, PROM graphics library: the MGRAS init, text-port and timing modules; the textport
  selection in the generic graphics module and the host textport module; the Origin install path (the Origin graphics
  I/O module); the Octane power-on diagnostics' graphics module and the caller that runs it (`pon_morediags`). These are the
  6.5.7-era sources of both PROMs' graphics code (the Origin `IO6prom` and the Octane `IP30prom` link the same library;
  the IP27 branch of `mgras_install` is marked "IP27 PROM ONLY" in the file).
- The shipped 6.5.30 PROMs: the IO6 PROM 6.156 (`io6prom.img`, decompressed payload `io6prom.bin`, SHA-256
  `bf341a71821541233cb96459f6b99f6f4ecd2cf90f7e9321d918686ee6c25047`) and the Octane PROM 4.17 (`IP30prom.bin`, SHA-256
  `ee4722ca6f9b821ffadf156346c4d69bf5be71fc4b911cee75e36a1f51a49972`). What was checked in them is string presence in
  both and, in the IO6 image, the `console=d` test (below). The source predates both images, so every other behavioural claim
  here is a statement about the source, and carries that limit.
- The 6.5.30 IP27 and IP30 kernel objects `mgras_init.o` (`MgrasInitXMAP`, `MgrasInitHQ`), read as disassembly, for the
  main-mode constant and the host-interface thresholds.

Grades follow the legend in [AGENTS.md](../../AGENTS.md#7-published-documents). "Established" here means the source
or object says the code does it. Nothing was read from a board.

## What the code does, in order

`mgrasInitBoard` is the whole bring-up. It is reached the same way on both PROMs (through `MgrasProbeAll` on the Octane,
`mgras_install` on the Origin).

1. Reset. Origin: the crossbow link to the widget is reset, held for 1 ms, and the link control and the widget's own
   control word are restored; the hub's input-pipe register for that widget is set to fire-and-forget with the crossbow
   credit count. Octane: the same link reset on the crossbow port. Then the DCB device-control words are written and the
   raster-engine and pixel-processor reset bit is released through the board-control register. Established.
2. Host interface initialisation with **zero geometry engines**: the HQ config word is written with the engine count forced to
   0, then the FIFO thresholds and delays, the formatter mode, the flag registers, all interrupt enables cleared. Established.
   The library says in a comment that geometry-engine microcode cannot be loaded this early.
3. Raster back end: DAC reset and set to 24-bit true colour with a 256-entry gamma ramp; raster-engine and pixel-processor
   synchronisation and RDRAM sync; screen blanked; the video timing table loaded; VC3 display-ID tables initialised and
   the cursor cleared and, in the standalone build, a cursor glyph loaded and the cursor enabled; XMAP configured; raster-state registers initialised; the colour map loaded with an identity ramp over
   all 8,192 entries; screen unblanked. Established.
4. Raster state (the "RSS" init): colour masks all ones (`ColorMaskLSBsA/B = 0xffffffff`, MSBs 0), transfer masks all ones,
   screen masks and scissors to the full screen, `xywin` 0, `winmode` 0, `pp1winmode` 0, Z, stencil, blend, alpha and
   texture modes to defaults, then the whole screen cleared to black with a PP1 fill mode of `0x00004203` (pixel type
   RGBA8888, from [PP1.h](../pp1/PP1.h)), and left at fill mode `0x00005000` / PP1 fill mode `0x0c004203`. Established.
5. Textport (only when a text console is used, below): screen masks to the screen size, `pp1winmode` 0, PP1 fill mode for 8-bit
   colour index, **XMAP window ID 0 set to 8-bit colour index (main mode 0)**, display enabled in the DIB control word,
   then glyphs drawn with `CHAR_H`/`CHAR_L` stores and
   rectangles drawn with `BLOCK_XYSTARTI`/`BLOCK_XYENDI` and `IR`. The palette is the 8-bit colour map. Established.

## Does the board need a context-switch handshake before it takes the PROM's commands?

Searched as: HQ4 gate, command words ignored until the first context switch, PROM text console black.

No. The PROM never performs a context switch, and nothing in its graphics library asks the board to. Evidence, all from
the PROM graphics library (IRIX 6.5.7 source): the text port draws by plain stores of raster-engine registers
(`CHAR_H`, `CHAR_L`, `BLOCK_XYSTARTI`, `BLOCK_XYENDI`, fill mode, `IR`), each batch preceded by a wait for command-FIFO
room; the host interface is initialised for zero geometry engines; and the library contains no code that loads a
program, selects a context or writes the program start register that the kernel's context switch uses
([context-switch transaction](../../software/kernel/hq4-host-interface.md#context-switch-transaction)). The shipped
boards therefore take raster-register writes from the stalled, program-less host interface with no handshake first
(established for what the PROM does; inferred for the board, as no capture is held). A gate that discards command
words until an IRIX-style first switch is a property of an emulator's input parser, not of the hardware as far as any
shipped software shows. An emulator that drops the PROM's words until a switch reproduces a black PROM console;
XMAP, DAC and VC3 set-up are written by the PROM library as listed below, and no source ties the black console to them.

Unknown: the exact fill-mode words and execute values the PROM uses for backdrop fills and glyphs. The library names
them with constants (`TP_RE4_CIBLOCK`, `TP_RE4_CICHAR`, `TP_RE4_CIMODE_INIT` and the block and point execute words)
whose definitions are not in the source tree held; they would be settled by the PROM image's own command stream or
the library's header.

## State left in the board

| Item | Left by the PROM | Grade |
| --- | --- | --- |
| HQ and GE microcode | none loaded. The PROM library compiles its download routines out of the standalone build (`#ifndef _STANDALONE`) and calls the host-interface init with 0 geometry engines. On the Octane build the firmware reads the geometry engine revision from the board's serial record instead of from microcode; the Origin build leaves it unset | established (source) |
| Video timing | the default table for the monitor ID read at probe: 1280 x 1024 at 60 Hz for most IDs and unknown (ID `0xf`, the no-monitor value, is an explicit row of the table, commented "default or none", and gets the 60 Hz table, so an Origin or Octane board with `0xf` is programmed with record 0), 1280 x 1024 at 72 Hz for the 19-inch and 21-inch multiscan IDs 1, 9 and 11, 1024 x 768 only for presenter ID 130 (ID 131 gets a 1280 x 1024 presenter table, also 107 MHz and DIB `0x1c0c8240`). Pixel clock 107 MHz for the 60 Hz table. The standalone build compiles the two-engine tables out and points the two-engine array at the one-engine tables, so a two-engine board is also timed from them | established (source) |
| Scanout pointers | DIB pointers `0x1c0c8240` in the 1280 x 1024 tables (60 Hz, 72 Hz and the presenter table): main buffer page `0x240`, second page `0x320`, overlay page `0x1c0`. The raster side's `DRBpointers` is written with the table's main word, `0x240` (the table's overlay `0x1c0` and aux 0 words are recorded, not written there). The 1024 x 768 presenter table uses DIB `0x280002e0` instead | established (source) |
| Pixel format of the displayed window | window ID 0: 8-bit colour index into colour-map block 0 (main mode 0). All other window IDs: the format the library names "12-bit RGB"; the kernel build of the same routine writes 8 into every main-mode word, so the constant is 8 (observed in the 6.5.30 IP27 `mgras_init.o`) | established (source; object for the value) |
| Colour map | all 8,192 entries hold an identity ramp (entry value = index modulo 256 in each channel), then the text colours are written at the low entries when the console starts | established (source) |
| DAC | 24-bit RGB true colour, 4:1 mux, a 256-entry ramp in the gamma table (10-bit value = index x 4 + 2) | established (source) |
| Cursor | enabled by the VC3 init of the standalone build, which loads a glyph and sets the function and display bits | established (source) |
| Raster registers | those of the RSS init above | established (source) |
| Screen contents | cleared to black; with a graphics console, the text background | established (source) |
| DMA and page-list state | untouched. The DMA register init (`MgrasInitDMA`) is compiled into the kernel build only, so the three mode words at `0x040918` to `0x040928` and the pool registers are never written by the PROM | established (source) |
| Video | on, if a graphics console is open; see below for the Octane without one. Board init ends by unblanking through the DAC pixel mask (`0xff`); the textport's blank and unblank act on the display-enable bit of DIB control 0 instead | inferred |

The default 1280 x 1024 board of an Origin 2000 or an Octane therefore comes out of the PROM with window ID 0 in 8-bit
colour index mode. A driver that wants 24-bit RGB (OpenBSD, an NT HAL) must switch window ID 0 itself.

## What a 24-bit-RGB driver rewrites, and whether the PROM state already covers it

OpenBSD's setup (`impact_setup` in `sys/arch/sgi/dev/impact.c`, read from the public tree) against what the PROM leaves:

| OpenBSD write | PROM state | Needed? |
| --- | --- | --- |
| command and data FIFO thresholds (`0x47`/`0x14`/`0x64`, `0x40`/`0x10`/`0`) | the PROM writes the same six registers through the library's host-interface init | equal. The 6.5.30 IP30 kernel object's host-interface init (`MgrasInitHQ`) writes exactly `0x47`, `0x14`, `0x64`, `0x40`, `0x10`, `0`; the PROM runs the same routine with no standalone variant of these stores. Established for the kernel object, inferred for the PROM | no |
| cursor off (VC3 index word `0x1d000100`) | cursor on | yes, if the cursor is to stay off |
| `ColorMaskLSBsA/B = 0xffffff`, `ColorMaskMSBs = 0` | LSBs all ones, MSBs 0 | no (the same planes) |
| `XfrMaskLo/Hi = 0xffffff` | `0xffffffff` | no |
| `DRBpointers = 0xc8240` | `0x240` in bits 9:0 and 0 above (one-engine table); the DIB word carries the same `0x240` and `0x320` | the draw buffer field of OpenBSD's fills selects bits 9:0, which are identical; no |
| `Config = 0xcac` | DestRE all, Y flip bottom-to-top, as in the RSS init; the word's value is not decoded here | unknown |
| `XYWIN = (0, 0x3ff)` | 0 | yes, if the window origin matters; the y word differs |
| XMAP PP1 select 1, index 0, main mode `0x7a4` | PP1 select 0 (all), main mode 0 (8-bit colour index) | yes. Only the main mode word matters for the format change; see [packed-colour.md](packed-colour.md) |

So the minimum a driver must rewrite for 24-bit RGB with the PROM's state is: the XMAP main mode of window ID 0, the
PP1 fill mode and fill mode of each draw (OpenBSD writes both per rectangle), `PackedColor`, and, if it wants no cursor, the
VC3 cursor control. The thresholds, the colour masks and `DRBpointers` are already usable. Inferred: the Octane and Origin PROM
states are the same because the library is shared.

## `console=d`

Answer to "does an Origin with IMPACT behave this way, or is it a model gap?": the Origin PROM does program an IMPACT board on a
**graphics** console and skips it on a serial one. The install routine for board type `0x53` runs only when the console is not a
serial one, and it then picks the pipe by the console-output selection (a `console=g` number selects among boards), resets,
probes and times the board as above. A model that leaves an IMPACT board unprogrammed on `console=d` matches the PROM; one that does so on a graphics
console is a gap (established for the source; the shipped IO6 image was checked for the serial test only).

- **Origin (IO6 PROM).** `kl_graphics_install` returns before it looks for a board when the first character of `console` is `d`
  or `D`. `mgras_install`, and with it `mgrasInitBoard`, runs only from that function, so on a serial console the PROM does
  **not** reset, initialise or load a timing table into the board at all. What state the board is in then (the crossbow link
  and credits the I/O PROM and the node PROM leave for any widget; unconfigured video) is outside this library. An NT
  backend on an Origin must bring the board up from the power-on state, or give up. Established for the source.
  Corroboration: the 6.5.30 `io6prom.bin` holds the strings "Installing Graphics Console... ", "mgras_install: Bad news,
  too many MGRAS Boards!" and "mgras_probe: should not be called before mgras_install" (file offset `0x9ad00` for the first, link address
  `0xc000000011c9ad00`). The console test is in the shipped image: the routine at `0xc000000011c71d44` (the one that prints
  that string) first looks up `console` (string at `0xc000000011c8f578`) and returns when its first byte is `0x64` or `0x44`,
  before printing anything or touching a board. Its install table at `0xc000000011cbad08` maps board type `0x53` to
  `0xc000000011c3d92c` (`mgras_install`) and `0x51` to the InfiniteReality install, and the same source's graph setup gives
  graphics components no install routine of their own, so no other path installs the board (source reading; the image's
  graph setup was not traced). Read from a linear disassembly of `io6prom.bin` (SHA-256 above), not decompiled.
- **Octane (IP30 PROM).** The power-on diagnostics call `pon_graphics` without looking at `console`; a comment in its caller
  (`pon_morediags`) notes that with a serial console the "running diagnostics" message is printed first because graphics
  takes long. `pon_graphics` probes every board, runs `mgrasInitBoard` on each, runs the board self-test, and then calls
  `_init_htp`, which initialises the textport on the console board and paints it. `htp_init` ends with the textport state "video off"
  and `htp_gfx_init` blanks the screen after the textport init. So with `console=d` the Octane's board is fully initialised
  as above but **blanked** (the textport's blank function clears the display-enable bit in the DIB control word) and the textport has painted the PROM
  background into memory. A driver unblanks it with the display-enable bit of DIB control 0. Established for the source
  reading; the shipped PROM 4.17 shows the strings ("Solid Impact", "IMPACTSR") and was not traced.
  A power-on failure (`FAIL_BADGRAPHICS`) leaves the board as the failure found it.

## Open questions

- Whether the shipped Octane PROM 4.17 still behaves as the 6.5.7 library does for `console=d`: the IO6 PROM's console test
  is confirmed in the image, but `pon_morediags` and `pon_graphics` were not found in `IP30prom.bin` (its strings are not
  reached by a direct address pair; they are likely reached through the global pointer).
- The decoded meaning of `Config = 0xcac` and of main-mode bit 10.
- What the Origin PROM does to the board before `mgras_install` when `console` is not `d`, in the widget discovery
  (the I/O PROM's classification pass reads the identity words; it writes none that this library shows).
- Whether the PROM-loaded identity colour map is also what makes block 29 of main mode `0x7a4` an identity for RGB windows
  (inferred, [packed-colour.md](packed-colour.md)).
