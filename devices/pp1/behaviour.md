# PP1 behaviour

What a driver or a model of the pixel processor (PP1) needs beyond the register list in [registers.md](registers.md) and the commented layout in [PP1.h](PP1.h): how the chip is reached, how the shipped software brings it and its Rambus memory up, what it checks and which workarounds it carries. The XMAP window router inside each PP1 is on [DAC and XMAP behaviour](../cmap/dac-and-xmap.md).

## Sources and grades

- The IRIX 6.5.7 PROM graphics library (pixel processor and RDRAM synchronisation, current calibration, the raster state start-up) and the standalone diagnostic (RDRAM, RAC and XMAP tests), read as source. Routine names are locators only. The numeric values of the library's named constants (delays, current values, RDRAM vendor fields) are not in the tree, so they are named here and not given.
- The 6.5.22 and 6.5.30 kernel objects through [default video bring-up](../../software/kernel/default-video-bringup.md). The library's own comment says its RDRAM synchronisation differs from the kernel's, so the sequence below is the PROM's and diagnostic's. The Indigo2 kernel's routine was traced afterwards ([cold start](../../software/kernel/indigo2-raster-cold-start.md)) and runs the same steps in the same order.
- The OpenBSD `impact(4)` driver, as already compared in [PROM handoff](../mgras/prom-handoff.md). The X.Org `impact` driver 0.2.0 (user space) for the same registers; Linux has no mainline kernel driver for the board that was found.
- Established is used only for what the source does (a store, load, constant or comment). What that implies for the chip is a software expectation: no manual is held for the PP1 or the Rambus parts' board-specific use, and nothing was measured, so no hardware behaviour here rests on a datasheet or a capture.

## Where the chip sits and how it is reached

A raster engine (RE4) drives two PP1 chips, and each PP1 has three 2 MB RDRAMs on its own nine-bit Rambus channel, so one engine owns six RDRAMs (12 MB) and a two-engine board 24 MB. Pixels interleave across the two PP1 chips by column. Inferred from the Octane report's memory table and the diagnostic's loops over engine, PP1 and RAM; the pixel placement formulas in [PP1.h](PP1.h) are a working hypothesis.

Software reaches it two ways:

- **Raster state registers**, 0x160 to 0x17F, are written through the command FIFO like the raster engine's own registers (one 64-bit store per register) and take effect in the raster pipeline. Shipped software only stores to them: the tag data registers are named for readback in the header, but no read of any of them was found in the library or diagnostic source. The stores are established; that the registers take effect in the raster pipeline and cannot be read directly is a software expectation, and what a read of a tag data register returns is unknown (a read after a draw with tag mode set would settle it). The register table ([registers.md](registers.md)) lists these words as `0xf160` to `0xf17f`; the `0xf000` is a bookkeeping bias the table adds to keep them apart from other headers' numbers, as the raster engine's table adds `0xe000` (commit df667f1). The chip's register number is `0x160` to `0x17f`.
- **Device addresses**, a second space behind the raster engine's device address and data registers. The top bits pick the target: the PP1's RAC control (`0x08000000` within a PP1), each RDRAM's own registers (`0x0`, `0x1000000`, `0x2000000`; the diagnostic accepts `0x3000000` as the broadcast form) and the RDRAM memory (the three RAMs at `(4 + n) << 24`), with the PP1 in bits 31:28 and `0x07000000` as the broadcast to all RAMs. The raster engine's own RAC control sits at `0x40000000` and `0x50000000` for PP1 A and B. Inferred from the diagnostic's address checks and the library's helper names.

The XMAP is reached over the display bus (device 7), not the command FIFO; the PP1 select register there decides which chips it reaches ([selecting a pixel processor](../mgras/two-re.md#selecting-a-pixel-processor)).

## Reset values

No source states a power-on value of any PP1 register. What software knows:

- The diagnostic's RAC control test ends by writing `0x222000a4`, with the comment that this restores the other default values through a reset. It reads as the intended default of the control register. Inferred; it is a value the software writes, not a measured reset.
- The library writes a known raster state at the end of start-up (below). Those are start-up values and not resets.
- The PP1 revision is read through the XMAP ([revision differences](#revision-differences)).

## Bring-up sequence

The PROM library runs, for a board with at least one raster engine, in this order: DAC start-up; synchronise each engine with each of its PP1 chips; synchronise and initialise every RDRAM; blank the screen; set timing; initialise the VC3, the XMAP, the current calibration and the raster state; load the colour map; unblank. The order is also in [default video bring-up](../../software/kernel/default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets). The PP1 parts are the next three sections and the raster state start-up after them. Established.

## Synchronising the raster engine and the pixel processor

For each engine and each of its two PP1 chips, the library does this. Established as the routine's stores and loads.

1. Select that one PP1 through the XMAP select register (value `((engine << 1) | pp) << 1` as [two-re.md](../mgras/two-re.md#selecting-a-pixel-processor) records).
2. Turn on XMAP auto-increment, write the PP1's RAC control with the sync value and its retry time with the default.
3. Broadcast to all raster engines and write the engine's own RAC control (A or B) with its sync value.
4. Loop: turn auto-increment off, point the XMAP at the RE-PP register, switch the display-bus control word to the re-sync form, read one word, switch back, turn auto-increment on again. From the word take three nibbles (bits 3:0, 11:8, 19:16). The signature is the first nibble if it equals the second, otherwise the third. Stop when the signature is 1.
5. If it is not 1, write the PP1's RAC control with the shifted-sync value, wait a PLL lock time, write the sync value again and repeat. This shifts the timing of the channel by one step per pass.
6. Restore the engine's RAC control and the PP1's RAC control to their normal values and set the PP1 select back to all chips.

The PROM loop has no limit: a signature that never reaches 1 hangs the boot. The manufacturing build of the library caps it at 300 passes, notes in a comment that three should be enough, and fails the board if the signature never becomes 1. The kernel's own read-back, per two-re.md, waits until bits 3:0 equal bits 11:8 under each single-chip selection; it differs in detail from the library's rule above. Inferred.

## Initialising the RDRAMs

Run once for all engines after the synchronisation, with the engines broadcast. The routine's own comment says it differs from the kernel's, so this is a PROM and standalone sequence. Established as stores; the names in brackets are the library's comments and the numeric constants are not held.

1. Wait for the raster subsystem to be idle (status bit 1) and drain the command FIFO.
2. Put the PP1s in a pipe-clean state: RAC control with the sync value, then the PixCmd, fill mode, window mode, tag mode, DRB pointers and DRB size registers each with a named sync value, and the retry time with its sync value, through the all-PP1 select.
3. Wait the core settle time and the clock settle time.
4. RAC control sequence, each write followed by the next: `0x00344` then `0x00244` (the current-control load bit raised and dropped, which the comments call cctlld 1 then 0), `0x80244` (force byte enables), wait the RAM-reset time, `0x00244`, `0x40244` (the pre-init bit), wait the internal-reset and clock settle times.
5. `0x40344`, `0x40244`; write every RDRAM's delay register `0x00000800` (comment: pre-init delay).
6. `0x00344`, `0x00244`; write every RDRAM's delay register `0x08183828` (post-init delay).
7. `0x00344`, `0x00244`; write every RDRAM's device ID register 0.
8. `0x00344`, `0x00244`; build the current-control field from the board's bus-frequency constant (450 or 500 MHz choose the value): six bits scattered to bits 15, 23, 31, 14, 22, 30 of a word, ORed with `0xc2`, and write it to every RDRAM's mode register 64 times with 1 ms between. The comment on the loop calls the repetition a hack for a PP1 hardware problem.
9. For each engine, PP1 and RDRAM: pulse `0x00344`, `0x00244` on that PP1, read the RDRAM's manufacturer register, and write its RAS interval register with the NEC value when bits 31:16 of the manufacturer word equal the NEC code, otherwise the Toshiba value. Two vendors are supported; the values are not held.
10. Broadcast to all engines, set RAC control `0x30244`, then read the first eight lines of every RDRAM's memory, 2048 bytes apart, to start the RDRAM cores.

Software expectation for a model: each RDRAM must answer the manufacturer read with a vendor code the library knows, and the memory reads must complete; no other RDRAM register read happens here.

The bit names in [PP1.h](PP1.h) for the RAC control word do not fit the values above. The header puts the current-control load at bit 6, the pre-init flag at bit 21 and forced byte enables at bit 22. But `0x00344` and `0x00244` differ only at bit 8, `0x40244` sets bit 18 and `0x80244` sets bit 19. The kernel's cold-start page ([Indigo2 cold start](../../software/kernel/indigo2-raster-cold-start.md)) uses the same names for these values as this page does. Which bit each control is remains unknown; see the table at the end.

## Current calibration

After the display timing, the library tunes the Rambus drive current of every RDRAM (3 per PP1, 2 PP1 per engine). Established as the routine's logic; the thresholds and constants come from the source, the result is a one-number setting per RAM.

1. Put the PP1s in 12-12-12 mode (fill mode `0x4300`) and for each RAM save the memory word that will be damaged.
2. Phase one: write each manual current value 0 to 63 into the RDRAM mode register (the six value bits inverted and scattered to bits 30, 22, 14, 31, 23, 15, plus control bits) and, for each, write `0xffffffff` ten times and read the low byte back, counting set bits out of 80. Stop when all 80 read back set. Each value is weighted by how many more bits became set than at the previous value, and the sum gives a target scaled by 43 and 20 (twenty times the ideal setting). Running past 63 fails (-1).
3. Phase two: step automatic values 0 to 63, read each result back from the mode register, and note the step whose result is closest to the target and the first step that exceeds it. The answer is the average of the two. Running past 63 fails (-2).
4. Repeat phase one and two 51 times and take the median.
5. Write the median in automatic mode. On a failure the library writes a fixed fall-back value `0x19`, labelled in the source as a guess, and goes on. Then restore the saved memory word.

A model that answers the mode register as written and returns all ones for the data reads lets calibration finish on its first value and exercises none of the search.

## Raster state start-up

The library then writes the PP1-facing state: colour masks (MSBs 0, LSBs all ones), blend factor `0x58840000`, stencil mode always/keep, stencil masks `0xff`, Z mode less with write mask `0xffffff`, alpha test always (`0x7`), accumulation 12-12-12 add 0, tag mode 0, the tag data words (red `0x00081a19`, green and blue `0x0008807f`, alpha `0x000000ff`, depth 0; each colour word is three byte fields 0x19, 0x1a and 8 for red and 0x7f, 0x80 and 8 for green and blue, and the diagnostic's start-up stores the same words), direct pixel colours (`0x01a08190`, `0x000807f8`, `0x000807f8`, `0xfff00ff0`), PP1 window mode 0, then the raster engine's scissors and masks. Established as stores; they are start-up values, not resets. The diagnostic's flat-colour setup shows what the three byte fields hold: for a 12-bit component value v it takes t = v - (v >> 8), stores t >> 4 in bits 7:0, that plus one in bits 15:8 and t & 15 in bits 23:16, so they read as a lower level, the next level and the 4-bit fraction between them for dithering (software expectation; the start-up words above fit it).

## Byte order and word layout

RDRAM bytes are nine bits, so a pixel memory word is 36 bits as four nine-bit bytes. Device addresses address a byte; the high 18-bit halfword of a word is at +2. Colour component packing follows the pixel type ([pixel formats](#pixel-formats-and-arithmetic)). Inferred from [PP1.h](PP1.h) and the current calibration's use of `data + 2` for the middle bytes of an eight-byte unit. Host-visible byte order of the command FIFO is on the host interface pages.

## Pixel formats and arithmetic

The OCTANE Technical Report (Silicon Graphics, 1997; `references/documents/octane-technical-report.pdf`, SHA-256 in [the document index](../../references/documents/INDEX.md)) (section 4.3 step 6, page 4-12; section 4.1, page 4-1) states what the PP1 does: alpha test, depth test, stencil, blending, dithering and masking, with Z-buffering as read-modify-write to the RDRAMs. It lists the pixel buffer formats the board offers: 36-bit colour (12 bits per component), 32-bit RGBA, 12-bit colour index, 24-bit depth, 8-bit stencil and 8-bit overlay. These are published descriptions, so they set what the formats are but not their bit layout.

The draw-time pixel formats, buffer routing, logic operation encodings, blend factors, stencil and depth encodings, and pixel memory layout are in the commented [PP1.h](PP1.h) and the generated [register page](registers.md). Per-fragment arithmetic (rounding, blend, logic ops, stencil, alpha test, dither) is in the [raster arithmetic reference](../mgras/raster-reference.md). The dither pattern is inferred to be a Bayer 4 by 4 matrix, fitted to the diagnostic's 8-8-8-8 tables ([dither](../mgras/raster-reference.md#13-dither)); the comment in [PP1.h](PP1.h) still calls it unknown and no fill-mode dither bit has been seen. Whether the 12-bit and 4-4-4-4 types dither is unknown. The diagnostic's expected dither rows are in [the diagnostic's raster tests](../mgras/ide-raster-tests.md). The Origami datasheet `mgras-raster-display.md` (in the Origami repository's `docs/datasheets`, a note from another project) says the diagnostic carries no dither table; the 6.5.7 diagnostic does carry expected rows, which the repository pages already hold.

## Interrupts and DMA

Inferred: the PP1 has no interrupt output. No register in [PP1.h](PP1.h) reads as interrupt status, and no source in the kernel's dispatch table ([HQ4 interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources)) is a PP1; engine and host-interface status come through the host interface. Also inferred: the PP1 is not a bus master. Pixel transfers to and from host memory are driven by the raster engine and the host interface DMA, and the PP1 sees them as ordinary pixel writes and reads. The display read buffer (DRB) that feeds scanout is read by the XMAP under the DRB pointer and size registers.

## DRB size register: the top bits

Question: what the top byte of the DRB size register (pixel processor register 0x16E, traced as 0x90 under 6.5.22, per `PP1.h`) means. Settled in the sense that it is not a programmed setting. The kernel routine that writes the register (`MgrasSetRSSTiming`, `mgras_init.o` text offset 0x21b8 in the 6.5.30 object and 0x1fe8 in the 6.5 base object) builds the value in a register from the screen width and the raster-engine count: it replaces bits 1:0, 5:2, 7:6 and 9:8 in turn and clears bit 10. It starts from a word it loads from its own stack frame at offset 0 (`mgras_init.o` text offset 0x2280, 6.5.30; 0x2084, base), and nothing in the routine stores to that slot before the load: the only stores to the frame are the saved registers at offsets 8 and up, and the slot's address is never taken. So bits 31:11 of the written value are whatever an earlier call left on the stack, not a value the driver chose (inferred from the code; both objects have the same shape). The write is one 64-bit store into the board's command window at board base + 0x120400, the upper word a fixed command naming register 0x16E (command word 0x00196E04, read from the object's 8-byte constant table) and the lower word the value. The same routine then writes register 0x16D from a word in the timing table (offset 0x6c), with the command word 0x00196D04, also from the constant table.

Why this matters: the 0x90 the 6.5.22 trace shows is stable across the two boards traced, which fits a deterministic leftover from the preceding calls and does not need a hardware meaning. The boot-time info routine in the 6.5.0 kernel object (sha256 `8369b6d4a250d395123793a8dd339bfa0f158caa32cbf218fdb76a904725c9d7`) reproduces the low words from the width and the engine count (`0x31A` for one raster engine and `0x25A` for two at 1024x768, as `PP1.h` and `devices/pp1/registers.toml` record them): the two tile divisors 768 and 192, the engine count compared with 2, and the line-count field 3 unless the count is 2, when it is 2. The 6.5.22 IP27 and IP30 objects and the 6.5 base IP28 object have the same routine: each loads the starting word from stack offset 0, with no store to that slot anywhere in the routine (read in all five objects). So no shipped kernel writes `0x9000031A` or `0x9000025A` as constants; the 0x90 top byte seen in a 6.5.22 trace is a leftover, and the full words are not established, only their low bits (inferred). The same arithmetic at a width of 1280 with one raster engine gives low bits `0x31E` (bits 1:0 = ceil(1280 / 768) = 2, bits 5:2 = ceil(1280 / 192) = 7, line-count field 3), and with two `0x25E`; the standalone diagnostic's start-up stores those two literals, `0x0000031e` and `0x0000025e`, with the top bits clear (established for the stores; that they are the 1280-wide figures is inferred from the formula).

Still unknown: whether the pixel processor ignores bits 31:11 or latches them. Settling test: write the register with the top byte 0x00 and with 0x90 on a board and compare a full-screen fill and a read-back; or read the register on a board that has not had a driver run.

## Error behaviour

The chip has no error status the software reads. Faults are found by the diagnostic, which walks a one and a zero through the RAC control register, through every RDRAM data and address bus through the PIO path, and through the XMAP register files, comparing masks and reporting each miscompare. The library's own error paths are the synchronisation's missing signature (hang, or -1 in the manufacturing build), a calibration search running past 63 (-1 or -2, then the fall-back value), and an unrecognised RDRAM vendor (RAS interval for Toshiba is written). Established for the code.

## Timing and ordering

The ordering rules are the sequences above: synchronise before RDRAM initialisation, RDRAM initialisation before display timing, calibration after timing, raster state last. The delays are named (core settle, lock reset, RAM mode reset, internal reset, PLL lock time) but their numeric values are not held, apart from the 1 ms in the current-control loop. The RSS-idle wait and the command FIFO drains are mandatory before each RAC control sequence. A model that does not time anything must still preserve the order of the RAC control writes. Established for the order, unknown for the delays.

## Revision differences

The PP1 revision is read from the XMAP: both the diagnostic and the kernel read it at XMAP index byte 4: the diagnostic accepts only 0 or 1, the kernel keeps bits 2:0, and E-series captures read 4. The conflict between the two readings is recorded on [board identity](../mgras/board-identity.md#revision-codes) and is not settled. Early pixel processors (PP1 revision B) need the IP22 and IP28 kernel to lower a memory-controller voltage margin when the colour map revision is below 3 ([MGRAS.h](../mgras/MGRAS.h)). Nothing else is known to differ between revisions.

## Software expectations

- **PROM and kernel:** run the sequences above, then use the DRB pointers and size to tell the PP1 where each buffer is, and the fill mode to select pixel type, draw buffer and logic op for every draw. X server and libGLcore fill-mode and mask values are in the comments of [PP1.h](PP1.h).
- **OpenBSD:** writes the fill mode and PP1 fill mode per rectangle, with copy or XOR in the logic op field, and relies on the PROM state for the rest ([PROM handoff](../mgras/prom-handoff.md)). The two fill-mode values are recorded from the public driver and the bits they set are not decoded here.
- **Linux and X.Org:** no mainline kernel driver was found. The X.Org `impact` driver 0.2.0 programs the XMAP through the PP1 select byte at `+0x08` (it writes 1 to select the first pixel processor, then writes main mode `0x7a4` at index 0) and does not touch the RDRAM or PP1 state. Software expectation.

## Errata and driver workarounds

- The current-control mode register is written 64 times with a 1 ms gap; the library calls it a hack for a PP1 hardware problem.
- The first eight lines of each RDRAM are read to start the cores.
- The RAS interval depends on the RDRAM manufacturer.
- The synchronisation shifts the channel timing until the signature reads 1.
- A fixed current value `0x19` is the last-ditch setting if calibration fails.
- Bits 31:11 of the DRB size register value the kernel writes are leftover stack contents, not a chosen setting (inferred from the routine, see [the DRB size section](#drb-size-register-the-top-bits)); whether the chip latches them is unknown.

## Board wiring

Two PP1 chips per raster engine, each with a three-RDRAM Rambus channel; each PP1 also holds one XMAP, on display-bus device 7. The engine addresses its two chips as PP1 A and B through the high bits of the device address. The OCTANE Technical Report (Silicon Graphics, 1997, section 4.1 and section 4.3 step 6, pages 4-1 and 4-12) agrees: the single-engine boards carry two PP1 and 12 MB of pixel memory, the two-engine boards four PP1 and 24 MB, and the PP1 output goes to the two colour maps. Pin and signal assignments between the PP1, the RDRAMs and the DAC are not documented in anything held.

## Still unknown

| Unknown | What would settle it |
|---|---|
| Power-on value of every register | A read from a board before the PROM writes them, or the chip description |
| Whether the numeric delays and vendor constants the Indigo2 kernel uses are the PROM's | The library's constants header (the IRIX source names them and defines none), or a timed trace of a PROM boot on a board. The Indigo2 kernel's `MgrasSyncPPRDRAMs` has the library's order and numeric literals ([cold start](../../software/kernel/indigo2-raster-cold-start.md#1-mgrassyncpprdrams-mgras_inito-0x2bc8)); matching them to the library's names is by order only |
| Whether the PP1 latches bits 31:11 of the DRB size register | Write it with the top byte 0 and `0x90` on a board and compare a full-screen fill |
| Where pixel (x, y) lives in the RDRAM | A trace of the RDRAM writes for single pixels |
| The kernel's RDRAM sequence, if it differs from the library's | Read the kernel object's equivalent routine against the sequence above |
| Which bit each RAC control name is (PP1.h's bits 6, 21 and 22 against the values quoted in the RDRAM sequence) | A PROM or kernel comment naming the bits, or the chip description; the kernel page uses the same names, so it does not settle them |
| Whether `0x17e` and `0x17f` are PP1 registers or alias the XMAP buffer select | A write to those words on a board, or the chip description. The register table grades them inferred; the [HQ4 page](../../software/kernel/hq4-host-interface.md) finds no write to them in the kernel, GL client or X server swap paths |
| What the board does with `drb_pointers` bits 19:10 in an overlay word (software loads a second page there, see [draw buffer pointers](../mgras/draw-buffer-pointers.md)) | Draw with that field 0 and with another page and compare the buffers on a board |
| Whether the 12-bit and 4-4-4-4 pixel types dither | A diagnostic dither test on a board for each pixel type |
| Whether the raster state survives a warm reset | A board test after a warm reset that reads the state back, or the chip description |
