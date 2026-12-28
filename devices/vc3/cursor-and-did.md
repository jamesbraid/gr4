# VC3 cursor, display-ID tables and window IDs

How the shipped software programs the VC3 hardware cursor and the display-ID (DID) tables that tell the pixel path which window format each screen pixel uses, and how window and clip IDs are given out. Register numbers, ports and SRAM constants are in [registers.md](registers.md).

## Sources and grades

- IRIX 6.5.7, the PROM graphics library's init module (`MgrasInitVC3`, `MgrasSetVC3Timing`, `MgrasInitCursor`, `MgrasInitXMAP`), the PROM and kernel library; the numeric values of its `VC3_*` constants are not in the tree and come from [registers.toml](registers.toml).
- 6.5.0 kernel object `usr/cpu/sysgen/IP28boot/mgras_retrace.o` (`MgrasPositionCursor`, `0x1598`).
- 6.5.0 X server `usr/lib/X11/dyDDX/impactpc.so`, decompiled routines under `software/xsgi/decomp/` (`mgrasInstallCursor`, `mgrasCursorOn`, `mgrasInitDIDState`, `mgrasNeedCID`, `FindFreeCID`), read for constants and calls only.

Established means a store or constant read in the source or an object. Inferred is a reading of what those say.

## Cursor

The glyph is 256 bytes (128 sixteen-bit SRAM words) at SRAM word `0x400` (`SRAM_CURS_GLYPH`): two planes of 128 bytes, plane 0 first. Each plane is 32 rows of four bytes, a 32-pixel row. The PROM's pointer fills the first two bytes of 16 rows (a 16 by 16 shape in the top left) and leaves the rest zero, so the field is 32 by 32 with two bits per pixel. **Established** for the layout the PROM and X server load; that plane 0 and plane 1 are the shape and the outline (the source names the buffers `ptr` and `ptr_ol`) is inferred. The 64 by 64 glyph the constants allow (control bit 3, glyph aligned to 256 words) is not used by any shipped code read.

Programming order, as the PROM does it (`MgrasInitCursor`, **established**):

1. Write `0` to the cursor control register (`0x1d`): cursor off.
2. Load the 128 words into SRAM at `0x400` through the ram port.
3. Write the cursor entry point (register 1) with `0x400`, and the position registers (2 and 3) with `0`.
4. Load eight colours into the colour map at the cursor's index base (the base constant is not held) and set the XMAP configuration word.
5. Write `3` to the control register (function enable, bit 0, and display enable, bit 1). The hosted build of the same routine leaves the cursor off and the X server turns it on.

The X server (`mgrasInstallCursor`, **established** from the decompiled stores): clear bits 1:0 of its saved control word and write it to register `0x1d`; load the 128 words at `0x400`; wait for display-bus room (low five bits of `0x070100` clear, the Indigo2 address of the room field; `0x020100` on Octane per [video and sync hooks](../mgras/video-sync.md)); write register 1 with `0x0400` (the packed store `0x01040000`); write the saved control word back. After the load, when a per-screen flag is set, it polls register `0x0b` (the vertical line count) until it reads 0 before it writes the entry point, so the switch happens at the top of the frame (inferred from the register's name). `mgrasCursorOn` only sets or clears bits 1:0 of the saved word and writes it. Each register write is one 32-bit store of `(register << 24) | (value << 8)` to the index-data port (`0x062038` on the Indigo2 board map used by this object).

Position (`MgrasPositionCursor`, **established**): under the board mutex, wait until the display-bus room field is below 5, then store register 2 with `x - hotspot_x + 31` and register 3 with `y - hotspot_y + 31`, in that order; the hot-spot words are at +392 and +396 of the kernel's board record, and the arguments are saved at +400 and +404. So `CURS_HOTSPOT_OFFSET` (31) is the amount the kernel adds to both axes, **established**. When the multi-channel option runs one of its formats the y value is first remapped; see [the routines](#routines-behind-the-cursor-and-the-tables).

## Display-ID tables

The PROM builds the tables in `MgrasInitVC3`, after the timing tables are loaded (**established**):

- Two sets, one per display-ID entry point: the main set (entry point register `0x04`, set by `MgrasSetVC3Timing` to the main frame table's SRAM base) and the overlay set (register `0x05`). SRAM starts: main frame table `0x500`, room `0x43e` words for each frame table; the line tables fill the SRAM above them, to word `0x8000` (the constants in [registers.md](registers.md)). The X server sizes the frame tables from the screen height instead ([layout](#the-x-servers-sram-layout)).
- A frame table has one 16-bit entry per scanline of the timing format (its line count): the SRAM address of that scanline's line table. The entry after the last line is `0xffff`, the end marker. The PROM points every line at one shared line table.
- A line table is a list of 16-bit entries. The PROM's is `{0x0000, 0x7ff << 5}`: DID 0 from x = 0, then an end-of-line entry. The source comment reads the second as the end-of-line flag shifted left by 5, so the entry is the x position in bits 15:5 and the window ID in bits 4:0 (**inferred** from that comment and from 32 main IDs fitting five bits; x = `0x7ff` ends the line).
- `MgrasSetVC3Timing` prepares the display control value with video, both DID enables and blackout (bits 2, 3, 4 and 1) and the interlace and genlock bits from the format; enabling the video timing writes it to register `0x1e`.

A second window format on the screen therefore needs three things. A free ID: the XMAP holds a main-mode word for each of 32 main IDs and 8 overlay IDs, which the PROM programs in two loops (`MgrasInitXMAP`: all 32 to 12-bit RGB, all 8 overlay IDs off), and the X server's per-screen ID state expects 40 entries and prints a mismatch otherwise (`mgrasInitDIDState`, bound `0x28`; **established**). That ID's XMAP main-mode word set to the new pixel format (`mgras_xmapSetMainMode`; the word's fields are in [devices/cmap](../cmap/registers.md)). And line tables: for each scanline where the window appears, a line table that switches to the ID at the window's left edge and back at its right, with the frame table entry for that scanline pointing at it. The X server loads them in `vc3LoadDIDTable` (below), which reports "Too many transitions in line table" when all the line tables together exceed their SRAM area; it has no per-line limit.

## Window IDs and clip IDs

- **Window (display) IDs.** Reserved ID 0 is the default; the X server reserves IDs through `rrmSetReservedDID`, sets a window's through `SetDIDMode` and takes its colour-map value from `cmapDID`. Which ID a window gets is server policy: the VC3 only follows the tables.
- **Clip-ID plane.** There is one clip-ID plane for the whole screen, two bits per pixel, so IDs 1 to 3 (0 is "no clip"). A window gets an ID when its visible region needs more rectangles than the four screen masks of the raster engine hold: `FindFreeCID` hands out the ID, `mgrasNeedCID` decides the need, `mgrasDrawCID` paints the region with the ID. The details of the fill and of the match word the kernel gives GL windows are in [PP1.h](../pp1/PP1.h) ("Clip IDs"). **Inferred** from the X server's calls and the PP1 fill mode it writes; where the IDs live in the RDRAM is unknown.

## Line-table entries, frame tables and the cursor map, read from the 6.5.7 diagnostic

The diagnostic loads its own display-ID test tables, which show the encodings the PROM's one-entry tables only hint at. Read in our own words from the diagnostic's VC3 test data and its hardware header; no file names.

- **Line-table entry.** A 16-bit word: pixel x in bits 15:5 (11 bits) and display ID in bits 4:0 (5 bits, 0 to 31). The entry means "from pixel x on, use this ID". The diagnostic's tables run `0x0000, 0x0501, 0x0a02, ... 0x9b1f, 0xa020`: ID n starts at x = 40 n (0x0501 is x 40, ID 1; 0x9b1f is x 1240, ID 31). Entries are in increasing x. A table ends with `0xffff` (x 2047, ID 31); the PROM instead ends with `0x7ff << 5` (x 2047, ID 0). Both are established as written values. The X server's loader ends every line table with `0xffe0`, the PROM's value (established). The two terminators share only x = `0x7ff`, so the column alone ends the line, whatever the ID bits (inferred).
- **Frame-table entry.** A 16-bit SRAM word address of the line table for that scanline; the table ends with `0xffff`. The diagnostic alternates two line tables by line parity (`0x0c00` for even, `0x0d00` for odd lines) and uses a single table for every line of its overlay frame. So several scanlines can share one line table, and an entry is an address, not an index. **Established.**
- **Several IDs on one line.** The diagnostic's video test has `{0x001f, 0x2800, 0x781f, 0xffff}`: ID 31 from x = 0, ID 0 from x = 320, ID 31 from x = 960. The X server has no per-line limit of its own; the diagnostic's longest line has 34 entries including the end marker. A hardware limit is unknown.
- **SRAM map of the diagnostic's header.** Video line tables at 0 (768 words), video frame tables at `0x380` (128 words), cursor glyph at `0x400`, display-ID frame table 1 at `0x500` and table 2 after it (1086 words each, HDTV size), then two line-table areas ending at a constant `0x8000` with the comment "7K entries for each buffer". The two areas run from the end of the frame tables to `0x8000`, so SRAM holds 32768 entries (inferred). The diagnostic's memory tests cover only entries 0 to 8191, but its own display-ID set uses frame tables at `0x800` and `0x2000` and line tables at `0xc00` and `0x2400`, and the X server's layout below needs the upper half.
- **Cursor control bits.** Bit 0 enable function and bit 1 enable display, both established as used. Bit 2 crosshair and bit 3 64 by 64 glyph are named in the header and never written to the chip by any code read, so inferred. Position offset 31 on both axes is established.
- **A 64 by 64 glyph does not fit this layout.** Two bits a pixel for 64 by 64 is 512 words; at `0x400` it runs to `0x5ff` and covers the display-ID frame table that starts at `0x500`. Only the 32 by 32 glyph (128 words) is usable beside the display-ID tables, which is what every shipped writer uses. **Inferred** from the two constants.
- **Cursor colours.** The PROM loads eight colour-map entries starting at the colour-map index `MGRAS_CURSOR_CMAP_MSB << 2` (a constant not held, so the base index stays unknown). Its null cursor is loaded at `0x400`, entry point `0x400`, position (0, 0); the kernel's clear routine uses position (640, 512). **Established** as the calls.
- **Window IDs and clip IDs.** The clip-ID rules, including what `mgrasNeedCID` decides, are decoded in [clip-and-window-ids.md](../../software/xsgi/clip-and-window-ids.md).

## The X server's SRAM layout

`vc3Init` (0x5e366e20 in the 6.5.0 `impactpc.so`) lays the display-ID tables out from the screen height H (**established** as arithmetic and loads; addresses are 16-bit entry numbers):

| Area | Start |
|---|---|
| main frame table | `0x500` |
| overlay frame table | `0x500 + H + 1` |
| main line tables | `b = 0x500 + 2 (H + 1)` |
| overlay line tables | `b + (0x8000 - b) / 2`, ending at `0x8000` |

For H = 1024 the overlay frame table is at `0x901`, where the traced desktop session writes it, and the PROM and kernel's `0x93e` is the same layout sized for 1085 lines. The overlay line tables start above entry 18000, so an SRAM smaller than 32768 entries would wrap them onto the main frame table.

## Routines behind the cursor and the tables

- `MgrasPositionCursor` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_retrace.o)` at 0x14cc.
  **Established.** Takes the board and a screen position x, y, saves them at +400 and +404 and writes register 2 with `x - hot x (+392) + 31`, then register 3 with `y - hot y (+396) + 31`. It takes the board spin lock at +2396 and waits until the halved display-bus fill count (+0x20100) is below 7. One case changes y first: the board word at +1872, which the multi-channel option's download stores (inferred), equals 16 and y is below the timing record's line count H (+8). Then the frame is two halves of H/2 lines; with `h = y / (H/2)` and `r = y mod (H/2)`, y becomes `2r + h`, or `4 (r / 2) + 2h` when bit 2 of the record's flag word is set, so the two halves are interleaved by line or by line pair. A model needs none of this: the registers already hold the remapped value.

- `MgrasPositionCursor` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_retrace.o)` at 0x14cc.
  **Established.** The Origin build writes registers 2 and 3 with the IP30 arithmetic and the same remap, but reads the multi-channel format word at +1908 and takes its spin lock at +2436.

- `MgrasPositionCursor` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_retrace.o)` at 0x14cc.
  **Established.** The 6.5.22 Octane build holds the mutex at +2376 (`mutex_lock` priority 25) around the same spin lock, wait, remap on the word at +1872 equal to 16, and two cursor position stores through +0x72038.

- `MgrasPositionCursor` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_retrace.o)` at 0x14cc.
  **Established.** The 6.5.22 Origin build takes a mutex at +2416 and a spin lock at +2436, tests the format word at +1908 for 16, and positions the cursor with x before y.

- `MgrasPositionCursor` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_retrace.o)` at 0x16ac.
  **Established.** The Indigo2 build holds only the mutex, waits for a halved fill count below 5 at +0x70100, tests the word at +1864 for 16 and stores both positions through +0x62038.

- `vc3LoadDIDTable` in `usr/lib/X11/dyDDX/impactpc.so` at 0x5e36772c.
  **Inferred.** Takes the screen, a main-or-overlay flag and an array of 12-byte region records indexed by display ID. It cuts the regions into bands of scanlines with the same boxes, builds one line table per band (words `x1 << 5 | ID` in x order, ended by `0xffe0`), points every scanline of the band at it and ends the frame table with `0xffff`. Main uses the frame and line addresses at +88 and +92 of the screen record, overlay +90 and +94. Each line-table area is double-buffered in two halves: a bit at +76 picks the half not last written, and the line tables are loaded before the frame table. The frame table stays in screen-line order. When bit 3 of that word is set, the two line parities are copied separately, each with its own signed 11-bit line offset (+136), and a mode word at +220 of the screen's device record can shift the entries by a line offset. If the tables need more words than the area (+96) holds, it logs "Too many transitions in line table".

- `cmapDID` in `usr/lib/X11/dyDDX/impactpc.so` at 0x5e38fed8.
  **Inferred.** Returns the display-ID value for a drawable's colour map. It takes the window's colour map (from the nearest window that has one; none for an input-only window) and looks it up. If that colour map has a slot, numbered in its private word at +0x44, the result is the word at +0x10 of that slot's 28-byte record in the screen's table at +0x74. Otherwise it is the first word of the 20-byte record for the window's visual in the table at +0x58.

- `FindFreeCID` in `usr/lib/X11/dyDDX/impactpc.so` at 0x5e38efc0.
  **Inferred.** Gives a window a clip ID, kept at +0x18 of its private record. The screen record holds the ID count at +4 and one 28-byte record per ID at +0x94: the window list at +0 and +4, flags at +8 (bit 0 reserved, bit 1 used, bit 2 shared), a class at +0xa and a window count at +0xc. When the screen's test at +0x5c says the window needs none, its ID is set to the count. Otherwise a window with no ID, or a shared one, takes an unused unreserved record of its class. Failing that the server frees a record, preferring one whose first window's halfwords at +4 and +6 differ and otherwise going round IDs 1 to count - 1 (+0x88): it moves that record's first window to ID 0 after calling the screen function at +0x20, then takes the record. ID 0 is the pool for windows without their own.

- `mgrasCursorOn` in `usr/lib/X11/dyDDX/impactpc.so` at 0x5e49a700.
  **Established.** Takes a flag and the screen, sets (flag nonzero) or clears bits 1:0 of the cursor control word saved at +68 of the screen's private record, and writes the result to register `0x1d` with one indexed store at +0x62038 from the board base.

- `mgrasNeedCID` in `usr/lib/X11/dyDDX/impactpc.so` at 0x5e4a4f3c.
  **Established** as control flow. Decides whether a window needs a clip ID from the number n of boxes in its clip list: none for n below 2, always for n above 16, and between those by building a second region and counting its boxes ([the decode](../../software/xsgi/clip-and-window-ids.md#gl-windows-the-kernels-four-masks-and-the-clip-id-fallback)).

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| Which plane of the glyph is the shape | Draw a glyph with one plane set on a board, or a model run |
| The colour-map index the PROM uses for the cursor, and its eight colours (a model takes the base from the XMAP configuration word) | The PROM graphics library's `MgrasInitCursor` disassembled |
| Whether the chip limits the entries on one line | The chip description, or a line table longer than 34 entries on a board |
