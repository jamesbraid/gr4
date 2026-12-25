# HQ4 image writes: DMA and inline

How a host pushes pixels into an IMPACT board's raster engine: the page-list DMA sequence on an Origin (IP27)
host against an Octane (IP30) host, and the inline (programmed I/O) writes that need no DMA and no geometry
microcode. The HQ4 interrupt, status and context-switch behaviour is in [hq4-host-interface.md](hq4-host-interface.md).
The HAG register names are in [HQ3.h](../../devices/hq3/HQ3.h).

## Sources and grades

- IRIX 6.5.7 source tree, the standalone diagnostic's host-DMA and programmed-I/O tests (the host-to-raster
  DMA, the programmed-I/O and the host display-list tests), their HQ4 branches, which are the Octane build. They state what the test writes, in which order, and what it waits for.
- IRIX 6.5.7 source tree, the PROM graphics library (board initialisation and text port), for what the PROM
  does with no microcode loaded, and the diagnostic's command-word builders and the DMA tests' design description.
- IRIX 6.5.7 source tree, the crosstalk DMA address functions of the two hosts (the Origin I/O code and the
  Octane HEART code and headers).
- IRIX 6.5.7 source tree, the standalone diagnostic's documentation (host-interface and DMA test descriptions and the host-interface level-2 test plan, FrameMaker files read as extracted text), for what the test authors meant each test to cover. Plans and descriptions are intent, not results.
- IRIX 6.5.30 `IP30boot/mgras.a` members `mgras.o`, `mgras_init.o` and `mgras_dma.o` and the IP27 equivalents, read as disassembly for the initialise call chain and `MgrasInitDMA`; the 6.5.22 IP27, IP28 and IP30 `mgras.a` archives (unpacked from the 6.5.22 overlay; SHA-256 prefixes `3944f658d3b1`, `ce4cd9a23f54` and `1185767b3a1f`) for the same call from `MgrasInitHQ`.
- IRIX 6.5.30 `usr/cpu/sysgen/IP27boot/mgras.a` (SHA-256 `c3b1faac9a98280b117cd9f054c4c737d1f9844d697b8ed17bfd7e70b8e7134f`)
  and `IP30boot/mgras.a` (`32a535dc595727594b6ddf50897d87fced83202f5f78d271d22d97ab330f4614`), member `mgras_dma.o`,
  read as disassembly: every routine there that writes the address generator, and `mgrasFillTxTbl`. The 6.5.22 copies of
  `mgras_dma.o` in both builds make the same stores. The kernel driver's own source is not in the tree.
- The Octane IDE graphics diagnostic `ide.IP30` 6.5.30 (SHA-256
  `19d7a194cb417330475df9a187379404d413c72433cfc97fc9e238f0fe170d69`), disassembled at its host-to-raster DMA test, to tie
  the diagnostic's register names to board offsets.

The diagnostic is an Octane program. Its numbers are for the IP30 build. Where the kernel objects of the two hosts
differ, the table below says so. Grades follow the legend in [AGENTS.md](../../AGENTS.md#7-published-documents). A diagnostic
that writes a value is established as what software does, and a software expectation for the board. Nothing here is a
measurement from a board or from a running emulator.

## Two builds, one engine: what differs

The same routines in the two kernel builds differ in three places. Everything else in the DMA setup (the order of the
control commands, the pool registers, the page list) is the same code.

| Item | IP27 build (Origin, Onyx2) | IP30 build (Octane) | Grade |
| --- | --- | --- | --- |
| Width of one translation-table entry | 8 bytes (64-bit stores, index scaled by 8) | 4 bytes (32-bit stores, index scaled by 4) | established |
| Value the init routine writes at board offset `0x040918` | `0x00200000` plus the master hub's widget number in bits 19:16 (`0x00290000` when that is 9) | `0x00680000` | established |
| Value written at `0x040920` | `0x80200000` plus the hub widget number in bits 19:16 | `0x80280000` | established |
| Value written at `0x040928` | 0 | 0 | established |
| Payload the install routine writes to HAG register `0x4b + pool` | `0x00100000` plus the hub widget number in bits 19:16 | `0x00180000` | established |
| Payload the init routine writes to HAG registers `0x4b` to `0x4f` (and, once, to `0x4a`) | `0x4b` to `0x4f`: the widget number in bits 19:16 only; `0x4a`: `0x00100000` plus the widget number | `0x4b` to `0x4f`: `0x00080000`; `0x4a`: `0x00180000` | established |

The global DMA set-up (`MgrasInitDMA`, re-read in the IP27 and IP30 `mgras_dma.o`) stores in this order: control commands
that write zero to HAG registers `0x2a` and `0x3a` (headers `0x00482a04` and `0x00483a04`, by the header form below), the
register `0x4a` command with the payload in the table, five `0x000e0100` tokens, then the three board words `0x040918`,
`0x040920` and `0x040928`. On IP27 the five tokens are consecutive stores. On IP30 they are separated by two unrelated
instructions. On IP27 the widget number is read from the master-hub global at run time, so `0x00290000` and `0x190000`
hold only for hub widget 9. Established as code; the register mapping of the two zero commands is from the header form.

The three board words are the graphics TLB mode register (`0x040918`), DMA mode B (`0x040928`) and DMA mode A
(`0x040920`). Established: the diagnostic source names them and the shipped `ide.IP30` stores its values at those offsets,
`0x00480000` at `0x040918` (text `0xa8000000208486b8`), the page-number bits above 22 at `0x040928` (`0xa8000000208484a0`)
and `0x00080000` at `0x040920` (`0xa8000000208484c8`).

## Which register carries the widget, and the entry size

Offsets are text offsets in the 6.5.30 `mgras_dma.o` of each build. `W` is the master hub's widget number.

| Store | IP27 value, offset | IP30 value, offset | Rating |
| --- | --- | --- | --- |
| `0x040918`, TLB mode | `0x00200000 \| W << 16`, `0x1ec` | `0x00680000`, `0x17c` | established |
| `0x040920`, DMA mode A | `0x80200000 \| W << 16`, `0x20c` | `0x80280000`, `0x184` | established |
| `0x040928`, DMA mode B | 0, `0x218` | 0, `0x188` | established |
| Slot base, high word (HAG `0x20 + 2k`), bits 19:16 | 0 | 0 | established |
| Control words `0x4b + k`, at set-up | `W << 16`, `0xa4` | `0x00080000`, `0x90` | established |
| Control word `0x4a`, at set-up | `0x00100000 \| W << 16`, `0x1c0` | `0x00180000`, `0x154` | established |
| Control word `0x4b + k`, when a list is installed | `0x00100000 \| W << 16`, `0x328` | `0x00180000`, `0x270` | established |

The reset, edit, release and TLB-update routines store the install value again. A search of the other objects in the two
`mgras.a` archives finds no other store to the board words `0x040918` to `0x040928`.

**The base-high word carries no widget.** The kernel sends the `kvtophys` address of the page list as the 64-bit payload
and ORs nothing into its upper half, so the high word is address bits 63:32 and bits 19:16 are zero (install: IP27 `0x2dc`,
IP30 `0x244`; DMA start: `0x14b8`, `0x12cc`; append: `0x20c8`, `0x1ea8`; TLB update: `0x2b90`, `0x28ec`). The parked values
(9 at set-up and reset, 1 or 5 at teardown) have a zero high word too. The DMA-start, append and update paths also set bit 0
of the low word when a per-request flag, the one also passed to page locking, is nonzero; what the board does
with that bit is unknown.

**The widget is in bits 19:16 of `0x040918`, of `0x040920` and of every control word `0x4a` to `0x4f`.** IRIX writes the
same number to all of them, so its code cannot show which copy the chip uses for which access: unknown. The register names
suggest `0x040918` for page-list fetches and `0x040920` for data (inferred). The diagnostic's two DMA tests program only
the two board words and send no `0x4a` to `0x4f` command, and the standalone build leaves `MgrasInitDMA` out, so they
expect the board words to be enough (inferred; the control words' reset values are unknown).

**Entry width.** The two builds are compiled for it: IP27 allocates, fills and indexes the list in 8-byte units (64-bit
stores, list starting 24 bytes into its buffer), IP30 in 4-byte units (32-bit stores, 12 bytes in). Established. Apart from
the widget number, the only bit of any set-up store that differs between the builds is bit 22 of `0x040918`. The Octane
diagnostic sets it, calls it a compatibility mode and builds 32-bit entries. The same board parts are fitted in Origin
machines ([board identity](../../devices/mgras/board-identity.md#octane-and-origin-attachment)), so the board is unlikely
to fix the width itself. So bit 22 set selects 4-byte entries and clear 8-byte entries: inferred. No register dump or
board capture of these words is held.

Bit 21 (`0x00200000`) is set in both builds' words and is not in the diagnostic's value, and bit 31 of `0x040920` is set
only by the kernel. Both are unknown.

Page-list entry contents:

- IP30: each entry is a 4 KiB page frame number of the host physical address, 22 bits at most. The diagnostic puts the
  bits above 22 of the first page's frame number in DMA mode B and expects every page of one transfer to share them
  (established for the diagnostic; the kernel writes 0 there at init). The table's own physical address is split: low 32
  bits and the next 8 into the table-base control command (a 64-bit payload), and the 8 bits above those into bits 31:24 of
  the TLB mode word.
- IP27: each entry is a whole 64-bit page frame number, copied from the kernel's page walk and incremented by one for each
  physically contiguous page. The driver does not translate it. Established for the driver.

Which entry format a transfer uses is not chosen per DMA slot or pool. Every transfer on a host reads the one
translation table, in the entry width of that host (4 bytes on IP30, 8 on IP27, one entry per 4 KiB page, so four per
16 KiB host page), and the width is set once, globally, by the TLB mode word (bit 22 of `0x040918`, inferred above).
The per-pool registers carry the table base, the page granularity (payload 0 for 4 KiB, the only value either driver
sends) and the page count; whether another granularity code is accepted is unknown. A table entry is a page frame number, nothing else (above). **Established** for the two kernels' widths and the one granularity value; **inferred**
for the selector.

Host address form the board must present, by host:

- IP27. The kernel's Hub DMA translation returns its input unchanged and its comment says the Hub has no DMA mapping
  registers: a widget's crosstalk address for host memory is the system physical address itself, with the node number in
  the address (`hub_dmatrans_addr` in the Origin I/O code; node field position in the Origin address header, shift 31
  with 9 node bits when the source is built for N mode, shift 32 with 8 bits in the default M mode; which one the shipped
  kernels use is not checked). Established for the kernel's rule. This is why the entries are 64 bits.
- IP30. HEART's translation adds `0x20000000` to a physical address below its alias size and returns an address already at or
  above it unchanged (`heart_addr_phys_to_xio` in the Octane HEART code). Memory sits from `0x20000000`. So the page
  frame number of a K0/K1 address is already the crosstalk page number. Established.
- Neither host's board-side attribute bits (coherence, barrier) appear in the table entries: the entry is the page number
  and nothing else. Whether bit 20 of the per-pool word (`0x100000`, set in both builds) or bit 21 above carries one is unknown.

## Host to board image write, the sequence

This is the diagnostic's host-to-raster-engine write with the Octane constants, followed by what changes for IP27. The
order is the diagnostic's. Every "control command" is a 64-bit store to the privileged command FIFO of the board: a header
word in the high half and a payload word in the low half. The header is `0x00400000 | (0x800 + register) << 8 | length`,
with the length in bytes, for a HAG register (the diagnostic's builder sets bit 22 whatever its "privileged" argument says;
the kernel objects load the same constant `0x00400000`). The kernel's table commands go to board offset `0x130400` (established from the objects).

The diagnostic's order is: program the raster engine (step 1), then everything the host interface needs, ending with the
kick, so the raster engine is ready before the first byte moves.

1. Program the raster engine for the write: the registers of the next section, including the scan-width and DMA-type control
   commands. (The diagnostic sets the formatter first, to the canonical mode with the invalidate-trailing bit cleared for a
   DMA write.)
2. Fill the translation table, one entry per 4 KiB page of the host buffer, and write the DMA mode B and DMA mode A words
   (IP30 diagnostic: the remaining page-number bits, and the widget number in bits 19:16).
3. Clear all privileged flags, write zero to the TLB valid mask to drop every entry, then set the "HQ updates the TLB" bit in
   the GIO configuration word.
4. Control commands to the HAG context, in this order: table base (64-bit physical address of the table, register `0x26` for
   the GL pool; on IP30 the diagnostic then writes the TLB mode word with the table address's upper bits), page granularity
   (`0x2a`, payload 0 for 4 KiB), pool page count and pointer limit (`0x2e` and `0x33` for the GL pool; for the same pool
   registers the kernel writes `0xa` to the page-range word and its fourth argument to the limit, where the diagnostic
   writes 2 and 505).
5. Flush the data cache; the board cannot read it.
6. Page list and shape of the transfer: `IM_PG_LIST1` (the diagnostic writes `0x80000000`; the bit meanings are not stated),
   page width, row offset, row start address, line count, first and last span width (equal, in bytes), Y decimation 0,
   state remainder 0.
7. Flush again, then kick: write the DMA control and status word of the HAG (`0x0b`). The diagnostic's value for a write sets
   run (bit 0), the pool number from bit 1, destination raster engine (bit 4) and scan-packed (bit 5), and leaves direction
   (bit 3), decimate (bit 6) and the conditional-start bit (bit 7) clear. Bit 3 is set for a read back. The diagnostic's own
   field comments are the only source for these bit meanings.

IP27 differences: widget number from the master hub; 64-bit table entries; bit 22 of `0x040918` clear. The kernel's install
routine takes a pool index below 5 (image pools 0 to 2, GL 3, display list 4, from the register numbering above).

Completion, from the diagnostic and consistent with the kernel's waits recorded in the interrupt-and-status page:

- Write a "set the CD flag" control command into the command FIFO, then poll the privileged flag word until the CD bit
  is set, then clear it. This orders the wait behind every command already queued.
- Then poll the DMA busy word (`0x020200` on the HQ4 layout, inferred from the kernel's use of that offset) until the
  raster-engine DMA-active bit (bit 11, from [HQ3.h](../../devices/hq3/HQ3.h)) is clear for a write, or the HAG DMA (bit 12) and
  master DMA (bit 9) bits are clear for a read.
- Then poll the HQ status word until the raster-side idle bit (bit 1) is set.

The programmed-I/O write mode (below) waits differently: poll the busy word until its host-interface-sync, host-interface,
command-FIFO, CD and raster-interface busy bits are all clear, then the same status bit 1. It sends no CD-flag command.

No interrupt is used. The kernel's own wait masks are in [hq4-host-interface.md](hq4-host-interface.md). Whether bit 12 of
the busy word means the same on a write is unknown: the diagnostic waits on bit 11 for writes and on bits 12 and 9 for reads.

## Raster-engine setup for a host write

Registers written through the numeric command FIFO (the same path OpenBSD uses for fills, see
[2d-transactions.md](../../devices/re4/2d-transactions.md)), in the order of the diagnostic's setup routine. The values are
for a 32-bit RGBA host image to the main frame buffer; the diagnostic's default is a 36-bit RGB image (3 components of 16 bits)
instead, selected by a global.

| Register | Value |
| --- | --- |
| XFRMASKLOW, XFRMASKHIGH | all ones |
| FILLMODE, block type field | 3 for programmed I/O write, 5 for burst write (bit 0 write, bit 1 programmed I/O, bit 2 burst) |
| XFRSIZE, XFRCOUNTERS | rows in 31:16, columns in 15:0 |
| XFRMODE | the diagnostic's `RGBA4` pixel format, default (1-byte unsigned) component type, component order 0 (named ABGR), no skips |
| scan width (reif) | bytes per row |
| DMA type (reif) | 4 for a write, 2 for a read |
| BLOCK_XYSTARTI, BLOCK_XYENDI | x in 31:16, y in 15:0; the end is inclusive |
| PP pixel command | 3 for a write, 2 for a read |
| PP1 fill mode | pixel type RGBA8888, buffer count 0, buffer size 1, logic op 3 (source), draw buffer 1 |
| DRB pointers, DRB size | the screen's own values (the diagnostic uses 0 and its tile counts) |
| colour masks | all ones |
| XYWIN | 0 |
| XFRCONTROL (not started) | device PP1, direction write, no start bit |
| IR alias | the block-mode opcode with setup set |
| XFRCONTROL (start) | as above with the DMA-start bit (burst) or the programmed-I/O start bit; the write starts the transfer |

The diagnostic waits for the raster engine to report idle before the final write, but only warns when it does not on a write.

## Inline writes: no DMA

Three ways exist to put host pixels in without the page list. All three go through the same raster-engine setup above.
None involves the geometry engine (GE11) or its microcode, which the pixel-transfer tests never load.

| Mode | What the host writes | Rate | Grade |
| --- | --- | --- | --- |
| Rectangle runs (OpenBSD, the PROM's rectangle) | six numeric-FIFO writes per run, see [2d-transactions.md](../../devices/re4/2d-transactions.md) | one write per run | software expectation |
| Programmed-I/O block write | after the setup above with block type 3 and the programmed-I/O start bit, pairs of numeric-FIFO writes to CHAR_H (stage) then CHAR_L (execute); each write carries one 32-bit pixel | 1 pixel per 64-bit FIFO write; a 1280 x 1024 frame is 1.31 million writes | established for the diagnostic's code |
| Burst write | the setup with block type 5 and the DMA-start bit; then per row a pixel command header (byte count) and 64-bit data words stored straight into the command FIFO | 2 pixels per 64-bit store, 655,360 stores and 1,024 headers a frame | established for the diagnostic's code |

Does it need the geometry engine's microcode? No evidence says so: the diagnostic's pixel-transfer routines take their data
from the host and write the raster engine directly, call no geometry-engine download and send no geometry command (the
geometry-engine initialisation in their setup routine is compiled out). The PROM text console draws with the same CHAR_H and CHAR_L stores and no microcode of any
kind (see [prom-handoff.md](../../devices/mgras/prom-handoff.md)).

Whether the scan-width and DMA-type control commands are taken with no program is a software expectation: the PROM never
sends that word form, but IRIX sends the same form to the address generator at initialise and the diagnostic's register
tests send it to the raster-engine interface, both with no program (next section). The diagnostic's pixel-transfer source
carries no program download or stall change of its own.

## What the board decodes before any microcode is loaded

The question (request I2): which of the numeric packets, the programmed-I/O block write, the burst write and the DMA path work on a board whose host-interface program is not running. No board capture is held, so no row is **observed**. The grades below say what software does or assumes.

**Word forms.** Established from the diagnostic's builders: a control command header carries the payload byte count in bits 7:0, a 13-bit command (register) number in bits 20:8, a synchronisation bit at 21, a constant one at bit 22, a conversion field in bits 29:23 and a two-bit field in 30:29 (the builder's two masks overlap at bit 29). The diagnostic sends it as two 32-bit stores, the header and then the payload (one more store pair for each further word). A pixel command header has bit 31 set, the payload byte count in bits 19:0, a 2-bit address field in 21:20, an alignment in 24:22, a packed bit at 25 and a last bit at 26. Established from the public driver: a numeric packet is one 64-bit store with the constant framing `0x0018000400000000` ([registers.toml](../../devices/mgras/registers.toml), `HQ4_NUMERIC_PACKET`), whose high word has byte count 4, bits 20:19 set and bit 22 clear. **The two forms differ**: the numeric packet's flag bits are not the control command's, and one is sent as a single 64-bit store, the other as two 32-bit stores. The 6.5.30 Octane kernel's `MgrasInitHQ` (`mgras_init.o`, store at text 0x13fc) sends the formatter write as one 64-bit store to board offset `0x120400`: high word `0x000c0004`, which is command `0xc00` with a four-byte count and bit 22 clear, and low word `0x00000e00` (established; the constant is in the object's literal pool). So a control command can also go as a single 64-bit store, with the payload in the low half. The commands that same kernel sends through the privileged window at `0x130400` (`MgrasInitDMA`) have bit 22 set; bit 22 therefore tracks which window a command goes through (inferred). The PROM's own constant for the same write is still not held. The command numbers seen in the control form: the host-interface's own address-generator context at `0xa00` and above (scan width `0xa02`, DMA type `0xa06`) and the formatter mode at `0xc00`.

**The state with no program.** The PROM runs with the geometry-engine count forced to 0 and no program loaded (`MgrasInitHQ`), and the configuration default written there has the stall bit (bit 3) set: the 6.5.30 Octane object writes `0x108c` ORed with the count, and in the kernel objects read only the start routine clears the bit. (The diagnostics also clear it, in their exerciser and download tests.) Established. So whatever the PROM gets from the board it gets with the program stalled and microcode RAM unwritten by software.

| Access | With the program stalled and nothing loaded | Grade |
| --- | --- | --- |
| Numeric packets to the raster engine and pixel processors (fill mode, block corners, colour, the alias execute, `CHAR_H`/`CHAR_L` glyph rows, point and block fills, the full-screen clear) | works: the text port draws every glyph and box this way and the raster back-end set-up clears the screen | established (PROM use) |
| The formatter mode write, sent through the command FIFO by `MgrasInitHQ` | the kernel sends it with the program stalled and none loaded (established, call chain and constant above; the PROM runs the same routine). That the board takes it is a software expectation: the routine goes on to the DMA set-up below and waits for the FIFO to drain, and no read-back is made | established that it is sent and in what form; software expectation that the stalled board takes it |
| Host-interface configuration, flags, FIFO marks and delays, interrupt enables; display-bus writes and reads of VC3, XMAP, CMAP, DAC; reads of raster-engine registers and pixel-processor memory | works | established (PROM use) |
| Programmed-I/O block write and read (block type 3 or 2, `CHAR_H`/`CHAR_L` pairs, the transfer-control start bit) | not run by the PROM. Its raster-engine register writes are numeric packets and its data words are the same `CHAR_H`/`CHAR_L` stores glyph rows use (established to work). The scan-width and DMA-type commands it also sends are control commands to the raster-engine interface context (`0xa00` and up). The production diagnostic's raster-engine-interface register test sends exactly that form, header then payload through the command FIFO, to every register of that context and reads it back through the context's window. That test is in the first group of host-interface tests, before the microcode memory test and the download, with the stall bit set at board initialisation and the geometry-engine count set to 0 (see "Control commands with no program" below). | software expectation that it works with no program; unknown on a board |
| Burst write (block type 5, a pixel command header, then 64-bit stores into the command FIFO) | not run by the PROM. The diagnostic's test source has no download, stall or unstall of its own. The diagnostic documentation says the host-interface chip is set to its programmed-I/O mode for the first pass of the transfer tests, that the chip's DMA controller is not used, and that the chip sends the data to the raster-engine bus inside pixel commands. Its host-interface test plan puts the command decoder (which takes control and pixel commands and hands them to the raster-engine interface, the address generator or the formatter) in a section of its own, apart from the command parser, and only the command-parser section is marked as needing the microcode. Against reading these as "program-free": the diagnostic's schedule puts the geometry-engine download before the graphics DMA tests, so an earlier test may have left a program loaded or running | software expectation that it works with no program (design statements of the test authors); unknown on a board |
| Host-memory DMA of pixels (address-generator context by control commands, page list, DMA start) | The kernel's `MgrasInitHQ` calls `MgrasInitDMA`, which writes the address generator's pool and slot registers (`0x820` to `0x84f`) as control commands through `0x130400` and, before each of five batches, waits without a limit for the command FIFO level (low byte of `0x020008`) to read zero. It runs from the initialise request, before the loader sends any program, and again on every console take-back. The same routine is in the 6.5.30 IP27 and IP30 builds and the 6.5.22 IP27, IP28 and IP30 builds (call from `MgrasInitHQ` checked in each). A board that did not drain those commands without a program would hang the initialise. The host-to-raster-engine DMA test plan lists the address generator as DMA head and the raster-engine interface as tail with no mention of the program, and the diagnostic's address-generator register test (registers `0x800` to `0x828` through the command FIFO and read back) runs in the same program-free group. The DMA transfers themselves are exercised only after the geometry download in the schedule | software expectation for the register set-up (established that IRIX relies on it); software expectation, weaker, for the transfer; unknown on a board |
| Host display-list DMA (host to host-interface) | the diagnostic's test downloads its own small exerciser program, clears the stall bit and has the program take the words | established that the test needs a running program; so a display list needs one |
| GL command tokens (opcode headers), the context-image switch | the 512-entry token table and every handler are in the shipped program; nothing ever sends a token to a board without it | software expectation that they need the program; the hardware's reaction to a token with no program is unknown |

So numeric packets, glyph rows, block fills, device writes and reads work with no program (established PROM use). The programmed-I/O block write, the burst write and pixel DMA are, on the evidence of the shipped driver and diagnostics, **software expectations**: IRIX itself sends control commands to the address generator and the formatter, and waits for them to drain, with the program stalled and unloaded, and the diagnostic's register tests do the same for the raster-engine interface and the address generator. What none of them shows is a transfer completing. GL tokens and display lists need the program. **Settled by:** a board, or a model that reproduces the stall, running the programmed-I/O and burst writes and the DMA path with the program unloaded and the stall bit set, and reading the pixels back; or the program's handlers for the control and pixel command headers once its instruction set is decoded (not done: the repository holds only a container reader and three instruction forms for it).

### Control commands with no program

What the shipped software does with control commands while the host-interface program is stalled and not loaded, and on what each rating rests.

- **IRIX sends them at initialise (established).** `MgrasInitialize` (6.5.30 IP30 `mgras.o`, text 0x1c14; IP27 text 0x1d04) calls `MgrasInitHQ`, whose first store sets the configuration word to the engine count ORed with `0x108c` (stall bit set). It then writes the thresholds, the formatter-mode command above and the flag and interrupt-enable words, and calls `MgrasInitDMA` (call at text 0x1420 of `mgras_init.o`) and `MgrasInitDCBctrl`. `MgrasInitDMA` (6.5.30 IP30 `mgras_dma.o`, text 0x0 to 0x1a4) sends the pool and slot register commands as header-and-payload stores to `0x130400` in five passes, each pass after a drain wait. The loader sends the initialise request before any download (see the loader's order in [microcode-download.md](microcode-download.md)), so on a first run no program exists. The same `MgrasInitHQ` runs on every console take-back (`mgras_earlyinit`).
- **The diagnostic tests them with no program (software expectation).** The raster-engine-interface and address-generator register tests send header and payload through the command FIFO for every register of each context and read the value back through the context's window. They sit in the default host-interface test run after the bus, display-bus-control and TLB tests and before the microcode memory test (which sets the stall bit, tests the RAM and clears it again) and before any download. The run starts by setting the geometry-engine count to 0 and leaves the stall bit alone. A separate initial-state check in the diagnostic expects the configuration word to read with the stall bit set.
- **The test authors' plan (software expectation).** The host-interface level-2 plan has these sections: host interface block, command decoder, raster-engine interface block, data formatter, data converter, command parser, DMA functionality, context switches and display-bus interface. Only the command parser section is marked as needing the microcode. The DMA section's host-to-raster-engine tests set up the address generator as head, the raster-engine interface as tail and the formatter, and mention no program. Plan statements are what the authors meant to test, not a record of a pass.
- **What this does not show.** No test result or board read is held. The kernel's wait has no limit, and a model that never drained the FIFO would hang there, but the shipped boards' behaviour is only what IRIX's survival implies. Whether the burst-write and DMA-start bits in the transfer control word need the program is not shown by any of this.

## Packing of narrow pixels

Established for the diagnostic (the programmed-I/O test's set-up and write routine): a burst row is one pixel command header carrying the row's byte count, then the row's bytes as 64-bit command-FIFO stores, each made of two host words taken from memory in order; the programmed-I/O write sends the same two words as `CHAR_H` (stage) then `CHAR_L` (execute). Host words are not swapped. For 32-bit pixels one store carries two pixels. The diagnostic's one 8-bit case, a luminance image to one texture RAM (transfer format 1 byte, `XFRMODE_L1`), uses a byte count of one per pixel and four pixels per host word, so one store carries eight pixels, memory order preserved, so on a big-endian host the first pixel is the high byte of the first word. The 12-bit-per-component frame-buffer case counts 1.5 words per pixel. No shipped code writes 8-bit colour-index pixels to the frame buffer by burst or programmed I/O in the sources read: the X server's `(0, 0)` transfer-mode word, a one-byte unsigned colour index, is the setting its image routines use, so one byte per pixel is inferred, with the same row header and 64-bit stores. Whether a row's last store is padded with zero or ignored bytes, and whether the header's byte count must be a multiple of four, is unknown. **Settled by:** a burst write of a 5-pixel row read back by programmed I/O.

## Programmed-I/O texture load and read-back

The diagnostic's texture-memory DMA test (`mg_dma_tram`, `mgras_hq_redma_TRAM`) writes texture memory by programmed I/O and reads it back by programmed I/O, as well as by burst: the same set-up with the transfer device field set to texture memory (`XFRCONTROL` bit 2), block type 3 for the write and 2 for the read, data in `CHAR_H`/`CHAR_L` pairs, and for the read a poll of the raster engine's status bit 8 (command FIFO empty) before reading `CHAR_H` (through the `+0x1000` execute alias of the direct raster window, [HQ3.h](../../devices/hq3/HQ3.h)) and `CHAR_L` in turn. Formats are 4/4/4/4 for one or four texture RAMs, or 8-bit luminance for one with double-buffer enable (`_mgras_dma_re_setup`, `_mgras_hqpio_redma_read_compare`). Established for the diagnostic's code. The same read path serves the frame buffer (pixel processor device) with block type 2. All of it runs after the host-interface program is loaded, so whether either works without it is unknown (same test as above).

## Still unknown, and what would settle it

- Entry-size selector: bit 22 of `0x040918` (inferred, above); a board run that flips only that bit with both entry
  widths would settle it.
- Which copy of the widget number the chip uses: a board run that gives the copies different widgets.
- The meaning of bits 21 and 20 of the mode and control words that both builds set.
- Whether a Hub accepts page numbers above the node field's reach the way a HEART-style 22-bit entry plus DMA mode B does;
  the IP27 driver never uses mode B.
- Why the kernel's page-range word is `0xa` and the diagnostic's is 2 for the same register.
- How the driver completes a transfer: the kernel's wait masks are known (hq4-host-interface) but the routine that
  decides a transfer is done was not read here.
