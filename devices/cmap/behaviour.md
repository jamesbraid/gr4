# CMAP colour map behaviour

What a driver or a model of the two colour map chips (CMAP0 and CMAP1) has to know beyond the port list in [registers.md](registers.md): how the palette is addressed, what the shipped software does around every palette write, and what it checks. The DAC and the XMAP window router that sit on the same display bus are on [DAC and XMAP behaviour](dac-and-xmap.md).

## Sources and grades

- The IRIX 6.5.7 standalone graphics diagnostic (palette, address and revision tests) and the PROM graphics library's board initialisation, read as source. Routine names are used as locators only.
- The IRIX 6.5.22 and 6.5.30 kernel objects (`mgras.a` for IP27, IP28 and IP30), by disassembly, and [default video bring-up](../../software/kernel/default-video-bringup.md).
- The IP30 PROM image "SGI Version 6.5 Rev 4.9 IP30 Jan 20, 2004" (sha256 `ee4722ca6f9b821ffadf156346c4d69bf5be71fc4b911cee75e36a1f51a49972`; addresses below are file offsets), by disassembly.
- Established is used only for what the shipped source or binary does (a store, a load, a constant, a comment). What that implies for the chip is a software expectation: no chip manual for the CMAP is held and nothing was measured, so no hardware behaviour here rests on a datasheet or a capture. Inferred is a reading of those expectations.

## Palette addressing and the entry counter

Each chip holds 8192 entries of three bytes (red, green, blue). A write needs an entry address first, then colour data.

- **Address.** The 13-bit entry number goes in through the address port, which is two bytes on the wire: the low byte first, into the low-address port (`0x08` in the window), then the high byte into the high-address port (`0x88`). The 16-bit port at `0x30` does both in one store: its select is the low-address port's with the select-increment bit set, so the first byte on the wire lands in the low-address port and the second in the high-address port. Software therefore stores the entry number byte-swapped as a 16-bit value (low byte in the high half of the halfword, which a big-endian store puts on the wire first). The register fields in [registers.md](registers.md) describe the entry number as the chip sees it, not the halfword software stores. Established for the stores and the swap. Every loader uses the 16-bit port at `0x30`: the PROM library's and the diagnostic's address macros, and `MgrasSetColors` in the 6.5.22 kernel objects for IP27, IP28 and IP30 and the 6.5.30 ones for IP27 and IP30. No store to `0x08` or `0x88` was found in the diagnostic, the library source, those kernel objects or the IP30 PROM (searched for byte stores at those offsets of the broadcast and per-chip windows, from the board base), so the byte-form ports are defined by the header and unused by shipped software. Established for what was searched.
- **Data.** The palette port is a three-byte access. The first byte on the wire is red, then green, then blue, so a 32-bit store of `0xRRGGBB00` loads one entry. Software expectation (every working-board load in the source does this).
- **Counter.** After an entry's colour is written, the entry counter steps. The diagnostic writes all 8192 entries after one address write and checks them all, so the counter is 13 bits wide and carries across every 256-entry boundary. A comment in the diagnostic says it wraps to 0 after entry 8191. Software expectation (the diagnostic's comment and its passing pattern tests; no measurement).
- **Broadcast.** The broadcast window writes both chips in one access. Reads go to one chip's own window. A pattern written through the broadcast window is read back from each chip separately. Software expectation.

Reconciling the datasheet: the Origami raster-display datasheet (`docs/datasheets/mgras-raster-display.md` in the Origami repository, a note from another project) describes the address register as a map number in bits 4:0 and a first entry in bits 15:8, with a counter that wraps inside the 256-entry map. The layout is the byte-swapped entry number seen from the other side (map number = entry bits 12:8), so it agrees. The wrap inside a map does not: the diagnostic's whole-palette write-then-read passes only if the counter carries into the map number. The datasheet's rule was exercised for 32 writes at most, and the diagnostic is the stronger evidence, so this page takes the 13-bit carry as the software expectation. A sequence that crosses a map boundary after one address write would settle it on a board.

## Which entries a pixel selects

Colour-index pixels come out of the XMAP as an index of up to 8 bits plus a map number taken from the window's mode word: bits 9:5 of the main mode (map number times 256 is the first entry), bits 7:3 of the overlay mode. Inferred from the X server's mode-word routine and the diagnostic. The server's colour-map group table and the resulting mode words are under [main mode words and the colour map groups](dac-and-xmap.md#main-mode-words-and-the-colour-map-groups).

## Reset values

No source states a power-on value for any CMAP port or palette entry, and the software never relies on one: the first CMAP write after power-up is the command byte, then the palette is loaded in full. Unknown for the colour map chips and the XMAP: would be settled by a read of the ports before the PROM writes them, or by the chip data sheet, which is not held. The DAC's power-on state is stated by its data sheet and is in [DAC power-on state and palette access](dac-and-xmap.md#dac-power-on-state-and-palette-access-data-sheet).

- The library writes `0x03` to the command port before the palette is loaded. The diagnostic's debug text calls it enabling the timing pipes and the library calls it unmasking them. The shipped IP28 and IP30 kernels and the IP30 PROM write `0x01` there during VC3 set-up and before the palette load, and `0x03` only at unblank; the IP27 kernel writes `0x03` at both places. So the palette loads with bit 1 clear or set, and a load does not depend on it. Established for the stores (IP30 PROM `0x3cd50` and `0x3d058`, IP30 `MgrasInitCMAP` at `0x3020`).
- Flat-panel builds of the library clear one bit, named reset 1, of that value. The 6.5.22 IP28 and IP30 kernels and the 6.5.30 IP30 one store the same two values to the broadcast window's command port (`0x070d88` on Octane): 1 when the screen is blanked and 3 when it is unblanked (the blank routine's two stores, 6.5.22 IP30 `MgrasBlankScreen` at `0x9f9c` and `0x9ff0`). With the library's rule (the unmask value 3 with reset 1 cleared) that makes reset 1 bit 1. Established for the stores; that the named bit is bit 1 is inferred from the arithmetic. What bit 1 does inside the chip, and why a flat-panel build holds it clear while blanked, is unknown: no shipped code reads the port back (the diagnostic's read macro for it has no callers and no kernel load from the port was found), so the value a read returns is unknown too.
- The revision port is read-only and depends on the part.

## Bring-up sequence

As the shipped kernel runs it, in `MgrasInitRasterBackend` order (the full order is in [default video bring-up](../../software/kernel/default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets)):

1. The display-bus control words for devices 3, 4 and 5 are stored (`0x108c` each) when the board is first set up. Established.
2. `MgrasInitVC3` writes the command byte to the broadcast window: `0x03` on IP27, `0x01` on IP28 and IP30.
3. The XMAP is configured before any palette load. The library comments that the XMAP has to be set up before the CMAP can be loaded. Established as a comment.
4. `MgrasInitCMAP` writes the command byte again (same values) and loads a grey ramp, entry n taking the value `n & 0xff` in all three bytes, through the broadcast window with `MgrasSetColors` (below). Established.
5. Screen unblank follows in `MgrasBlankScreen`: the DAC pixel mask, and on IP28 and IP30 command byte `0x03` ([DAC and XMAP behaviour](dac-and-xmap.md#blanking)).

The PROM library and the IP30 PROM run the same ramp load with a tighter rhythm than the 6.5.22 kernel: they release and force blanking around every 16 entries and write the address before every entry. Established for the library source and the PROM (`0x3d0a0` to `0x3d1d0`).

The diagnostic's loaders and the kernel set the address once per run of writes and rely on the counter for the rest, which the PROM's per-entry address writes do not. Both orders are software expectations that work on boards, so the counter really does step on a write.

## Routines and programs

Addresses are IP30 6.5.22 `mgras_init.o` unless said; the IP27 and IP28 builds do the same work except where an entry says.

- `MgrasInitRasterBackend`, at 0x14a8.
  Brings up the display side after microcode load: DAC first, then raster and RDRAM synchronisation, video timing,
  the VC3, the XMAP, raster state, the palette load and last the unblank. IP27 and IP30 then probe the monitor over
  i2c and check its DDC data, 2 steps the IP28 build leaves out, established from the call relocations.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `MgrasInitVC3`, at 0x28e8.
  Fills the video controller's display-ID tables in SRAM, clears the cursor, writes register `0x1d` with `0xfffc`,
  and ends with the colour map command byte at `+0x070d88` (Indigo2 `+0x060d88`): 1 on IP28 and IP30, 3 on IP27, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `MgrasInitCMAP`, at 0x3020.
  Waits for the display-bus FIFO, stores the command byte (1 on IP28 and IP30, 3 on IP27) and asks the palette
  loader for 8192 entries with no source array and the colour flag 1, which writes the grey ramp, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `MgrasSetColors`, at 0x30b8.
  The kernel's palette loader (the textport has its own smaller writer). It takes a count and an array of 6-byte
  records (entry halfword, then red, green and blue bytes), or builds a ramp when the array is null. A zero colour
  flag turns each record grey as `(299 R + 587 G + 114 B) / 1000`. It writes the swapped entry number only when the
  next record is not the previous entry plus one. Every 32 entries it releases the forced blanking through the XMAP
  top-of-scan word, waits for status bit 3, writes the address twice and forces blanking again, dropping the
  caller's spinlock during that wait. On IP28 it waits on the display-bus FIFO after 6 writes, not 8, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `MgrasBlankScreen`, at 0x9ee0.
  Writes DAC pixel mask 0 to blank or `0xff` to unblank. IP28 and IP30 also store command byte 1 or 3 and switch a
  detected flat panel off or on; IP27 stops after the DAC, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `main` in `gfxinit` at 0x10005888.
  The user-space loader of 6.5.30. It opens the graphics device and forks one worker per board,
  using `ioctl`, `malloc` and `waitpid`; its own body makes no store into a colour map window, so the palette stays
  as the kernel loaded it, established from its call list.
  Builds: `6.5.30/usr/gfx/gfxinit`.
- `main` in `6.5.22/usr/gfx/gfxinit`, at 0x10005874.
  Older loader with the same outline: `openlog`, `open` of the graphics device, an `ioctl` query, per-board tables from
  `malloc` and a `waitpid` loop over forked workers; the palette is never touched from here, established from its calls.
- `main` of the geometry-engine dumper `ge11dump.HQ3` at 0x403cf0.
  Takes the pipe, then dumps geometry-engine state twice around a diagnostic scan; none of the routines among its 18
  calls is a palette routine, so it has no colour map work of its own, established from its call list.

## Binaries read for the palette

| Binary | What it does to the colour maps |
|---|---|
| `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)` | Established: Origin kernel; command byte 3 from `+0x070d88` in set-up and load, no flat-panel switch (load at 0x30bc). |
| `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)` | Established: Indigo2 kernel; device window base `+0x060000`, command byte 1 until unblank (load at 0x2a94). |
| `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)` | Established: Octane kernel; holds the command byte at 1 through bring-up, writing `+0x070d88`, and switches a detected panel (load at 0x3020). |
| `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)` | Established: base 6.5.0 Indigo2 kernel; the same stores as 6.5.22, ramp load entered at 0x23cc with status bit 3 polled. |
| `6.5.30/usr/gfx/gfxinit` | Established: user loader of 6.5.30; same outline, `waitpid` over forked workers, no colour map store in its main routine at 0x10005888. |
| `6.5.22/usr/gfx/gfxinit` | Established: user loader of 6.5.22; no colour map store in its main routine at 0x10005874, whose calls include `waitpid` and `ioctl`. |
| `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` | Established: geometry-engine diagnostic; its main routine at 0x403cf0 takes the pipe with `hw_acquire_pipe` and loads no palette entry. |

## Ordering rules and workarounds

The workarounds are established as code and comments in the library and diagnostic; the causes are the authors' words about the chip, so as hardware behaviour they are software expectations, not independently confirmed.

- **Address loss.** The address is lost at random when the bus turns from writing to reading or the reverse, so loaders write it twice every time they check the FIFO and before every run.
- **First read after a write.** It is not guaranteed. Read-back sets the address to entry 8191, reads one entry and discards it, and only then starts at the entry wanted.
- **Diagnostic read mode.** On revision 2.0 parts, read-back writes 0 to the reserved port (the last select) before reading and reads that port once afterwards to leave the mode. The source labels the code as for 2.0 parts only; whether 2.0 means revision value 2 is inferred from the revision check below. What the mode does inside the chip is unknown.
- **Read addressing.** Read-back sets the address before every entry and the source says not to use the incrementing mode, so a read does not reliably step the counter. Inferred from the comment.
- **Blanking during palette traffic.** The diagnostic and the library force bit 14 of the XMAP top-of-scan word (index 4, value `0x3ff | 1 << 14`) while writing the palette, with the comment that this prevents the colour map FIFO from being updated (a chip bug), and write `0x3ff` to release it so the FIFO drains. The diagnostic's own comment on the force call says "disable cblank", the library says "force CBlank high": the polarity of the signal is not settled here, the bit position and values are.
- **FIFO wait.** The library, the shipped kernels (IP27, IP28, IP30) and the IP30 PROM wait until bit 3 of the status port is set between runs. Only the diagnostic's Octane build defines its own wait, until bit 2 is clear on both chips. They read as FIFO-ready and FIFO-busy respectively (inferred). The wait comes every 32 entries in the kernel and the diagnostic, every 16 in the library and PROM. A model that answers `0x08` satisfies all of them.
- **Revision F.** From revision 4 the diagnostic skips the blanking toggle around writes and instead waits for the display-bus FIFO to empty before every 64th write. Older revisions get the toggle.

## Revision differences

- The revision ports carry other board straps above bit 3: monitor ID on chip 0, RA revision and the video-option bit on chip 1 ([display-bus identity bytes](../mgras/video-sync.md#6-dac-access-screen-blanking-and-the-identity-checks), [board identity](../mgras/board-identity.md)).
- The low three bits of the revision port are the revision. 2, 3 and 4 are D, E and F. The kernel prints letters (0 is A, otherwise value plus 1 letters after A, so 1 is C, 2 is D, 3 is E and 4 is F); see [revision codes](../mgras/board-identity.md#revision-codes).
- The diagnostic reads each chip separately (Octane: `0x071308` and `0x071708`), fails a chip below 2 and warns when either is above 4. It never compares the two chips with each other, so two different accepted revisions pass; the text of its error says "mismatch" but the test is against the lowest accepted value. Established for the diagnostic's code.
- Behaviour that differs by revision: the diagnostic read mode (2.0 parts), and the revision F write loop above. Nothing else is known to differ.

## Error behaviour

The chip raises nothing. Software finds faults by reading back. The diagnostic compares 24 bits of each entry (mask `0xffffff`) in five tests: address bus (walking addresses with the inverse as data), address uniqueness (entry n holds `~n` in all three bytes), data bus and pattern (six rotating patterns over a chosen range), and revision. Each reports pass or fail per chip; a revision error returns -1 from the check. The chip has no error status bit. Established for the diagnostic.

## Interrupts and DMA

No source or register gives the colour maps an interrupt line, and they are slaves on the display bus. On HQ4 boards a diagnostic can feed it by DMA through a display-bus DMA engine in the host interface (device 3, register select 2, to the broadcast window); that engine is part of the [host interface](../../software/kernel/hq4-host-interface.md), not the chip, and the field meanings of its control word are inferred.

## Board wiring

CMAP0, CMAP1 and the broadcast window are display-bus devices 4, 5 and 3. The window of device n starts at `base + 0x400 * n`, where the base is `0x70000` on Octane and Origin boards and `0x60000` on Indigo2, so the chips sit at `0x71000`, `0x71400` and `0x70c00` on Octane. Each of the three colour map devices has control word `0x108c`, stored at `0x061000 + 8n` on Octane and `0x068000 + 4n` on Indigo2. The other devices have their own words (the DAC `0x1084`, the XMAP `0x318c`; the full list is in [default video bring-up](../../software/kernel/default-video-bringup.md)). The addresses and stores are established as code and software expectations as hardware layout; the field meanings of the control word are inferred. The headers, the bring-up stores and the revision reads at `0x071308` and `0x071708` all put the chips at devices 4 and 5 and the broadcast window at device 3.

The OCTANE Technical Report (Silicon Graphics, 1997; `references/documents/octane-technical-report.pdf`, SHA-256 in [the document index](../../references/documents/INDEX.md)) describes the back end (section 4.2.6, page 4-11, and the data-flow steps 7 to 9, page 4-13). It lists a VC3 display timing generator, two VIO1 video interface ASICs, two colour map ICs, one RAMDAC and one 13W3 connector. Each colour map feeds its own VIO1, and the two VIO1 outputs feed the RAMDAC. The VIO1 also has a bidirectional bus to an optional video, compression or flat-panel board. The report says the colour maps hold a look-up table of raw pixel values and do gamma correction. This is a published description, not a register contract: it names no VIO1 register and this repository has no page for that chip. The "pixel-clock doubler" on device 1 may be related; that is not established.

## Software expectations

- **PROM and kernel.** Load the grey ramp once at start-up, as above, and never read the palette back. Established.
- **X server.** Loads colour maps into per-visual groups: eight 256-entry maps from entry `0x1000` for the desktop visuals, a 4096-entry map at 0, overlay maps at `0x1800` and `0x1e00`. See [main mode words and the colour map groups](dac-and-xmap.md#main-mode-words-and-the-colour-map-groups). Established as the table's content.
- **Diagnostic.** Expects the whole palette to read back as written, through each chip, with the workarounds above. Software expectation.
- **OpenBSD** (`impact(4)`, `impact_setup`) never touches the colour maps: it sets window ID 0 to a 24-bit RGB main mode (`0x7a4`) so pixels bypass the palette ([PROM handoff](../mgras/prom-handoff.md)). The X.Org `impact` driver (user space, version 0.2.0) keeps colours in a software table of 8-bit-per-channel words and programs neither colour map nor DAC; it defines the XMAP offsets this page uses (index at `+0x88`, config `+0x100`, buffer select `+0x180`, main mode `+0x200`, overlay mode `+0x280`, the DIB words `+0x300` and `+0x340`, device 7), which agrees with the layout here. Software expectation. **Linux** has no mainline kernel driver for the board that was found. Neither source says anything about the palette's behaviour.

## Still unknown

| Unknown | What would settle it |
|---|---|
| Power-on contents of every CMAP port and entry | A read of the ports on a board before the PROM writes them, or the chip description |
| What command-port bit 1 (the library's reset 1) does, and whether the port reads back | A write of each bit and a read of the port on a board, or the chip description; no held software reads it |
| What the diagnostic read mode changes | A read-back with and without the mode set on a rev D part |
| Whether a palette read steps the entry counter | A read of two consecutive entries after one address write on a board |
| Entry width (24 bits is inferred from the comparison mask) | A write of 32-bit patterns and a read-back of the unused bits |
