# VC3 behaviour

What a driver or a model of the video controller (VC3) needs beyond the register list in [registers.md](registers.md) and the commented layout in [VC3.h](VC3.h): how it is reached, how it is reset and started, what it reports, and what the shipped software expects of it. The cursor and display-ID tables are on [VC3 cursor, display-ID tables and window IDs](cursor-and-did.md). The line and frame table arithmetic is on [MGRAS display timing](../../software/kernel/display-timing.md).

## Sources and grades

- The IRIX 6.5.7 standalone diagnostic's VC3 tests and the PROM graphics library's board initialisation, read as source. Routine names are locators only.
- The 6.5.22 and 6.5.30 kernel objects, as read in [default video bring-up](../../software/kernel/default-video-bringup.md) and [video and sync hooks](../mgras/video-sync.md).
- Established is used only for what the source does (a store, load, constant or message). What that implies for the chip is a software expectation: no VC3 manual is held (a search of the Library found none) and nothing was measured, so no hardware behaviour here rests on a datasheet or a capture.

## Access and byte order

The VC3 is display-bus device 8 with its control word `0x210a`. On Octane its window is `0x072000`, on Indigo2 `0x062000`; the board-version, colour map and DAC windows are its neighbours ([board wiring](#board-wiring)).

- **Index.** A byte write to the index port (`+0x08`) selects a register.
- **Indexed write.** One 32-bit store to `+0x38`: the register number in the top byte and the 16-bit value in bits 23:8. This is what the kernel and PROM use for every register write. The low byte is ignored.
- **Read.** After a byte write of the index, a 16-bit read at `+0xb0` returns the register. Only the diagnostic reads; the kernel reads just the line count and the revision.
- **SRAM.** Register 7 is the SRAM address. A 16-bit store to `+0x190` writes one SRAM halfword at that address and steps it, so a table loads by one address write and a run of data stores (inferred from the loaders, which set the address once). `+0x180` is a 64-bit variant of the same port. Software waits for display-bus room before bursts (the display-bus fill counter is below 8, or lower for short writes).

The indexed store puts the register number in bits 31:24 of the CPU's 32-bit word and the value in bits 23:8 (established as the stores). The port is the width-3 address, so the device receives the first three bytes in address order, the index byte then the two data bytes, and the low byte is not sent (inferred from the public drivers, [display-bus data](../hq3/byte-order.md#dcb-data)).

## Reset values

No source states a power-on value for any register or SRAM word, and the shipped software always writes before use. Two reset paths are known:

- Register `0x1f` bit 0: writing 0 is a soft reset and writing 1 releases it ([configuration register](#configuration-register)).
- A board-level VC3 reset line, bit 5 of the board configuration word at `0x072408`. The timing set-up writes the running value with the bit cleared to hold the VC3 in reset, and the diagnostic's PLL set-up writes it before the config register. See [the board configuration word](../mgras/video-sync.md#14-the-board-configuration-word-at-0x072408). Established as stores; the chip's own state after either reset is unknown.

## Bring-up sequence

The PROM library and the 6.5.22 kernel (identical stores) start the VC3 in this order, with the line and frame tables as in [default video bring-up](../../software/kernel/default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets):

1. The DAC PLL is programmed first, so the pixel clock exists ([display timing](../../software/kernel/display-timing.md#clocks)).
2. Register `0x1f` takes `0x0001`, then `0x0003` (slow clock) when the monitor's pixel clock is under 85 MHz or `0x0001` otherwise, both before the tables load.
3. Line sequences load at SRAM 0 and the frame table at `0x380`; register 0 takes the frame table address, register 6 the scan length (`width << 5` in the top bits), and registers 4 and 5 the two display-ID table entry points (`0x0500` and `0x093e` for the default tables).
4. Register `0x1e` (display control) takes `0x1e` as the last write of the timing set-up. That starts the video timing and turns on the display-ID functions; the retrace enable is a later, separate write.
5. The VC3 initialisation then fills both display-ID frame tables with one entry per line pointing to a line table of one run (display ID 0 from column 0 to the end marker), clears the cursor (zero glyph at `0x400`, registers 1, 2 and 3), writes register `0x1d` (cursor control) with `0xfffc` in the hosted build, which leaves the cursor off for the X server, or `0x03` in the standalone build, and writes the colour map command byte `0x03`.

Around steps 1 and 2 the kernel also works the board's VC3 reset, bit 5 of `0x072408`: the word written before the DAC PLL has the bit clear, holding the VC3 in reset, and the word written after the pixel-clock program and before register `0x1f` has it set (`0xc8000000` then `0xe8000000` or `0xe9000000` in the 6.5.22 build). Established as stores ([write sequence](../../software/kernel/display-timing.md#write-sequence)).

The diagnostic starts it differently: it maximises the pixel clock, writes `0x0001` to the config register, turns the video timing off by writing 0 to the display control register, tests the SRAM, and later writes timing by token. Each token loads its tables then writes register `0x1e` with `0x1e`. A model must accept both orders.

## Configuration register

Index `0x1f`. Writers set bit 0 always and bit 1 for a pixel clock under 85 MHz. The diagnostic reads it back and reports each bit.

| Bit | Written by | Read by | Notes |
|---|---|---|---|
| 0 | every writer | the diagnostic prints soft reset when 0 | established |
| 1 | PROM and kernel for pixel clocks under 85 MHz | the diagnostic's text says "fast mode" when set | the two disagree on polarity. The writers' store is established as a store and the diagnostic's message as text; which one matches the chip is unknown, and the writers are followed as a software expectation because every board runs them ([registers](registers.md#register-config)) |
| 2 | no | cursor error: reported as an error when set | |
| 3, 4 | no | display-ID 1 and 2 FIFO underflow: reported as information when set | the header's name is "buffer collision" |
| 5 | no | timing generator FIFO underflow: reported as an error when set | the header's name is "sync error" |
| 7:6 | no | revision; reported as an error when bit 6 is set | |

Whether a write of the config register clears the flags is not known; the diagnostic writes 1 first, then reads them and prints "flag cleared" for zeros. Established for the reads.

## Interrupts

The VC3 is the likely source of the retrace interrupt (inferred; see below). Bit 0 of the display control register enables it, set by the kernel's retrace enable and skipped when a kernel variable suppresses it. The line table drives one vertical-interrupt output pulse per frame at the end of the last field's active lines (software expectation). Whether a two-field format therefore raises one retrace per frame or one per field is unknown, see the unknowns table. That the line table drives it is a software expectation from the shipped timing files ([signals the line table drives](../../software/kernel/display-timing.md#signals-the-line-table-drives)); that this output is what reaches the host interface as the retrace interrupt, and on which edge, is inferred from the sibling Newport video controller's interrupt enable in the same bit position. The kernel's side is in [the retrace interrupt](../../software/kernel/hq4-host-interface.md#retrace-interrupt). No acknowledge write is known.

The diagnostic's cursor position test and frame waits poll the line counter at index `0x0b` instead of using the interrupt. Software expectation.

## DMA

Not a bus master. On HQ4 boards the diagnostic can load VC3 SRAM through the host interface's display-bus DMA, using a control word for device 8 with select 3 (`(8 << 6) | (3 << 3) | (1 << 2) | 2`; the field meanings are inferred). The engine is part of the [host interface](../../software/kernel/hq4-host-interface.md).

## Display control register

The register-by-bit table, with who sets each bit and the genlock bits 5 and 6, is [VC3 display control, as the software uses it](../mgras/video-sync.md#13-vc3-display-control-as-the-software-uses-it). Unresolved there and here: what bits 1 to 4 and 7 do inside the chip beyond their names, and whether bits 5 and 6 (sync output, genlock) have a status counterpart, because the kernel never reads the register and the diagnostic reads it back only to print what it wrote.

## Error behaviour

No source names an error interrupt from the chip. Software finds faults by reading back: the diagnostic's register test stops the timing, then writes walking-one and walking-zero patterns to each of registers 0 to `0x13` in turn (cursor control and display control are excluded) and requires each to read back exactly, including the line counter and the cursor mirrors, which hold the written value while timing is stopped. The SRAM tests run over word addresses 0 to 8191 with the mask `0x7ffe` for the address-bus walk: a walking address test with inverted data, a data-bus walk at address 0, an address-uniqueness pass with the address and then its complement, and six rotating patterns. A register whose reads do not return what was written fails the board. The config flags above are the only hardware-reported errors. Established for the diagnostic's code.

The cursor position test writes X then Y (Y last), waits two frames at each of a grid of positions, and requires register `0x0e` (current cursor X) and register 3 (cursor Y) to read back the values written.

## Timing and ordering

- At first bring-up nothing stops the video timing before the line and frame tables load: the display control register is written only after them. The diagnostic, by contrast, writes zero to display control before every register and SRAM test. Whether the chip tolerates table writes while running is unknown. Established for the order.
- SRAM stores in a burst: the address is written once; the diagnostic's loaders sometimes write it again and read back to verify. Established.
- Cursor: control register 0 first, then the glyph, then the entry point, then position. The diagnostic writes Y last and says so in a comment. Established.
- Retrace-ordered updates (XMAP buffer select, DID frame table swaps) wait for the line counter to read 0 and then act; the counter must pass at least 200 and wrap each frame, which a model must provide ([what the diagnostic tests](../mgras/video-sync.md#42-what-each-step-needs-of-the-video-side)).
- Software expectation: reads of a register follow a write only after the write has drained from the display-bus FIFO; the diagnostic polls the fill counter.

## Revision differences

Bits 7:6 of the config register are the revision. The kernel prints it as letters from A. The diagnostic tests only bit 6 (and never bit 7), so values 0 and 2 pass. Every owner capture in the [captured-values table](../mgras/board-identity.md#captured-values) prints VC3 revision A (inferred, from posted `gfxinfo` output, not from a chip read). Other revisions of the chip are not recorded anywhere held. Established for the check, unknown for the differences.

## Software expectations

- **PROM and kernel:** as the bring-up sequence above, plus the cursor at the position arithmetic on [the cursor page](cursor-and-did.md#cursor), the display-ID tables for every window the kernel and X server create, and the retrace interrupt.
- **X server:** loads cursor glyphs and display-ID run lists. Traced from a 6.5.30 desktop session on a model, which is a guest-intent trace and not hardware: the main planes use a table that gives window ID 1 the whole screen on the login greeter; RGB windows take ID 9, whose main mode is `0x7a4`; the overlay table, entry point register 5, is rewritten with ID 1 over a menu's rectangle when a menu is posted (a run word `0x0d41` is column 106 and ID 1 from row 37) and with ID 2 for a window-manager popup, and a popup's removal restores ID 0. Software expectation.
- **OpenBSD:** writes `0x1d000100` to the indexed port, which sets cursor logic on and display off, hiding the cursor, and nothing else of the VC3. **Linux:** no mainline kernel driver for this board was found. The X.Org `impact` driver 0.2.0 (user space) uses the same access rules as above (index byte at `+0x08`, indexed write `(register << 24) | (value << 8)` at `+0x38`, read at `+0xb0`, SRAM port `+0x190`) and names the display control bits: 0 interrupt enable, 1 display enable (its comment says "blackout"), 2 video timing enable, 3 display-ID function enable, with cursor enable as bit 0 of register `0x1d`. Those names are carried over from the older VC2 controller, so they are software expectations for this chip. The driver's header notes that the VC2 header's config register number (`0x20`) is wrong and the register is `0x1f`. Its backup and restore reads and rewrites registers 0 to the size of its save table. It never changes the screen blanking (the code is commented out). The VC2 console driver for the earlier Indigo2 video controller uses +31 for Y and +29 (or +21 on one board revision) for X, consistent with the cursor offset here.

## Errata and driver workarounds

None are noted in the source for the VC3 itself. Items a model should know:

- The writers and the diagnostic disagree on the polarity of config bit 1.
- The overlay display-ID frame table is at `0x93e` in the kernel and PROM and appears at `0x901` in the X server's traced writes; both fit a table sized by the line count, one word per line plus an end marker, placed after the main table (inferred).
- A field-interleaved format changes the cursor Y mapping (unknown, [cursor page](cursor-and-did.md#still-unknown-and-what-would-settle-it)).
- The diagnostic corrupts the bus with a dummy write before each read-back, so a model must not return stale data for a read that follows a write to a different register.

## Board wiring

- Display-bus device 8; control word `0x210a`; window at `0x072000` (Octane, Origin) or `0x062000` (Indigo2).
- A board-level reset line from bit 5 of the board configuration word.
- The VC3 drives the DAC's blank and sync and the XMAP's display-ID (window ID) input, and takes its dot clock from the DAC's PLL at half the pixel clock (inferred from the timing files; the pixel-clock doubler chip on device 1 is not understood). The signal names `VINT_N` and the pin it sits on come from the sibling analogy and are not established.
- The back end around the VC3 is, per the OCTANE Technical Report (Silicon Graphics, 1997, section 4.2.6, page 4-11): the VC3 timing generator, two VIO1 video interface ASICs (one per colour map, with a bus for an optional video, compression or flat-panel board), two colour maps, one RAMDAC and a 13W3 connector. The VIO1 is not otherwise described in anything held here.
- Genlock is requested through bits 5 and 6 of the display control register and through the board configuration word ([video and sync hooks](../mgras/video-sync.md#12-the-genlock-request)).
- SRAM size: the diagnostic's memory tests cover 8192 halfwords, its address-bus test masks addresses with `0x7ffe` (named "last 16 bit entry" in its constants), and the header calls 32768 the chip's capacity (four banks of 8192, the size of the Newport VC2's RAM it descends from); the registers file records the readings and [the cursor page](cursor-and-did.md#line-table-entries-frame-tables-and-the-cursor-map-read-from-the-657-diagnostic) the evidence.

## Still unknown

| Unknown | What would settle it |
|---|---|
| Power-on state of registers and SRAM | A read before the PROM writes them, or the chip description |
| Whether a config register write clears the underflow flags | A write of 1 followed by a read after an underflow, on a board |
| What display control bits 1 to 4 and 7 do inside the chip | The chip description, or writes of each bit on a board with the effect observed |
| Whether display control bits 5 and 6 have a status counterpart | A read of registers `0x1e` and `0x1f` with a reference connected and removed, on a board; plan in [video and sync hooks](../mgras/video-sync.md) |
| Which VC3 output is the retrace interrupt and its edge | The VC3 and host interface descriptions, or a capture of the pending bit with a two-field format loaded |
| Whether a retrace is raised once or twice per frame for the two-field formats | The same capture |
| Revisions other than A | A second board's config register read |
