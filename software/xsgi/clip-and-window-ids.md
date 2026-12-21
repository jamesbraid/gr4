# MGRAS clipping: scissor masks, window modes and clip IDs

What bounds a draw on an IMPACT board when a window is not a single rectangle: the four screen masks and the window-mode register, the clip words the kernel writes for a GL window, the clip-ID plane the X server paints for a window with many visible rectangles, and how the X server clips its own 2D drawing. It answers the clip question for a Windows NT display driver: 2D drawing is clipped one rectangle at a time with screen mask 1 and needs no clip IDs; the clip-ID plane exists for hardware GL windows. The kernel-side clip words and the first reading of clip IDs are in [gl-commands.md](../opengl/gl-commands.md#kernel-context-image-and-eviction) and [PP1.h](../../devices/pp1/PP1.h); this page adds the X server's decoded sequences and settles which parts are known. Earlier settled facts are cited by gr4 commit: `45d27ad` (program start and no-program grading), `ecd1edf`, `a33c43a` (boot calls).

## Sources and grades

- X server `usr/lib/X11/dyDDX/impactpc.so`, IRIX 6.5.0 (SHA-256 prefix `e501c75dc120a7fe`): `mgrasPolyFillRectSolid` 0x5e36dc58, `mgrasDrawSolidRects` 0x5e364ba0, `mgrasStippledFillRect` 0x5e3614b0, `mgrasLineSS` 0x5e36ece0, `mgrasPolyGlyphBltTE8` 0x5e37b0d0, `mgrasNeedCID` 0x5e4a4f3c, `mgrasDrawCID` 0x5e4a5d28, `mgrasValidateClip` 0x5e4a3890, `FindFreeCID` 0x5e38efc0, `mgrasInitDIDState` 0x5e3d5e28. Assembly under `software/xsgi/asm/`.
- The 6.5.7 diagnostic's register-test table and the PROM library's raster-engine initialisation for widths and defaults; the kernel's `MgrasValidateClip` as already read ([gl-commands.md](../opengl/gl-commands.md#kernel-context-image-and-eviction)).

Grades: **software expectation** is a store or constant read in code or source, and what the software therefore assumes the board does; **inferred** and **unknown** as in [AGENTS.md](../../AGENTS.md#7-published-documents). **Established** and **observed** are as in [AGENTS.md](../../AGENTS.md), and so is **approximation**. No claim is from a board.

## The registers

| Register | Number | Written value | Grade |
|---|---|---|---|
| SCRMSK1X | 0x147 | `((x2 - 1) & 0xffff) \| (x1 << 16)`: columns x1 to x2 - 1 of the box | software expectation (X server); same encoding as the kernel's clip words |
| SCRMSK1Y | 0x148 | `((H - 1 - y1) & 0xffff) \| ((H - y2) << 16)` with H the screen height: rows are counted from the bottom, so the box's high row is in the high half | software expectation |
| SCRMSK2 to 4 X/Y | 0x149 to 0x14e | same encoding; the X server never writes them; the kernel writes them for GL windows | software expectation (kernel) |
| WINMODE | 0x14f | 8 bits wide in the register test; the X server writes `0x11` (bit 0 = mask 1 enabled, bit 4 = keep pixels inside mask 1) or `0` (no mask) | software expectation |
| PP1WINMODE | 0x17b | the clip-ID and window-origin word of [PP1.h](../../devices/pp1/PP1.h): 0 for the X server's drawing, `0xc00` while it paints clip IDs | software expectation |

The diagnostic's register test gives the widths: WINMODE 8 bits, each SCRMSK 32 bits. That fits four enable bits and four inside-or-outside bits. **Software expectation** for the widths.

## The X server clips 2D drawing one rectangle at a time

`mgrasPolyFillRectSolid` (0x5e36dc58), `mgrasStippledFillRect`, `mgrasLineSS` and the glyph routines use the same device sequence, in this order (decoded from the stores):

1. Set the fill state: IR_ALIAS 0x18, FILLMODE, PP1FILLMODE, colour masks, colour, DRB pointers (see [text-and-8bit-modes.md](text-and-8bit-modes.md)).
2. Load SCRMSK1X and SCRMSK1Y from a clip box (a record of four 16-bit values: x1, y1, x2, y2), write WINMODE `0x11`, then BLOCK_XYSTARTI and BLOCK_XYENDI (execute) for the primitive's rectangle, offset by the drawable's origin.
3. WINMODE 0 afterwards.

That a clip box is loaded and WINMODE set and cleared around the blocks is **software expectation** as the stores. That the code repeats this for each clip box of the window's list is **inferred** from its branch structure (the loop was not traced in full).

`mgrasDrawSolidRects` (0x5e364ba0) writes no mask at all: it sends BLOCK_XYSTARTI and BLOCK_XYENDI per box, so its boxes are already clipped by the caller (**inferred**). If the repetition per clip box holds, the number of clip rectangles is unlimited and the four-mask limit never applies to the X server's 2D path (**inferred**); the cost is one SCRMSK pair and a WINMODE write per clip box per primitive.

**Consequence for a driver.** Clip a 2D primitive against its `CLIPOBJ` rectangles either in software and send only already-clipped blocks, or with the mask 1 sequence above. Never use mask 2 to 4 or the clip-ID plane for 2D work.

## GL windows: the kernel's four masks and the clip-ID fallback

Kernel (`MgrasValidateClip`, from [gl-commands.md](../opengl/gl-commands.md#kernel-context-image-and-eviction), software expectation there): one to four visible rectangles get mode 1 and one enable bit each; five or more get mode 1 and no enables (`0x10`); the null clip is mode 2 with enables 3, both of rectangles 0 and 1 the whole screen, `0x23`, and word 2 `0x04000000`; with a clip ID in the window record the pixel-processor word is `(x & 3) | (y & 3) << 2 | 1 << (4 + id)`.

**What bounds a window with five or more visible rectangles: the clip-ID plane (inferred; the match is software expectation as a word the kernel sends).** The X server decides whether a window needs a clip ID in `mgrasNeedCID` (0x5e4a4f3c). Decoded here:

1. Let n be the number of boxes of the window's clip list (1 when it has none). n below 2 needs no ID. n above 16 always needs one. **Software expectation.**
2. For n from 2 to 16 the routine builds a second region through two entries of the screen's region-function table (offsets +0x154 and +0x16c of the table, not resolved to names) from the window's clip list. It takes the box count m of the result. If m is 3 it scans the boxes for one whose first halfword is zero; two such boxes send it to the check below, otherwise it falls to the m test. If m is 0 or 4 and above it calls one more table entry (+0x160) and a helper whose result decides: a positive result means no ID, a non-positive one means an ID (the disassembler labels the helper `mgrasPolyGlyphBltTE9`, which cannot be right for a region test; the target is unresolved). For m of 1 and 2 (and 3 without two zero-first boxes) no ID is needed. **Software expectation** as control flow; the table entries are unnamed, so what the reduced region is (the part of the window outside what the four masks hold, or the region minus the masks) is **unknown**. The existing reading that the routine asks whether the visible area fits four masks is **inferred**.
3. `FindFreeCID` (0x5e38efc0) hands out the first free ID of 1 to 3 (software expectation; the allocation arrays were not traced further here).
4. `mgrasDrawCID` (0x5e4a5d28) paints the window's boxes into the clip-ID plane: IR_ALIAS 0x18, FILLMODE `0x100000` (fast fill), ColorMaskLSBsA and B 0, ColorMaskMSBs `0xff`, PP1WINMODE `0xc00`, PIXcolorG and B 0, PIXcolorR the ID, PP1FILLMODE `0x142600`, then BLOCK_XYSTARTI and BLOCK_XYENDI (execute) per box. **Software expectation.** `mgrasValidateClip` (0x5e4a3890) in the X server sends block fills with ColorMaskMSBs `0xf0`, then `0xff`, PP1WINMODE `0xc00` and PIXcolor 0 (**software expectation** as stores; its purpose, clearing and reloading the ID plane for a window, is **inferred**).
5. The kernel's PP1WINMODE for a GL window with ID i has bit 4 + i set. A pixel is drawn only when the stored ID matches. The match rule and where the two ID bits live are **inferred** ([PP1.h](../../devices/pp1/PP1.h): "Clip IDs").

So for a GL window the answer to "what bounds it" is the clip-ID match, and to "what does a second window's drawing do over an ID plane the X server painted" is "is rejected where IDs differ". A driver without GL windows never sets PP1WINMODE bits above 0xc00 and never needs this.

### How mode 2 behaves

The kernel sends mode 2 only for the null clip (the window has no visible area): `0x23` as word 3, so enables on masks 1 and 2 and the value 2 in the mode nibble, both masks the whole screen. Two readings both make it draw nothing:

- Raw copy of the nibble into WINMODE bits 7:4: mask 2 "inside" and mask 1 "outside" (the library and kernel initialise the inside-or-outside fields to "out", so "in" is 1). Mask 1 outside a whole-screen mask rejects every pixel. Draws nothing.
- Mode as a polarity: mode 1 means the enabled masks are inside masks, mode 2 means they are outside masks. Outside both whole-screen masks is nothing.

For mode 1 with two to four rectangles the raw reading would make masks 2 to 4 "outside" masks (the nibble is 1, so only bit 4 is set), which would carve the other rectangles out of the first; so the raw reading cannot be what the board does for multi-rectangle windows. Either the host-interface program translates the mode into WINMODE (the polarity reading is the simpler translation) or the hardware combines enabled inside masks as a union. **Inferred**; the program's context-clip handler would settle it ([hq4-host-interface.md](../kernel/hq4-host-interface.md) and gr4 `ecd1edf` say why the program is not decoded). A driver that supplies its own clip words only needs these two modes.

## Implementer checklist

1. 2D: for each primitive and each clip rectangle, write SCRMSK1X and SCRMSK1Y from the box, WINMODE `0x11`, execute the primitive, end with WINMODE 0. Keep PP1WINMODE 0.
2. Do not use masks 2 to 4 or clip IDs for 2D.
3. GL windows (later): one to four visible rectangles go in the kernel clip words with mode 1 and enable bits; the null clip is mode 2 with `0x23`; five or more need the clip-ID plane (`mgrasDrawCID` sequence above) and PP1WINMODE bit 4 + ID.
4. Rows in the masks count from the bottom of the screen; columns are start to end minus one.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| What the reduced region in `mgrasNeedCID` is, and the three table entries it calls | The initialiser of the screen region-function table in `mgrasInit`; resolving those table slots |
| The exact semantics of WINMODE's inside-or-outside bits when several masks are enabled | A multi-mask draw on a board or model, or the host-interface program's context-clip handler once decoded |
| Whether mode 1 is translated by the program or the hardware | Same |
| Where the two clip-ID bits live in RDRAM and whether they are per buffer | PP1's description (not held); a board read after `mgrasDrawCID` |
| The limit, if any, on transitions per line when the clip-ID plane is not used but the DID tables are ([cursor-and-did.md](../../devices/vc3/cursor-and-did.md)) | `vc3LoadDIDTable` (0x5e36772c) decoded; the m2c output of that routine is not usable |
| The window-ID allocation policy | `SetDIDMode` (0x5e3921f8), `cmapDID` (0x5e38fed8) and `rrmSetReservedDID` read |
