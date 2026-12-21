# What the stock X server writes to the raster engine: conventions seen in captured sessions

The register conventions of the IRIX 6.5.30 X server and kernel that the pages on [text and 8-bit modes](text-and-8bit-modes.md),
[clipping](clip-and-window-ids.md) and [screen copy](screen-copy-and-image-transfer.md) do not cover: colour-map addressing, the
display-ID tables, the overlay and clip-ID planes, fill and stipple colour sources, point and line addressing, direct-colour
byte order, 12-bit visuals and the register `0x268` packet. Other names it goes by: overlay plane, window ID, WID, display ID,
colour-map selector, FILLCOLOR, RE_POINT, RE_LINE, 12-bit PseudoColor, 12-bit TrueColor.

## Sources and grades

Every statement here is read from what shipped software wrote in captured IRIX sessions (greeter, desktop, popup and Toolchest
menus, an icon-catalog pane, a 12-bit colour-map viewer) and from the shipped X server module's code; the sessions ran against
an emulated board, so they show what the guest writes and intends, never what a board does. Each fact carries one of
**software expectation** (a store or table read in the binary, or a write seen in every capture), **inferred** (the reading that fits
every capture, with another surviving) or **unknown**. A rule that draws a conclusion about the display from guest intent is
inferred at best. Public references for names only: OpenBSD `impactreg.h` and the X.Org IMPACT driver for register names and
header framing, Linux `include/video/newport.h` and MAME's Newport model for the VC2 sibling.

## Colour-map writes

- **Selector and entry** (**software expectation** for what the guest intends). A selector write names the colour map in bits 4:0 and the
  first entry in bits 15:8; the n-th data-port write after it stores at `map * 256 + ((start + n) & 0xff)`; a selector write
  resets the count. Bits 7:5 are zero in every selector the guest writes. Runs longer than 32 writes and wrap past entry 255 are
  unobserved. The literal selectors `0xe00f` and `0xe01d` address entries 4080 and 7664 because their bits 12:8 are zero.
- **Entry packing** (**inferred** from guest behaviour): each 32-bit data write is left-justified `0xRRGGBB00`; all 24,708
  writes observed have a zero low byte, and reading bits 31:8 recovers an exact ramp with no rounding. The low byte's meaning is
  unknown, and hardware that latched bits 23:0 would display near-black, which no capture rules out.
- **Displayed channel order** (**software expectation** for what the guest intends): entry bits 31:24, 23:16 and 15:8 are red, green and
  blue; the guest's own palette reads as an exact IRIS default set in that order. The DAC's byte lanes are unknown.
- **Capacity.** The guest addresses 8,192 entries (**software expectation** for intent: the server's group table places one 4,096-entry
  map at entries 0 to 4095 and 256-entry maps from 4096 up); physical capacity is unknown.

## Display-ID tables and the overlay plane

No drawing primitive writes a window ID. The VC3 keeps display-ID tables in its SRAM (**inferred** layout, taken from MAME's
Newport VC2 walk and matched by every table the stock server builds): a VC3 register holds the address of a frame table with one
word per scanline, each word points at that line's run list, and a run-list word carries a starting column in bits 15:5 and a
window ID in bits 4:0; the first applies from column 0, each later one from its own column, and a column at or past the screen
edge (`0xffe0`) ends the line. Linux names only the VC2's register 5 (`DENTRY`) and register 4 is the VC2's cursor X, so the
VC3 register roles come from the traces alone (**inferred**): register 4 for the main planes (frame table at `0x500`), register
5 for the overlay (table at `0x901`). On the greeter ID 1 covers the whole screen and RGB windows get ID 9, whose main mode
`0x7a4` is an RGB mode. Posting the Toolchest menu rewrites the overlay table with ID 1 over exactly the menu's rectangle (run
word `0x0d41` is column 106, ID 1, from row 37); a 4Dwm popup gets ID 2 just after the server loads colour map 26; taking the
popup down restores ID 0, and the trace has no removal of the Toolchest entry. **Unknown:** what a zero frame-table entry means
(no capture exercises one; MAME dereferences it like any other pointer).

**Overlay planes** (**inferred**). A primitive draws to a separate overlay store when DRBPOINTERS is `0x101c0` and COLORMASKMSBS
enables bits 6:4; the server also zeroes COLORMASKLSBSA so the main planes keep their pixels. Fills take FILLCOLOR_R's index;
glyph set bits and lines take `RED >> 12`, both through the logic op. XMAP `0x071e80` holds one overlay mode per window ID,
chosen by the same `0x071c88` index as the main mode; the server writes `0xc1`, `0xc9`, `0xd1`, `0xd9`, `0x1f1` and `0x1f9` for
IDs 0 to 5, where bit 0 enables the overlay and bits 7:3 name its colour map (24 to 27 and 30 to 31; bit 8 is unexplained). The
server loads map 25 with the menu palette and map 26 with the popup palette before it gives those IDs to their rectangles. A
nonzero overlay index covers the main pixel through its overlay ID's map; index 0 is transparent, matching the transparent-pixel
record of the overlay visual `0x23` (transparent type 1, value 0, layer 1; visual `0x24` carries none) in the server's overlay
visual table.

**Overlay save-under** (**inferred**). A DMA image transfer takes the overlay form as a fill does. Before posting the menu the
server reads five boxes under it with DMA read kick `0xbf`, one byte a pixel, with DRBPOINTERS `0x101c0`, COLORMASKMSBS `0x77`,
COLORMASKLSBSA `0xfbfdfeff` and pixel format `0x200`; on taking it down it writes those bytes back as three boxes with DMA draw
kick `0xb7`, DRBPOINTERS `0x101c0`, COLORMASKMSBS `0xf0` and COLORMASKLSBSA 0. That the one-byte pixels carry the overlay index is
inferred from the byte count (89 bytes a row for an 89-pixel box) and from the round trip restoring the screen; no capture moves
a wider pixel in the overlay form. The board's encoding is unknown; **settled by** a board's read-back of a known overlay pattern.

**Clip IDs** (**software expectation** for the server and kernel, the board's use inferred). A pixel also carries a two-bit clip ID that
is never displayed. The server writes it with rectangle fills under DRBPOINTERS `0x90240`, COLORMASKMSBS `0xff`, COLORMASKLSBSA
and COLORMASKLSBSB 0, PP1FILLMODE `0x142600`, register `0x17b` `0xc00` and the ID in FILLCOLOR_R. Its fill routine
(`0x54e310` to `0x54e5a0` in the 6.5.30 module) sends FILLCOLOR_R as the ID when the ID is at most 3 and as 0 otherwise, and
loads the shadows of registers `0x161`, `0x162`, `0x163`, `0x164`, `0x176` and `0x17b`. One capture shows 994 such fills of ID 1
tiling a window's visible region before the client draws. That the ID sits in COLORMASKMSBS bits 1:0 is inferred from the overlay
form's use of bits 6:4 and its erase's bits 7:4; that it is stored as sent rather than through the fill's logic-op field (0) is
inferred, since a CLEAR would give every window ID 0. **Settled by** a board read-back of the MSB planes after a clip-ID fill.

**Main-plane resolution** (**inferred**): a main CI8 pixel resolves
`cmap[((xmap_mode[main_id] >> 5) & 0x1f) * 256 + (pixel & 0xff)]` and an RGB pixel bypasses the map; a visible overlay pixel
resolves `cmap[((xmap_overlay_mode[overlay_id] >> 3) & 0x1f) * 256 + index]`. A 4-byte copy moves every pixel as direct colour,
and the server moves a window holding a GL drawable that way, frame included.

## Fill, point, line and stipple conventions

- **Rectangle fill colour** (**inferred**). A BLOCKXYENDI execute fills only when FILLMODE masked with `0x00500000` equals
  `0x00100000`, and takes its colour from FILLCOLOR_R/G/B (`0x176` to `0x178`) masked by COLORMASKLSBSA. Under CI8 it writes
  FILLCOLOR_R's low byte as a palette index; a 24-bit RGB fill takes each register's value shifted right by 4 as an 8-bit
  channel; a 12-bit window keeps only each channel's top four bits. An IR_ALIAS execute written directly paints nothing; the DMA
  and PIO transfers that deliver pixels paint them. The ink of other primitives is not this source: a set glyph bit, a point and
  a line paint `RED >> 12` under CI8 and PACKEDCOLOR (red in bits 7:0) under RGB. The OpenBSD driver fills another way (FILLMODE
  zero, PACKEDCOLOR, corners, then IR_ALIAS `0x18`); the IRIX server executes IR_ALIAS `0x18` only under FILLMODE `0x01000000`,
  `0x10c00000` or `0x11400000`, never zero. The two colour sources agree for an olive pane written as FILLCOLOR
  `0x800/0x800/0x300` and PACKEDCOLOR `0x308080` only with the shift by 4. **Settled by** a board capture that runs each sequence
  and reads back native pixels.
- **RE_POINT (`0x040`) and RE_LINE (`0x041`)** (**inferred**). They paint at their own command value, not at BLOCKXYSTARTI or
  BLOCKXYENDI, and a line's start is the pen position left by the previous point or line. A window-chrome capture drives both by
  direct form only (12 point executes, 2,862 line executes), with the block corners frozen on an unrelated rectangle across
  thousands of draws. Reading RE_POINT as a moveto that also paints and RE_LINE as a lineto from the pen explains 2,861 of the
  2,862 line executes (the exception's predecessor lies outside the recording). No capture carries a FIFO-form point or line
  execute, so how a FIFO execute token's payload feeds the pen is unknown.
- **XYWIN (`0x115`) as the window origin** (field split software expectation from the OpenBSD header: low 16 bits x, high 16 bits y;
  the y sense inferred). The line and point draws use a per-window screen origin carried in XYWIN, which `mgrasLineSS` writes
  before either register and `mgrasPolyFillRectSolid` never writes. The origin applies only when its x field is nonzero: the
  dominant value in the greeter is `0x03ff0000` (zero x, `y` of 1023), and 1,456 of 1,953 line executes carry it while already
  painting at their correct absolute position. The y field counts bottom-up (**inferred**: 0 at the window's bottom, 1023 at its
  top). Applied that way, the largest line cluster (XYWIN `0x03390146`, 379 executes) lands at y 214 to 311 against its icon's
  measured rect of 214 to 312. The driver's one XYWIN write sets y to 1023 and settles only the field split and that fixed
  point.
- **Clip rectangle, `0x147`, `0x148`, `0x14f`.** The register arithmetic is in [clipping](clip-and-window-ids.md#the-registers).
  That the engine drops pixels outside the box is inferred: in a desktop session every CHAR_L execute under a nonzero `0x14f`
  (99,540: 88,515 glyph rows and 11,025 byte-transfer units) and all 1,738 IR_ALIAS transfer heads overlap their box under the
  bottom-up reading and none under a top-down one; 3,617 of 3,715 clipped lines overlap their box only after the XYWIN origin is
  applied (so the box is in screen coordinates). Only 0 and `0x11` appear in `0x14f`, so which bit enables the clip is unknown.
  The server also uses the box to trim padded byte transfers (a transfer one or two columns wider than its box), and to keep
  icon shadows from painting through a panel stacked over them. Whether DMA writes are clipped is untested.
- **Stippled lines** (**software expectation** for the colour roles, inferred for the pattern alignment). The server draws stippled spans
  and polygons as one-row RE_LINEs under FILLMODE `0x20` or `0x60`, writing a 32-bit pattern to register `0x15a` before each row;
  `0x60` also loads BKGRD_RG and BKGRD_BA and `0x20` does not. A set pattern bit paints the line colour (RED bits 19:12 under
  CI8, PACKEDCOLOR under RGB); a clear bit paints the background under FILLMODE bit 6 and leaves the pixel alone otherwise. The
  background is BKGRD_RG bits 7:0 as an index under CI8; under RGB, red from BKGRD_RG bits 11:4, green from bits 23:16 and blue
  from BKGRD_BA bits 11:4 (**inferred**; only a white background appears). The pattern starts at the line's first pixel, bit 31
  first. The greeter's 798 opaque spans carry `0xaaaaaaaa` when start x plus y is even and `0x55555555` when odd, which keeps
  a checkerboard fixed to the screen only if the pattern restarts at each span; the parity is the server's stipple origin, not a
  hardware rule (the desktop capture uses the opposite parity for 7,320 of 12,185 opaque spans). Every stippled line in the
  captures is horizontal and preceded by its own point and pattern write, so stepping one bit per pixel along a diagonal or
  vertical line is untested, and no capture stipples into the overlay.
- **Register `0x05f` (ALPHA in the OpenBSD header).** Neither public driver writes it. The 6.5.30 server writes it with 0 from 33
  consecutive stores in its draw-pixels routine, just before the PIO row loop and behind a branch that can skip them; the
  captures show exactly 33 writes of 0 per pass. No read, branch or paint effect is tied to it; its function is unknown.

## Direct-colour DMA pixel order

**Inferred.** A 4-byte-per-pixel DMA image transfer carries big-endian 32-bit pixels with red in bits 7:0: bytes 3, 2 and 1 are
red, green and blue and byte 0 is not stored. The public drivers move this layout under the same HQ pixel format (`0x600`) and
PP1FILLMODE format bits (`0x62xx`) the IRIX server uses: the X.Org driver's visual masks `0xff`, `0xff00`, `0xff0000`, and a
Linux Impact framebuffer patch (red at offset 0, a small-copy that reads with PP1FILLMODE `0x2200` and pixel format `0x200`, the
server's save-under read values, and writes back with `0x6200` and `0x600`). The greeter's setup-icon transfer decides it: read
with red in byte 1 it has a cyan background and a blue-grey box where the same server dithers to yellow and red on the 8-bit
reference, and with red and blue exchanged each main colour takes the reference's hue. The same drivers pass the word
`0x00BBGGRR` as PACKEDCOLOR and as pair-packed CHAR_H and CHAR_L pixels (`0x159` bit 7). Every PACKEDCOLOR and pair value in the
three captures has red equal to blue except the icon catalog's olive fill, which agrees between FILLCOLOR and PACKEDCOLOR only
when the word is read with red low. The board's own byte lanes are unknown.

## 12-bit visuals

- **12-bit RGB windows** (**inferred**). A paint whose PP1FILLMODE has bit 13 clear, bit 14 set and bits 10:8 zero belongs to a
  window on the server's 12-bit TrueColor visual. The pixel keeps the top four bits of each channel (red bits 3:0, green 7:4,
  blue 11:8), and a display widening that repeats each nibble would show it as 8-bit channels bypassing the colour map. The icon
  catalog's pane (555 by 323, depth 12, visual `0x29`; the server lists TrueColor visuals `0x29` and `0x2a` at depth 12 with masks
  `0xf`, `0xf0`, `0xf00`) is such a window, given display ID 14 and XMAP mode `0x405` once; it is cleared five times under
  PP1FILLMODE `0xc804` with COLORMASKLSBSA `0xffffff` and receives 2,699 fills, lines and glyph rows under `0x4004` with
  COLORMASKLSBSA `0xfff`. Its colour registers hold whole nibbles (FILLCOLOR `0x500/0x800/0xa00` for the pane's blue). Those
  masks are the only evidence for the channel positions. PP1FILLMODE `0x4004` and `0xc804` occur only in this session; the
  other encodings (CI8 `0x500`, `0x4203`, `0x4300`, `0x4504`; 24-bit `0x2200`, `0x6204`, `0x6300`) keep their classification.
  Unknown: what PP1FILLMODE bits 14, 11 and 10:8 mean alone, how the hardware widens four bits to eight (repeating keeps white at
  255, shifting gives 240), a 4-byte DMA read or draw of a 12-bit pixel, and pair-packed or PIO pixel pairs into a 12-bit window.
- **12-bit colour-index windows.** The server offers four 12-plane PseudoColor visuals `0x25` to `0x28` with 4,096 colour-map
  entries beside its 8-plane ones. A 1996 `comp.sys.sgi.graphics` post lists the same shape (two 12-plane PseudoColor visuals of
  4,096 entries) for an Indigo2 IMPACT whose `gfxinfo` gives MGRAS revision 2, RA revision 5, VC3 rev A and Cmap rev D; that is a
  software listing from another board, so a 12-bit index and 4,096-entry map in the Octane/Origin raster subsystem are
  **inferred** by component. The server's colour-map group table `mgrasCmapgroupDescr` (`0x5c23a8`, twelve 32-byte records) and
  `mgrasValidateMode` (`0x486080`) are in the [question list](../../questions/README.md); in short, `mgrasValidateMode` shifts a
  record's base right by 8 into mode bits 9:5 (main IDs) or 7:3 (overlay IDs). When the 12-bit viewer opens it writes `0x403`
  under XMAP index byte `0x20` (display ID 8) and `loadmap` of a saved map writes 4,096 selectors `(e & 0xff) << 8 | e >> 8`, one
  data word each, so index `e` lands at colour-map entry `e` (software expectation as writes). A pixel under a display ID whose main
  mode's low field is 3 resolves through `cmap[(((mode >> 5) & 0x1f) * 256 + (pixel & 0xfff)) % 8192]` whatever its tag, and
  under low field 1 the low 8 bits (**inferred**; that the low field is the depth is inferred from `0x403` being the only
  programmed main mode with low field 3 and display ID 8 the only main ID with a 4,096-entry group, and the wrap is a choice,
  unobserved). Unknown: the width and other values of the low field, what an 8-bit mode shows of bits 11:8, how the server's own
  paints store an index in a 12-bit window (no capture paints one), and the physical colour-map size beyond 8,192.
- **Colour-index GL windows** (**inferred**). A GL context whose setup sent `0x0a04` stores each fragment's index, masked to its
  width, as an 8-bit index in bank 0 under the index write mask, as the server's own 8-bit pixels are, so scanout resolves it
  through the window's colour map. The client expects a double-buffered colour-index window's back buffer to hold indices
  (`func_d9502f0` builds a second colour-buffer record when context byte `0xc96` is set and initialises it as for the front; the
  byte meaning double-buffered is inferred from which path builds the second record). How the board stores an index in either
  bank is not published.

## GL buffer selection at scanout

**Inferred from three captured swaps; unknown for the board.** The XMAP buffer-select word under index byte 0 (`0x071d80`) holds
one bit per main display ID. In a swap probe the kernel wrote `0x4000` after the window's first swap and 0 after its second
(display ID 14), and the frame drawn before each swap must show after it; with the GL bank reading, that makes a set bit show
pixel-memory bank 1 and a clear bit bank 0, the bank the X server draws in. Other writes to the word are 0 before any GL window
exists and `0x4000` at a second swap, all consistent. Deep and stereo visuals are in [two-engine boards](../../devices/mgras/two-re.md#which-colour-buffer-scanout-shows).
The index-4 word is stored and has no observed use. **Settled by** a capture of the displayed buffer with the bit set and clear,
or the VC3 and XMAP specification (none held in the Library).

## Host reads through the data port

The server reads a small box (such as the pixel under the pointer) through the raster engine's data port instead of by DMA.
Register names are OpenBSD's. The sequence (**software expectation** as the server's stores in the `mgrasReadPixels` routine, `0x58a680`;
214 reads of two pixels each in one session) waits for RESTATUS (`0x02c578`) bit 8, writes CONFIG (`0x112`) `0xca4`, XYWIN 0,
PIXCMD (`0x160`) 2, PP1FILLMODE `0x500`, the colour masks, DRBPOINTERS `0x90240`, the box in BLOCKXYSTARTI and BLOCKXYENDI in
hardware rows, XFRSIZE (`0x153`) and XFRCOUNTERS (`0x158`) as `height << 16 | width`, XFRMODE (`0x159`) `0x8000`, FILLMODE
`0x800000`, IR_ALIAS `0x18`, XFRCONTROL (`0x102`) `0xa` and GLINE_XSTARTF 1, executes IR_ALIAS, reads the data, then writes
XFRCONTROL 0 and restores CONFIG `0xcac` and XYWIN. The data comes as 8-byte units, each read as `0x02d1c0` then `0x02c1c4` with
the first word stored first, each row's byte count reduced by eight (software, listing loads at `0x58afac` and `0x58afb8`).
The server's DMA reads write XFRCONTROL 8, XFRMODE `0x1c000` and FILLMODE `0x1000000` and kick through descriptors. XFRCONTROL
bit 1 selects the data port and bit 3 with it a read: `0xa` is a read through the port, `0x8` a DMA read, and `0x2` alone a
transfer to the screen through the port, which starts no read (**inferred**: the only bit the two read forms differ in, and the
server executes IR_ALIAS with XFRCONTROL 2 under a dozen XFRMODE values for its screen transfers; that bit 3 is the read bit is
inferred from three values only). A unit carries two 4-byte pixels in the DMA read's form (red in bits 7:0), each row starts a
unit, rows run top first (**inferred**: a two-pixel box took exactly one unit). Which read advances the transfer, the one-byte
form and any XFRMODE other than `0x8000` are unknown. Reads on a board would settle them.

## Module addresses and further captured values

Software expectation: virtual addresses are in the `.text` or data of the shipped 6.5.30 MGRAS X server module (the one
whose SHA-256 begins `726dc1e25b71`) and in the IP27 6.5 OpenGL client library (SHA-256 begins `626d6d94fb5e`), read from
listings. They locate the code behind the writes above; they say nothing about the board.

- **Alpha register `0x05f`.** The 33 stores of 0 sit at `0x577e68`-`0x577ee8` in the draw-pixels routine, which is
  compiled from a file whose name ends in `..C`. Counts of passes with exactly 33 writes of 0 in captured sessions: 68
  in a greeter session, 243 and 32 in two desktop sessions.
- **Fill with a window ID.** The solid fill routine at `0x54e310`-`0x54e5a0` sends FILLCOLOR_R as the ID when the ID is at
  most 3 and as 0 otherwise (`0x54e3e8`-`0x54e404`), and loads the shadows of registers `0x161`, `0x162`, `0x163`, `0x164`,
  `0x176` and `0x17b` from offsets `0x584` to `0x5ec` of its register shadow, one word a register. A desktop session had
  994 such fills of ID 1 tiling exactly the visible region of the window being drawn before the client drew. That the ID
  sits in COLORMASKMSBS bits 1:0 is inferred from the overlay form's use of bits 6:4 and its erase's bits 7:4; that it is
  stored as sent rather than through the fill's logic-op field (0 in these fills; a clear would give every ID 0) is
  inferred.
- **Overlay transparent record.** The server's overlay visual record for visual `0x23` carries transparent type 1
  (transparent pixel), value 0, layer 1; visual `0x24` carries no transparency (printed in the console as
  `0x23, 0x1, 0x0, 0x1, 0x24, 0x0, 0x0, 0x1`). Overlay index 0 is transparent accordingly.
- **Per-box drawing.** The point routine (around `0x43be2c`) draws once for each box of the window's clip list, loading
  `0x147` and `0x148` and `0x11` into `0x14f` before each pass, and 0 into `0x14f` after the last box with XYWIN restored.
  For a box (x1, y1)-(x2, y2), end exclusive and screen height H = 1024, `0x147` = `x1 << 16 | (x2 - 1)` and `0x148` =
  `(H - y2) << 16 | (H - 1 - y1)`: inclusive ranges, `0x148` counted from the bottom. That the engine drops pixels outside
  the box is inferred; of the clipped executes in one session, all 99,540 CHAR_L executes and all 1,738 IR_ALIAS heads
  overlap their box only under the bottom-up reading, and of 3,715 clipped lines placed by a nonzero XYWIN, 3,617 overlap
  their box only after the origin is applied, 70 either way and 28 not at all. Only 0 and `0x11` appear in `0x14f`, so
  which bit enables the clip is unknown; whether DMA writes are clipped is untested because every DMA image draw ran with
  the clip off. XYWIN packs `(y << 16) | x` (OpenBSD's coordinate macro); a retained greeter capture's dominant XYWIN has a
  zero x field and y `0x3ff`, 1,456 of its 1,953 lines carry it while already at their absolute position, so the origin
  applies only when the x field is non-zero (inferred); the y field counts top-down, opposite to the framebuffer's row
  order (inferred). Two clusters, XYWIN `0x03390146` (379 executes, y 214-311 against a measured 214-312) and `0x033c0143`
  (y 195-671 against 201-666), support the flip.
- **Kernel clip masks.** The kernel's clip validation (`.text` `0x37b8` of the board module; the IP30 module builds the
  same words) builds the `0x14f` mode as the mask enables in bits 3:0 (mask k sets bit k-1) OR `1 << 4`, giving `0x11`,
  `0x13`, `0x17` or `0x1f` for one to four rectangles; the register shadow puts mask 4 at `0x14d`/`0x14e` and the mode at
  `0x14f` (shadow offsets `0x534`, `0x538`, `0x53c`).
- **Zoom-factor second path.** The client's host-to-raster setup at `0xd9641b0` writes the same word to both zoom
  registers on its main path (`0x100` with no x zoom). A second path (`0xd9648ec`-`0xd9649e8`, taken when a context field is
  non-zero, using the x zoom at context `+0x2e8`) writes a truncated quotient to `0x155` and, to `0x154`, the remainder
  shifted left 8 plus the quotient, adjusted by clip offsets. It is not decoded: unknown.
- **Colour-index second buffer.** The client routine at `0xd9502f0` builds a second colour-buffer record when context byte
  `0xc96` is set and calls the colour-index initialiser (`0xd94e830`) for it as for the front (calls at `0xd950344` and
  `0xd950354`, one at `0xd950478` when the byte is clear); a double-buffered context sends the resulting `0x0a04` twice.
  That the byte means double-buffered is inferred.
- **Cmap-group table and dither table.** `mgrasCmapgroupDescr` is at `0x5c23a8`; the server also holds a table of 0 to 15 in
  transposed order as 32-bit words at `0x5becc8`, the only dither-like table in the four binaries searched (the client's
  own software-renderer table is separate and unused by the MGRAS path). The board's dither pattern and whether the
  geometry engine or PP1 applies it are unknown; it would be settled by a board image of a dithered ramp, or a decode of
  the diagnostic's dither test.
- **Fill-colour and CMAP notes.** The rectangle fill takes FILLCOLOR_R/G/B (`0x176`-`0x178`) as the colour under the
  rect-fill bits of FILLMODE (mask `0x00500000`, value `0x00100000`): CI8 uses FILLCOLOR_R's low byte as the index; 24-bit RGB
  packs each register's value shifted right 4 as an 8-bit channel, and a 12-bit window keeps each channel's top four bits.
  The colour-map entry is read as bits 31:8 (the low byte's meaning unknown), inferred from guest software; reading bits
  23:0 collapsed distinct guest colours onto near-black, but hardware that latched bits 23:0 would show near-black and no
  capture rules that out. Register WID main-mode words: the server programs window IDs 0-13 with 13 distinct words, IDs 9
  and 13 both getting `0x7a4`; that bits 9:5 name the colour map and that low field 1 means 8-bit and 3 means 12-bit colour
  index are inferred.
- **Stipple and cursor.** A text cursor in the greeter uses pattern `0x30c30c30` over the name field and the reference image
  has a 2-pixel I-beam stem with the field colour either side; stipple patterns start at the line's first pixel, bit 31
  first. The greeter's 798 opaque spans carry `0xaaaaaaaa` when start x + y is even and `0x55555555` when odd; a desktop
  capture used the opposite parity for 7,320 of its 12,185 opaque spans, constant within each drawable's batch, so the
  parity is the server's stipple origin and not a hardware rule.
- **Indigo2 server DMA read and write words.** In the 6.5.0 Indigo2 module the read stores are at `0x5e4a0544`-`0x5e4a05e8`:
  the kick `0xbf` in one 64-bit store at `0x5e4a0548`, XFRCONTROL 8 at `0x5e4a05a0`, IR_ALIAS execute `0x18` at `0x5e4a05bc`
  and XFRCONTROL 9 at `0x5e4a05d0`; the kick comes before the arm. Its writes use register 6 = `0xc`, XFRCONTROL 1,
  kick `0xb7` with sync token `0x000e0400`, then write `0x10000` to window offset `0x7000c` and poll `0x70008` bit 16. The
  Octane 6.5.22 server's read stores register 6 = `0xa`, XFRCONTROL 8, kick header `0x00080b04` then kick `0xb9`, XFRCONTROL 9
  and polls `0x020200` to 0; in 109 reads each kick precedes the 9 and follows the 8.
- **Bring-up reads of the XMAP and swap registers.** The kernel's shared bring-up path reads `0x071d00` under index byte 4
  as the XMAP revision and keeps its low three bits (code at `0xa8000000208a99cc`); it writes byte `0x48` to `0x071d08` under
  index 1 and `((RE count - 1) & 3) << 20 | 0x8073f` to `0x071d00` under index 0 (`0xa8000000208a9458`). That conflicts with
  the HQ4 swap-scheduling reading that index 4 of `0x071d80` is a second swap-mask word for windows 32 and up: the
  diagnostic names it the overlay buffer select and tests only 8 bits. Unknown; would be settled by reading the kernel's
  index-4 write against this. The mode files `0x071e00` (tested mask `0x7fffff`) and `0x071e80` (mask `0x3ff`) are addressed
  with two index bytes, the entry number then 0, where the buffer select takes one; how the XMAP combines the two bytes is unknown.

## Register `0x268` and the `0x001a6804` packet

The PROM and the kernel both send the one-word packet `0x001a6804` with payload 0 to the main port. It decodes by the public
framing (`0x00180004 | reg << 8`, execute adding `0x400`) as a one-word state write to register `0x268` (`0x1a68` is `0x1800 |
0x268`; **software expectation** as arithmetic). The Octane diagnostic's register table names `0x268` as the joined entry `Z_HI_LOW`,
mask `0x7ff` (**software expectation** as the table; the table's other `0x2xx` entries are `0x200` to `0x210`, `0x242`, `0x244`, `0x25c`,
`0x25e`, `0x260` to `0x26c` for the raster engine and `0x280` to `0x28a`, `0x2c0` to `0x2ca` for the texture engine, each the
`0x0xx` pair it names plus `0x200`). That `0x268` is the 64-bit view of Z at the first pixel, the pair `0x068` (`Z_HI`, mask
`0x7ff`) and `0x069` (`Z_LOW`, mask `0x3ffffff`), is **inferred** from the diagnostic's labels and gr4's extended register view;
nothing measured shows that a write reaches either. The register field of a command header is then ten bits (bit 10 the
execute bit and bit 11 set by every public driver), **software expectation** as the software's use (the diagnostic's formula, the PROM's
and kernel's packets all carry bit 9); the board's decode is unknown, and whether bit 9 is a register-number bit or a modifier
selecting the paired view is not observable, because every defined `0x2xx` register behaves as `0x0xx` plus `0x200`.
Registers `0x2d0` to `0x3ff` are unknown: no source names one, and the direct window `0x02c000` to `0x02cfff` has 1,024
register slots. In five boots of a model run the packet was sent ten times (six by the PROM, from two payload offsets, and four
by the kernel, two after a context switch had begun), always as the last word of a run that writes registers `0x069`, `0x111`,
`0x113` to `0x115`, `0x142` to `0x14f` and `0x156` to `0x15b`, with payload 0 (**observed**, not on a board). The run is a reset
of raster state to defaults (**inferred** from the diagnostic's names for those registers: Z low word, texture mode 1, scissor,
window origin, texture environment and fog colour, line-draw configuration, the four screen masks and window mode, the
transfer masks, counters and mode, and the line stipple pattern and scroll). It writes `0x069` but not `0x068`, so `0x268`
supplies the high word if read as a Z-start clear (**inferred**). Unknown: what a four-byte write to `0x268` does (high word
only, or both words with the low word zero-extended), its reset value and whether it reads back, what a write to an
unimplemented register does, whether it is broadcast to both raster engines of a two-engine board or goes to the one selected
by `0x112` bits 1:0, and which sender wrote the other whole packets (`0x000c0004` five times, `0x0000ff04` and `0x00008c04` once
each, by an earlier count).

## Further captured values

Software expectations from the emulated desktop, greeter and PROM-console traces (what software sent, not what a board did).

- **PP1FILLMODE words.** The overlay paints use `0x0013f500`, `0x0c13f504` and `0x1813f504`. Under the rule that PP1FILLMODE bits 10:8 equal to 5 paint colour index (**inferred**) these move from RGB to colour index, which fits their being indexed. Every direct-packet execute under `0x0013f500` or `0x0c13f504` in the retained traces has COLORMASKLSBSA 0, so the main planes are not written. One trace has PP1FILLMODE `0x00802500` with five IR_ALIAS executes, each carrying COLORMASKLSBSA `0xfbfdfeff` and starting a DMA read (XFRCONTROL 8, CONFIG `0xca4`). No retained X server trace sets PP1FILLMODE bit 25.
- **Overlay fills.** Overlay draws and clears carry DRBPOINTERS `0x101c0` and COLORMASKMSBS `0x70` or `0xf0`. The whole-screen form with logic op CLEAR is how the server erases a popup over the popup's own rectangle. The root window's display ID 1 comes from the register-4 SRAM table with no fill involved; `0x101c0 >> 16` giving 1 is a coincidence. Two start-up fills with COLORMASKMSBS `0xff` and DRBPOINTERS `0x90240` (a clip-ID set-up and a plane clear) write planes nothing displayed is known to depend on.
- **XMAP main-mode file.** The server programs windows 0 to 13 (13 distinct words, since windows 9 and 13 both get `0x7a4`) and leaves entries 14 to 31 at the `8` written to all 32 entries first, so bit 10 is clear there.
- **Icon Catalog pane.** Display ID 14 covers x 97 to 651, y 93 to 415 (the 555 by 323 pane).
- **Clip box evidence.** The Icon Catalog's diamond shadow (x 293 to 332, y 176 to 194) is drawn three times at one point of the trace, under boxes x 129 to 683 by y 125 to 127, x 129 to 151 by y 128 to 447 and x 500 to 683 by y 128 to 447: the pane's strips around the panel at x 152 to 499, which the diamond does not meet. The server also uses the box to trim padded byte transfers (radio labels sent one or two columns wider than their box, for example x 384 to 386 under box x 385 to 386), and 1,709 clipped overlay-form executes all meet their box. No capture ran a DMA image draw with the clip on. gxemul's Impact header names `0x14f` as the window-mode command and `0x05f` as the alpha command (names only, inferred); no public source names `0x147` or `0x148`.
- **Register-write framing.** The two public drivers build `0x00180004 | reg << 8` for registers up to `0x16d`; bit 9 of the register number is the one bit neither sets. The diagnostic's register table carries two separator entries for an undefined register `0x999` with mask 0 between its groups and ends at the last pixel-processor register; a direct-window read of `0x268` would sit at `0x02c9a0` (`0x02c000 + 4 * reg`). Software expectation as the table.
- **DMA read order, store widths.** On the Octane 6.5.22 server the kick header `0x00080b04` is a 32-bit store and the kick word `0xb9` a 64-bit store that also carries the next header, with XFRCONTROL 9 in the same store group. The GL client write path from the decompiled 6.5.0 library sends register 6 = `0xc`, register 5 = a mode word, the page-list words, the kick and the sync token (the decompiler's store order, not a trace).
- **Display-ID walk source.** The VC3 display-ID line layout follows MAME's VC2 model (`src/devices/bus/gio64/newport.cpp`, `vc2_device::begin_did_line` and `next_did_line_entry`, MAME commit `b1da4a1b278cf41300e95cce35b4d1f03a22023e`) and matched every table the stock 6.5.30 server builds on the VC3. For the timing clock, `vc2_device::decode_vt_line` counts a duration as `(word & 0x7f00) >> 7`, twice the field, two pixels per clock; that corroborates the ratio on a related part and does not prove it for the VC3. Inferred.
- **Opaque-text background.** OpenBSD's `impact_putchar()` packs the opaque-text background with red's top nibble in BKGRD_RG bits 11:8, green in bits 23:16 and blue's top nibble in BKGRD_BA bits 11:8. The greeter's login icon bodies are spans of `0x60` pixels with PACKEDCOLOR `0xaaaaaa`, a white background and stipple patterns `0xaaaaaaaa` and `0x55555555`.
- **Smoke timing table.** A guest running Smoke 5.0 on an Octane MXI left a `_2f` frame table of 2,133 lines of 840 clocks (1,791,720 clocks) and the DAC PLL bytes r 2, v 4, control `0x91`, the same bytes as the stock 60 Hz file; the computed rate is 29.9293 Hz. Software expectation (what the guest wrote).
- **Board information record.** In the 6.5.30 kernel `MgrasGatherInfo` stores the XMAP revision byte in its board-information record and is the only kernel routine that touches that byte; programs that read the record through the kernel were not checked ([board identity](../../devices/mgras/board-identity.md)).
- **Reset-run values.** The screen-wide registers a GL context's image carries from the X server's shadow read 0 for both `0x068` and `0x069` in the traces; inferred as the values the register-reset run writes.

