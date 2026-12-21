# MGRAS text drawing and the 8-bit colour-index path

How the shipped IRIX software draws text and fills on an IMPACT board in 8-bit colour-index mode and in the 12-bit-per-component RGB forms: the stores the X server and the kernel text port make, the values, the order, and what the board has to do with them. It answers the glyph, background-colour and 8-bit-pixel questions a Windows NT display driver has to settle before it can accelerate text. The packet framing is in [2d-transactions.md](../../devices/re4/2d-transactions.md) and [hq4-image-write.md](../kernel/hq4-image-write.md); this page adds the X server's own sequences and the colour encodings. Settled facts from earlier pages are cited by gr4 commit: the program-start and no-program grading is at `45d27ad` and `ecd1edf`, the boot-time calls at `a33c43a`.

## Sources and grades

- X server `usr/lib/X11/dyDDX/impactpc.so` of IRIX 6.5.0 (SHA-256 prefix `e501c75dc120a7fe`), read as disassembly of the glyph, draw and image modules under `software/xsgi/asm/`; function addresses are its load addresses: `mgrasImageGlyphBlt` 0x5e361cf4, `mgrasPolyGlyphBlt` 0x5e3702a0, `mgrasPolyGlyphBltTE8` 0x5e37b0d0, `mgrasImageGlyphBltTE6/TE8/TE9` 0x5e49be20, 0x5e49e4b4, 0x5e49cff8, `mgrasPolyGlyphBltTE6/TE9` 0x5e4a0ab8, 0x5e4a1c90, `mgrasPolyFillRectSolid` 0x5e36dc58, `mgrasStippledFillRect` 0x5e3614b0. The 64-bit stores were decoded by tracking the constants that build each packet, then checked against the register offsets in the 6.5.7 diagnostic's hardware header.
- The kernel text port: `MgrasTpInit`, `MgrasTpColor`, `MgrasTpSboxfi`, `MgrasTpPnt2i`, `MgrasTpDrawbitmap` in `mgras_tport.o`, taken from the 6.5.22 IP28 (SHA-256 prefix `ce4cd9a23f54`), 6.5.30 IP27 (`c3b1faac9a98`) and 6.5.30 IP30 (`32a535dc5957`) `mgras.a`. The literal pool of that object (section `.lit8`, offsets 0x00 to 0x87) is byte for byte the same set of packets in all three builds.
- IRIX 6.5.7 source tree, the PROM graphics library's text-port module (the routines named above, plus its generic text layer's scroll and redraw logic) and the diagnostic's register-test table and hardware header, read for the order of calls and the widths of registers. Source file names are not repeated here. Read in our own words.

Grades follow [AGENTS.md](../../AGENTS.md#7-published-documents): **software expectation** is what a shipped writer assumes the board does, not a result from a board. Nothing here is from a board.

## Packet forms the X server writes

The X server stores 64-bit packets straight to a command port at +0x80 from a pointer that is +0x70000 above its board mapping (the `sd` is `128(base)` after `lui 7`). In the Indigo2 map that is the user command FIFO of [HQ3.h](../../devices/hq3/HQ3.h) (`HQ3_CFIFO_USER`, 0x70080). **Software expectation** for the store in the 6.5.0 module held here; the Octane server module is not held, so its port offset is not read.

| Form | High word | Meaning | Grade |
|---|---|---|---|
| Numeric register write | `0x00180004 + (register << 8)` | one raster-engine or pixel-processor register; the low word is the value | software expectation |
| Same, with execute | the same plus `0x40000` | the write also runs the primitive: CHAR_H 0x70 becomes 0x470, CHAR_L 0x471, BLOCK_XYENDI 0x447, IR_ALIAS 0x445 | software expectation |
| Control command | `(command number << 8) \| 4` | host-interface contexts: the host address generator at 0x800 and above (the DMA kick is 0x80b), the raster-engine interface (scan width 0xa02, DMA type 0xa06), the formatter mode at 0xc00 | software expectation |

Read as command numbers (the high word shifted right by 8), a numeric write is `0x1800 + register` and a numeric write with execute is `0x1c00 + register`. The diagnostic builds its CHAR_H stage the same way (`0x1c00 + CHAR_H`), which agrees. **Software expectation** for the arithmetic; the execute mark (bit 50) is the same bit.

The register numbers are those of the 6.5.7 diagnostic's hardware header (CHAR_H 0x70, CHAR_L 0x71, FILLMODE 0x110, BKGRD_RG 0x140, BKGRD_BA 0x141, WINMODE 0x14f, PP1FILLMODE 0x161, PIXcolorR/G/B 0x176 to 0x178, IR_ALIAS 0x45, BLOCK_XYSTARTI 0x46, BLOCK_XYENDI 0x47). The X server keeps a shadow of every register it has written at fixed offsets of its screen record (FILLMODE at +1088, WINMODE +1340, PP1FILLMODE +1412, ColorMaskMSBs +1416, ColorMaskLSBsA +1420, PACKED_COLOR +364, BKGRD_RG +1280, BKGRD_BA +1284, DRB pointers +1460) and writes the register and its shadow together. A driver that keeps a shadow can skip a write the board already holds; that is a software choice, not a board requirement (**inferred**).

## Colour encodings

All software expectation from the stores named; the board's reading of them is a software expectation.

| Destination | Value the X server writes | Notes |
|---|---|---|
| Fast-fill colour, 8-bit colour index | PIXcolorR (0x176) = pixel value >> 12 of the prepared word, that is the plain index | `mgrasPolyFillRectSolid`; the GC keeps a word with the index in bits 31:12 |
| Fast-fill colour, RGB | PIXcolorR = red << 4, PIXcolorG = green << 4, PIXcolorB = blue << 4 (8-bit components, low nibble zero) | 12-bit component fields; the 8-bit value is left-aligned |
| Foreground of a stippled glyph or fill, colour index | RED (0x5c) = prepared word (index << 12), PACKED_COLOR (0x5b) = 0 | the PROM text port does the same: RED = index << 12 |
| Foreground, RGB | PACKED_COLOR (0x5b) = red in bits 7:0, green 15:8, blue 23:16 | |
| Background of an opaque glyph, colour index | BKGRD_RG (0x140) = the index (the prepared word >> 12); BKGRD_BA not written | |
| Background, RGB | BKGRD_RG = (red << 4) \| (green << 16); BKGRD_BA = blue << 4 | green sits in bits 23:12 with its 8 bits left-aligned in the 12-bit field (value << 4 within the field, so bits 23:16), red in bits 11:0 (bits 11:4) |
| Fast-fill, clip-ID | PIXcolorR = the ID, PIXcolorG = PIXcolorB = 0, PP1FILLMODE 0x142600, ColorMaskMSBs 0xff, PP1WINMODE 0xc00 | `mgrasDrawCID` 0x5e4a5d28; see [clip-and-window-ids.md](clip-and-window-ids.md) |

The diagnostic's register test gives the written widths: BKGRD_RG and BKGRD_BA test as 24-bit registers (two 12-bit components each, blue and alpha in the second), FILLMODE as 31 bits, WINMODE as 8 bits, SCRMSKnX/Y as 32 bits. **Software expectation** as what the test masks; whether bits above them are stored is not shown.

The `4:8:4` wording in earlier pages describes OpenBSD's 12-bit packing. The X server writes the same layout: no nibble replication, the low four bits of every 12-bit field are zero. So the X server's white background is `0xff0` in each 12-bit component, not `0xfff`. **Software expectation** for what is written. What the board does with a 12-bit component whose low nibble is zero is **unknown** for a 12/12/12 visual: if it replicates, `0xff0` and `0xfff` differ by one step in a 12-bit frame buffer. For 8-bit-per-component buffers the low nibble cannot reach the pixel (**inferred**). The read-back form in the diagnostic is different and is described in [pio-readback-and-texture-load.md](../kernel/pio-readback-and-texture-load.md).

## Opaque and transparent glyphs

FILLMODE values the X server writes for text (software expectation from the stores; bit 28 is set in every one and is not placed in any gr4 definition, **unknown**):

| FILLMODE | Used by | Reading |
|---|---|---|
| `0x10400018` | `mgrasImageGlyphBltTE6/TE8/TE9` | glyph-opaque (bit 4) and glyph-stipple (bit 3), block type 1: zero bits take BKGRD, one bits take the foreground, in one pass |
| `0x10400008` | `mgrasPolyGlyphBlt`, `mgrasPolyGlyphBltTE*`, and the second pass of `mgrasImageGlyphBlt` | bit 4 clear: the zero bits are left alone |
| `0x10100000` | first pass of the generic `mgrasImageGlyphBlt` | fast-fill block (bit 20), background colour in PIXcolorR/G/B, one BLOCK_XYENDI execute |
| `0x00418008` | the kernel and PROM text port, every bitmap | glyph-stipple, block type 1, bit 4 clear (same "background left alone" form) |
| `0x00018000` | the text port's CI block fill and point | pool literal; its bits 15 and 16 are not placed |

So there are two shipped ways to draw a glyph on an opaque background: one pass with bit 4 set and BKGRD loaded (the X server's fixed-width fast paths), or two passes: a fast-fill rectangle in the background colour, then a transparent stipple (the generic X server path). The **answer to "a glyph mode that leaves the background alone"** is bit 4 clear in FILLMODE with bit 3 set. Three independent writers (OpenBSD, the kernel text port, the X server) use it, so it is **software expectation** that the board leaves zero bits untouched; no source says so in words. **Settled by:** a transparent glyph read back over a known background on a board or model.

Per-glyph sequence in the generic X server path, `mgrasImageGlyphBlt` (software expectation order, values as above):

1. WINMODE 0 or `0x11` (see clip below), IR_ALIAS = 0x18 (block set-up), FILLMODE `0x10100000`.
2. PP1FILLMODE = `(w0 << 14) \| w1 \| 0x0c000000` (two words taken from the window's visual; their field meanings are in [PP1.h](../../devices/pp1/PP1.h)), ColorMaskLSBsA/B from the plane mask, ColorMaskMSBs = 0, PIXcolorR/G/B = background, DRB pointers (the draw buffer).
3. For each box of the clip list: BLOCK_XYSTARTI, then BLOCK_XYENDI with execute.
4. FILLMODE `0x10400008`, PP1 and colour set-up again for the foreground (PACKED_COLOR or RED), DRB pointers.
5. Register 0x0c = 0 and `0x15f` = 0, IR_ALIAS 0x18, register 0x0c = 1 (below), BLOCK_XYSTARTI = (x << 16 \| y) of the glyph origin, BLOCK_XYENDI with execute = (x + w - 1, y + h - 1); y is in the board's own row numbering (the X server subtracts from the screen height elsewhere; not decoded for glyphs).
6. The glyph bits as rows (next section).

The per-visual branches (colour index against 12-bit RGB against 8888) change which of RED, PACKED_COLOR and PIXcolorR/G/B carry the colour, as in the table above; the order read here is that of the stores in each routine, not a trace.

In the glyph and DMA paths (not in the solid-fill and stippled-fill paths) register 0x0c and `0x15f` are written 0 at the start of a sequence, and 0x0c is written 1 around the block set-up: after IR_ALIAS 0x18 in the glyph paths, before the IR execute in the two DMA paths (`mgrasWriteFBSubBlock`, `mgrasReadFBBlock`). `mgrasReadFBBlock` writes 0x0c = 0 and `0x15f` = 0 again when it finishes; `mgrasWriteFBSubBlock` does not. **Software expectation** as the stores. The diagnostic's header names 0x0c `gline_xstartf` and 0x15f `RE_TOGGLECNTX`; what the writes do to the block unit is **unknown**. A driver should reproduce them in that order.

## Row data: how many columns per store

All writes below are software expectation as code shape; what the board does with them is a software expectation.

- **Up to 16 columns.** One CHAR_H execute per row with the row in the top 16 bits (kernel text port, X server). The PROM text port: width 1 to 16 means `shortsPerRow` is 1, the case `1` of its switch stores `short << 16` to CHAR_H with execute.
- **17 to 32 columns.** One CHAR_H execute per row with two shorts, high short first (`(short0 << 16) | short1`), as in the kernel text port's case `2`. The X server's generic path does the same for rows of two shorts.
- **33 to 64 columns.** CHAR_H stage (shorts 0 and 1), CHAR_L execute (shorts 2 and 3). A row of 3 shorts is CHAR_H (two shorts) then CHAR_L execute with the third in the high half.
- **Wider than 64.** The text port loops: four shorts per CHAR_H/CHAR_L pair, repeated until fewer than four remain, then the remainder form. The library reports a large-bitmap capability (`HTP_GD_BIGMAPS` returns 1 in the non-standalone table), so a bitmap of any width arrives as repeated pairs for one row. **Software expectation** that the code sends rows of any width this way; the block is armed once for the whole bitmap, never per row. The maximum width the hardware wraps or clips at is **unknown**.
- **Bit order** is most significant bit first within a short, shorts left to right (**software expectation** from the packing the text port builds; OpenBSD and the X server agree).
- **Padding.** The text port pads each row to whole shorts. The X server's fixed-width paths (6, 8, 9 columns) pack more than one row of a narrow font into one CHAR_H/CHAR_L pair: the TE9 path ORs rows masked with `0xff80` at 8-bit shifts into two 32-bit words. What it implies about how the glyph unit splits one 64-bit pair across rows is **unknown**: it could consume a continuous bit stream across rows of the block or one row per execute. The one-row-per-execute form of the text port and OpenBSD is the form with a known second writer, so use it.

## 8-bit colour-index mode

The kernel text port runs in 8-bit CI mode, and so does the PROM's console (`MgrasTpInit`, software expectation from the object and the source). Its set-up, with the packets from the pool (every packet is the numeric form above, high words `0x00194704` and so on):

| Order | Register (number) | Value | Notes |
|---|---|---|---|
| 1 | SCRMSK1X (0x147) | screen width minus one | low half |
| 2 | SCRMSK1Y (0x148) | screen height minus one | |
| 3 | PP1WINMODE (0x17b) | 0 | clip IDs off, origin 0 |
| 4 | PP1FILLMODE (0x161) | `0x02006500` | 8-bit colour index, pool literal |
| 5 | PixCmd (0x160) | 0 | draw |
| 6 | XMAP main mode of window ID 0 | 8-bit CI | `mgras_xmapSetMainMode`, written through the display-bus window |
| 7 | XMAP DIB control 0 | default with the display-enable bit | |

Then `MgrasTpColor` writes RED = index << 12, `MgrasTpSboxfi` writes BLOCK_XYSTARTI, BLOCK_XYENDI, FILLMODE `0x00018000` and an IR execute with 0x18, `MgrasTpPnt2i` writes GLINE_XSTART/YSTART = coordinate << 8, FILLMODE and an IR execute with 2, `MgrasTpDrawbitmap` writes FILLMODE `0x00418008`, the block corners, an IR execute with 0x18, and the CHAR rows. Each routine first waits for command-FIFO room (`mgras_CFIFOWAIT`) and, for colour map and display-control writes, for display-bus room (`mgras_BFIFOPOLL`). **Software expectation.** The kernel and PROM use the IR register (0x13) for the execute; the X server writes the alias (0x45). Both carry the same payloads, 0x18 for a block and 2 for a point. That the alias and the IR register are the same operation is the diagnostic's naming plus the fact that both receive 0x18; it is **inferred**.

The PROM scrolls by redrawing the text it keeps in memory, not by copying screen memory (the generic text layer redraws, `_TP_OLDSCROLL`). A console therefore needs only block fill, glyph, point and colour-map writes. **Software expectation.**

### Byte-pixel transfer mode in a captured X server stream

A capture of the stock X server (the greeter, the desktop and the Toolchest, from a model run, so what the server writes and
not what a board returns) shows a second FILLMODE value for 8-bit pixel rows: `0x10c00000`. In it a CHAR_L execute paints and
CHAR_H only stages: eight 8-bit indexed pixels per execute, CHAR_H's four bytes most significant first, then CHAR_L's four,
left to right. The same stream writes register `0x102` = 2 and the size registers `0x158` and `0x153` as
`(height << 16) | width` next to it (**observed** writes). The server sends each row as the 8-byte-aligned words of its source
buffer that cover the row, so a row's first execute does not always start at column 0: the skip is `(row * pitch) % 8`, with the
source pitch equal to the width plus register `0x159` bits 16:14. That pitch predicts the execute count of all 1,445
eight-pixel transfers in the captured greeter and desktop runs (**inferred**; rounding the width up to 32 bits fits all but the
68 greeter text-cursor restores, which are 6 pixels wide with `0x159` = `0x18000`). The restores settle pitch 12: the save-under
DMA read that fills the restore buffer has descriptor pitch 12 (descriptor register 4 = `0xc`, 6 bytes per row) and the
restore data places the cursor's index `0x16` at pitch 12 with every odd row starting 4 bytes into a unit. With `0x159` =
`0x0080` (the xdm chooser's own icons) each CHAR_L execute instead delivers two indexed pixels, the first from CHAR_H bits 7:0
and the second from CHAR_L bits 7:0, `ceil(width / 2)` executes per row, no skip (**inferred** from exactly two observed
values of `0x159`; the other bytes of those words did not reliably repeat the value). Any other `0x159` value in this mode is
**unknown**. In FILLMODE `0x10400008` (bitmap glyph mode) an execute on either CHAR_H or CHAR_L paints one row of up to 64
columns, CHAR_H as columns 0 to 31 and CHAR_L as columns 32 to 63, most significant bit first (the PROM text port's
`0x00418008` rows read the same way, **inferred**). What each convention does on a board is **unknown**; **settled by** a
transfer with a non-periodic image read back from a board, which would separate the pitch-12 reading from the 32-bit one.

### 8-bit pixels in host image transfers

- The X server's put-image paths for an 8-bit window (`mgrasDrawImage` 0x5e3661d8) do not use burst writes. They fill solid rectangles (`mgrasDrawSolidRects` 0x5e364ba0) one run at a time. **Software expectation** for the code path read.
- Larger transfers use the DMA path of `mgrasWriteFBSubBlock` 0x5e49f3e8 ([screen-copy-and-image-transfer.md](screen-copy-and-image-transfer.md)): FILLMODE `0x11400000` (block type 5), XFRMODE computed from the pixel size and the alignment of the host buffer, the formatter mode `0x600` for the transfer and `0xe00` afterwards, PixCmd 3. The XFRMODE format field value 0 is colour index ([registers.toml](../../devices/re4/registers.toml), **inferred**). The writes are **software expectation**; the XFRMODE word is built from the host buffer's alignment and its component-type field for an 8-bit window was not decoded.
- Burst pixel rows with a pixel command header and 64-bit stores (the diagnostic's inline form) are only software expectation for 32-bit RGBA, 12-bit components and one luminance case ([hq4-image-write.md](../kernel/hq4-image-write.md#packing-of-narrow-pixels)). No shipped code sends 8-bit colour-index pixels that way. **Unknown:** whether four 8-bit pixels share a host word as in the luminance case, whether the last store of an odd-length row is padded, and whether the header's byte count must be a multiple of four. A driver should use rectangle runs for 8-bit work until a board or model run answers this.

## Implementer checklist

1. For text on an 8-bit surface: set PP1FILLMODE `0x02006500`, PixCmd 0, XMAP mode 8-bit CI for the window ID, SCRMSK1 to the clip box, WINMODE `0x11`. Foreground index in RED << 12, background index in BKGRD_RG. FILLMODE `0x10400018` for opaque, `0x10400008` or `0x00418008` for transparent.
2. Arm the glyph rectangle once with IR_ALIAS 0x18 and BLOCK_XYSTARTI/BLOCK_XYENDI (execute). Send rows with CHAR_H/CHAR_L as above, one row per execute. Do not pad rows in a way that depends on a stream across rows.
3. For RGB targets, write 12-bit components as value << 4. Do not expect the board to replicate the high nibble.
4. Wait for command-FIFO room before bursts of writes: the FIFO level is the low byte of `0x020008` (HQ4) and the display bus has its own room count in `0x020100` bits 4:0.
5. 8-bit image data: rectangle runs, not burst writes.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| What FILLMODE bit 28 does (set by every X server glyph and fill write) | The raster engine's description; or a fill with and without it on a board or model |
| The effect of FILLMODE bit 4 clear on zero bits, and of bit 4 set with BKGRD loaded | A glyph drawn over a known background, read back |
| How the board expands a 12-bit background or fast-fill component with a zero low nibble in a 12/12/12 visual | An opaque glyph in background `0x0f0` then `0x0ff`, read back |
| The widest bitmap one execute pair, or one armed block, handles | A 128-column glyph row on a board or model |
| Whether the glyph unit consumes a continuous bit stream across rows (the TE paths) or one row per execute | The TE9 path's per-glyph store count against a model, or the raster engine's description |
| The role of register 0x0c = 1 around block and glyph writes | Its description, or a run with and without the write |
| The component-type field of XFRMODE and the padding rule for an 8-bit burst row | A burst write of a 5-pixel row, read back |
| Whether IR (0x13) and IR_ALIAS (0x45) are the same operation | The raster engine's description |
