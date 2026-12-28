# RE4 triangle set-up, pixel storage and the register 0x268 packet

Also searched as: raster engine, Raster Engine 4, RSS, raster subsystem, RE4 set-up registers, area opcode,
`0x1a6804`, `Z_HI_LOW`, pixel type word, RDRAM page, 36-bit pixel word, buffer layout register `0x16e`, 4,4,4,4
visual, RGB12 pixel.

What the geometry engine hands RE4 for a triangle, how pixels sit in the board's RDRAM, the pixel type words
software sends, and the one-word packet to register `0x268`. The registers are listed in [registers.md](registers.md).
Which engine takes which row is on [MGRAS two-engine boards](../mgras/two-re.md); the arithmetic reference is
[MGRAS raster arithmetic](../mgras/raster-reference.md).

## Sources and grades

The register layout is from the public gr4 workspace ("gr4" on this page means that earlier workspace, not this repository; commit `494e4f78558ecdc06f4f43fa77d5c99fcd95b4a2`, `RE4.h`,
`GE11.h`, `PP1.h`, `MGRAS.h`), which derived it from the diagnostic's host-side routines and traces of IRIX 6.5.22
on its own Indigo2 emulator, so each row is **inferred** unless marked. Precisions come from the OCTANE Technical
Report (PDF page 75, page 88) and are **established**. The 6.5.30 values come from the shipped kernel `mgras.a`
member, the client `libGLcore.so` and the X server `impactsr.so`, read by disassembly: what the code writes is
**established** as the software's expectation, what the board does with it is **inferred**.

## Triangle set-up: what RE4 receives

**Inferred.** The geometry engine does the set-up; RE4 has no divider (gr4's reason, not the report's). The engine
computes edge slopes and attribute gradients, loads them into RE4's double-buffered registers and starts the area
with one instruction-register write. RE4 then walks the triangle top to bottom, one span a clock. **Established**
by the report: 8 bits of subpixel position, colour iterated in 12 bits, Z in 24. Vertices are sorted by window y:
C top, B middle, A bottom.

| Register | Contents |
|---|---|
| `0x000`, `0x001` | x of the major and upper minor edges at the first scanline, each an IEEE single plus 49151.5 |
| `0x002` | x of the lower minor edge at the scanline of B, same encoding |
| `0x003`, `0x004`, `0x005` | y of C, B and A, same encoding |
| `0x006`/`0x007`, `0x008`/`0x009`, `0x00a`/`0x00b` | dx/dy of C to A, C to B and B to A, signed 64-bit with 24 fraction bits, high word first |
| `0x05c` to `0x05f` | red, green, blue and alpha at the first pixel, 12.12 fixed point (value times `0xfff000`) |
| `0x060` to `0x067` | per component, the step down the major edge and the step along a span |
| `0x068`/`0x069`, `0x06a`/`0x06b`, `0x06c`/`0x06d` | Z at the first pixel, its step along a span and its step down the edge, 64-bit, value times `0x1000` |
| `0x080` to `0x08c`, `0x0c0` to `0x0cb` | texture iterators (s/w, t/w, 1/w and steps) and texture scale; see [texture-path.md](../te1/texture-path.md) |

- Adding 49151.5 puts any on-screen coordinate in [32768, 65536), where a single's 23-bit mantissa holds 15 integer
  bits and 8 fraction bits; RE4 takes those bits as a fixed-point position with 8 subpixel bits. The same bias
  appears in the client's raster-position encoding, which corroborates the bias but not these registers.
- The first scanline is floor(y of C). Each edge's start x is its top vertex's x plus its slope times the distance
  down to the scanline.
- The engine compares the major edge's x at B's height with B's x. If it is not to the right, the opcode is area
  left to right (0); otherwise right to left (1). The instruction write has set-up bit 4 clear, unlike blocks and
  integer lines, whose set-up RE4 does itself.
- The starting colour is the plane's value at ceil(x0) for left to right, floor(x0) for right to left. The span step
  is negated for right to left. The edge step is the y gradient plus the truncated major slope times the span step,
  less one span step when direction and slope sign disagree. Z follows the same rule.

**Texture iterators** (**established** as what the IRIX 6.5.7 diagnostic writes; what the chip does with the words
is **inferred**). Each value and step is one signed 64-bit integer, high word in the `_U` register and low word in
`_L`; carries cross the word boundary. The scales are:

| Registers | Value | Scale |
|---|---|---|
| `0x080` to `0x083`, `0x0c0` to `0x0cb` | S/W, T/W and their edge, x and y steps | 2^12 |
| `0x084`/`0x085`, `0x08a`/`0x08b` | 1/W and its y step | 2^12 |
| `0x086` to `0x089` | 1/W edge and x steps | 2^24 |

So the 1/W edge and x steps carry 12 more fraction bits than 1/W itself. The diagnostic's warped texture mode uses
2^17 (S, T), 2^29 (the S and T edge steps and their x steps) and 2^37 (the rest).

The register words stored in the diagnostic's ten triangle texture tests (24 triangles) follow the same rule, and the
colour set-up's edge rule: with n the major slope truncated toward zero, x' the x step of a left-to-right triangle
(the negated x-step register otherwise) and x the x-step register, edge = y + n x', less x when the direction and the
slope sign disagree. S and T match to two units; 1/W matches with the y step shifted left 12. In the perspective
test, whose x step of 1/W is zero, the edge step is `0x4d63fcde4` and the y step `0x4d63fc`.

The chip divides S/W and T/W by 1/W, so a binary point common to all three cancels and only the relative scales
matter; with S/W, T/W and 1/W all at 2^12, the quotient is in texels with the extra fraction bits the diagnostic multiplies s by
(up to 7). Before converting, the diagnostic rescales the three vertices' 1/w so that the largest is about 2^18 - 1.
Its set-up routine for hand-drawn triangles works in unsigned integers and, in what is apparently a slip, does not
scale t to texels, so take the formats from it and not the arithmetic.

**Unknown:** how many bits of each word the chip keeps. The diagnostic's register test compares 25 bits of each
`_U` word and 26 of each `_L` word, but its writes use all 32 bits of `_L`. Reading a pair back on a board with single
bits set would settle it.

**The engine program** holds the +49151.5 bias as a float immediate (**established**, 6.5.0 `mgras_ge.hex`, words
`0x7b6e`, `0x7d4c`, `0x7d4e`, `0x8e20`, `0xc44b`), but none of those words is in a triangle set-up module, and the
colour scale `0xfff000` as a float is in no 32-bit immediate of that program. The untextured set-up modules `triflatz`,
`trigeom` and `trirgbz` (words `0x2956` to `0x2b39`) hold no nonzero 32-bit immediate, so none of them loads a float
scale directly.

**Unknown.** The rounding RE4 applies to the fixed-point values (a board trace would settle it), and how the engine
program rounds its set-up: several of the operations its set-up modules use are not decoded
([GE11.h](../ge11/GE11.h)). RE4 sees only the resulting register words, so this matters to a model of the geometry
engine's program and not to one of RE4. Decoding those operations, or a trace of the register writes the program makes
for one known textured triangle, would settle it.

## Pixel storage

**Inferred** (gr4), except where the report is cited.

- RDRAM bytes are 9 bits. Pixel memory is a set of whole-screen buffers of one 36-bit word a pixel (four 9-bit
  bytes) and an overlay buffer of 9 bits a pixel. A buffer is a run of 2 KiB RDRAM pages, named by its first page.
- One page per RDRAM holds a 192 by 16 tile of one raster engine's rows. A 36-bit buffer takes
  `ceil(width / 192) * (height / REs / 16)` pages: 448 at 1280 by 1024 with one RE, 288 at 1024 by 768. An overlay
  page holds 768 by 16 pixels, so an overlay buffer takes 128 pages at 1280 by 1024. Each 2 MB RDRAM has 1,024
  pages, and two 36-bit buffers plus the overlay fill exactly 1,024, matching the report's buffer count for 12 MB of
  pixel memory (two 36-bit and one 9-bit; **established**, PDF page 88).
- At 1280 by 1024 with one RE the PROM timing table and the 6.5.22 X server put the depth-and-stencil buffer at page
  0, the overlay at `0x1c0` and the main buffer at `0x240`. The draw-buffer pointer register `0x16d` takes a page in
  bits 9:0 and a second buffer's in bits 19:10. The display interface's register 0 holds scanout pointers (main in
  9:0, second in 19:10, overlay in 31:20; `0x1c0c8240` at 1280 by 1024); the second field's meaning is unconfirmed.
- The buffer layout register `0x16e`: bits 1:0 overlay tiles across (`ceil(width / 768)`), bits 5:2 36-bit tiles
  across (`ceil(width / 192)`), bits 7:6 the RE count less one, bits 9:8 a DMA line-count mask, bit 10 clear enabling
  automatic flushing. IRIX 6.5.22 writes `0x9000031a` on a one-RE board and `0x9000025a` on a two-RE board at 1024 by
  768. The top byte is a leftover stack word in the kernel's writer, not a chosen setting (inferred; whether the chip latches it is
  unknown, see [the DRB size note](../pp1/behaviour.md#drb-size-register-the-top-bits)).
- Two REs: each lays out its own rows (row y belongs to RE y mod 2) as one RE lays out all rows, so a buffer takes
  half the pages per RE and one pointer names the same buffer on both. Writes broadcast to both, and each draws only
  its own rows.

## Pixel type words and plane masks

The pixel-processor fill-mode pixel type field and masks that IRIX 6.5.22 sends (**inferred**, traces):

| Visual | Pixel type word | Layout |
|---|---|---|
| RGBA 4,4,4,4, double-buffered | `0` | two 16-bit pixels a word: buffer A's RGB in 11:0 and alpha in 27:24, buffer B's in 23:12 and 31:28; red lowest. Masks `0x0f000fff` (A), `0xf0fff000` (B) |
| RGBA 5,5,5,1, double-buffered | `0x100` | 15-bit RGB halves in 14:0 and 29:15, alpha bits 30 and 31; masks `0x40007fff`, `0xbfff8000`. Component order inside the 15 bits unknown |
| RGBA 8,8,8,8 | `0x2200` | one buffer a page, masks all ones |
| RGB 12,12,12 | `0x2300` | 36 bits: top 8 bits of each component in 7:0, 15:8, 23:16, low nibbles in 35:24; which nibble goes where is gr4's guess. The X server fills 24-bit windows with this type too |
| 12-bit colour index | `0x400` | masks `0xfff` (A), `0xfff000` (B) |
| 8-bit colour index | `0x600` (or `0x500`) | masks `0xff`, `0xff000` |

The 12-bit pair formats double-buffer inside one word rather than on a second page, even where a second page fits.
The plane-mask registers
split as 31:0 for planes A and B (`0x163`, `0x164`) and 35:32 in `0x162`, which also masks the overlay index.

The diagnostic's RDRAM readback of an RGB 12,12,12 pixel is a different view: two 18-bit words with the components
interleaved from bit 0 as green, red, blue, most significant first, the first word holding component bits 11:6 and the
second bits 5:0 (**established** as the diagnostic's decode, IRIX 6.5.7 diagnostic source).

**Depth and stencil.** The only layout IRIX 6.5.22 offers is 24-bit depth with 8-bit stencil in one 32-bit word,
depth in 23:0 and stencil in 31:24. A depth `glReadPixels` returns `Z << 8 | Z >> 16` (full 32-bit scale) and a
stencil read the top byte.

**Overlay writes.** The 6.5.22 X server writes the overlay with pixel type 5 and draw field `0x4f`, low plane masks
0, and `0x162` equal to `0xf0` for overlay visuals (values 0 to 15) or `0x70` for pop-up menus (0 to 3).

**Unknown.** The nibble placement for the 12-bit and 4,4,4,4 layouts, and the component order of the 15-bit mode. A
board read-back of a known 4,4,4,4 or RGB12 pattern would settle them.

## Dither

**Established** (negative, of the software): none of `mgras.a`, the client `libGLcore.so`, the X server
`impactsr.so` or the IP30 diagnostic holds a board dither matrix. A search of every loaded byte for a 4 by 4 or
8 by 8 threshold table (permutations of 0 to 15 or 0 to 63 as bytes, halves or words) found only the client's own
software-renderer table (used by its generic span code, not the MGRAS path) and an X server table of 0 to 15 in
transposed order. The diagnostic has a dither test but no table. The shipped host-interface and GE11 images hold no
such permutation either, and neither they nor the host-interface listing contain the word "dither". The 6.5.30 tree
ships no RE4 or pixel-processor microcode. The same search of `ge11_revB_HQ4.bin` and `hq3_revB_HQ4.bin` also tried floats scaled by 1, 1/16, 1/17, 1/32, 1/64 and 1/65 and found nothing; `mg_dither` has options for anti-aliasing, colour index and dither off.

The pixel processor does the dithering (**established**, OCTANE Technical Report p. 4-12, as
[the raster reference](../mgras/raster-reference.md#13-dither) cites it), and the diagnostic's dither test turns on two
dither-enable fields of the PP1 fill mode (**established**, IRIX 6.5.7 diagnostic source;
no held header places their bits). **Unknown:** the bit
positions and the pattern (the 4 by 4 ordered matrix on the raster reference is a fit, not a held table). A board
read-back of a dithered ramp with each fill-mode bit set in turn would settle both.

## RE4 registers not covered elsewhere

| Register | Reading | Grade |
|---|---|---|
| `0x140`, `0x141` | background colour for opaque stipples and glyphs; see [2d-transactions.md](2d-transactions.md) for the public driver's byte placement | inferred |
| `0x147` to `0x14e`, `0x14f` | four screen masks (an x-range then a y-range register each) and the window mode that enables them; see [clipping](../../software/xsgi/clip-and-window-ids.md) | first mask established, masks 2 to 4 inferred |
| `0x00c` to `0x012`, `0x146` | antialiased-line start, end, deltas, subpixel adjustment and configuration | roles inferred, formats unknown |
| `0x040` to `0x044` | integer line start and end (y in 31:16, x in 15:0), two error increments, initial error with octant; RE4 computes these itself when set-up bit is set | inferred |
| `0x048`, `0x049` | block move delta (dy, dx) and saved octant; block copy's grammar stays unknown | inferred |
| `0x15a`, `0x15b` | line stipple pattern (a full 32-bit word; [the register page](registers.md#register-line_stipple_pattern)) and stipple control (count, repeat and length fields) | established (pattern width, as software writes it); inferred (control fields) |
| `0x15e`, `0x15f` | RE status and a context toggle strobe | inferred |

The window mode: the kernel builds it from the mask enables in bits 3:0 (mask k sets bit k minus 1) OR `1 << 4`, so
windows of one to four rectangles get `0x11`, `0x13`, `0x17`, `0x1f`; another path writes `0x23`. The IRIX 6.5.7 PROM
graphics library names four inside-or-outside flags beside the four enables and starts all four at "out"
(**established** for the names), and the X server's `0x11` puts mask 1's flag at bit 4
([clipping](../../software/xsgi/clip-and-window-ids.md)). **Inferred:** the flags of masks 2 to 4 are bits 5 to 7, 1
meaning inside. The kernel's words are context-image words, and whether the geometry engine copies them unchanged into
this register is **unknown**. Copied unchanged, `0x13` to `0x1f` would keep pixels inside mask 1 and outside the other
enabled masks. That fits traced context images holding the whole window in mask 1 and each covered part in a later mask
(software expectation seen in a model run, QEMU `docs/system/mips/sgi/hardware/mgras.rst` at `632d1149b12c`), but not
a reading of the masks as separate visible rectangles
([the covered-window sample](../../software/opengl/gl-commands.md#kernel-context-image-and-eviction)). **Unknown:**
which the board does, what `0x23` does and how overlapping masks combine; a board read-back of a fill under each word
would settle it.

**Start-up values.** The IRIX 6.5.7 PROM graphics library writes, as software start values
and not hardware resets: scissor registers all ones, window origin 0, texture-environment and fog colours 0, the four
screen masks to the last pixel of the screen, window mode with no mask enabled, transfer masks and line stipple
pattern all ones, stipple length `0xf` with counts 0, Z 0, and a transfer mode with only the read-mask flag set among
the flags (**established** as writes).

## The one-word packet to register 0x268

The PROM and the kernel both send `0x001a6804` with payload 0 to the main port. The diagnostic's register table is at
`0xa800000020933d68` in the shipped `ide.IP30`.

| Fact | Grade | Basis |
|---|---|---|
| The header decodes by the public framing, `0x00180004 \| reg << 8` with execute adding `0x400` to the register field (`0x00040000` in the header word, as in the worked packets on [the 2D transactions page](2d-transactions.md#numeric-fifo-packets)), as a state write of one word to register `0x268`: `0x1a68` is `0x1800 \| 0x268`, execute clear, count 4 | established as arithmetic | the two public drivers build the header this way for registers up to 9 bits |
| Register `0x268` is named in the diagnostic's table as `Z_HI_LOW`, mask `0x7ff`; the other `0x2xx` entries are the `0x0xx` pair each plus `0x200` | established as a name | the diagnostic's table |
| The diagnostic writes `0x268` as a double store of two data words, and its register table names it as the double view of `0x068` (`Z_HI`, mask `0x7ff`) with `0x069` (`Z_LOW`, mask `0x3ffffff`) | established: the first word goes to `0x068`, the second to `0x069` | the diagnostic's start-up code and table, and its raster register test, which reads the pair back ([command formats](../../software/opengl/gl-commands.md)) |
| The register field of a header is bits 9:0, bit 10 is execute, bit 11 is set by every public driver | established as the software's use; the board's decode is unknown | the diagnostic's formula, PROM and kernel packets |
| Whether bit 9 is a register-number bit or selects the paired view of `n & 0x1ff` | unknown, not observable | every defined register behaves identically under either reading |
| Registers `0x2d0` to `0x3ff` exist | unknown | no source names one; the host window `0x02c000` to `0x02cfff` holds 1,024 slots, so it does not bound the count |
| One boot sends the packet 10 times: 6 from the PROM (3 from payload offset `0x3f680`, 3 from `0x405f4`; the PROM ran more than once) and 4 from the kernel (two after a context switch has begun); always last in a run that resets raster state to defaults | emulator-run evidence: model behaviour, not hardware, so inferred | the sender attribution is from guest traffic on an emulated board |
| The run writes `0x069` but not `0x068`, so `0x268` plausibly supplies the high word | inferred | the run's register list |
| What a four-byte write to `0x268` does (high word only, or both words with the low zero-extended) | unknown | the diagnostic's header formula always carries one data word |
| The reset value of `0x268`, `0x068`, `0x069`; whether `0x268` reads back; what a write to an unimplemented register does; whether `0x268` broadcasts to both REs or follows the select in `0x112` bits 1:0 | unknown | no source states them |

A board would answer these with a few single-register reads and writes (read `0x068`, `0x069`, `0x268` after a cold
reset and after the PROM run; write `0x069` a known value, send the four-byte `0x268` write of 0 and read `0x069`;
write one unnamed register and read the host-interface error status). That test needs an agreed proposal first.

## Host reads through the data port

**Established** as the software's order, from the 6.5.30 X server's pixel-read routine (`mgrasReadPixels` in
`impactsr.so`). The server reads a small box, such as the pixel under the pointer, through RE4's data port rather than
by DMA. Register names are those of the public OpenBSD `impactreg.h`.

- It waits for the RE4 status word `0x02c578` bit 8, writes CONFIG (`0x112`) `0xca4`, XYWIN 0, PIXCMD (`0x160`) 2,
  pixel-processor fill mode `0x500`, the colour masks, the draw-buffer pointers `0x90240`, the box in the block start and
  end registers (hardware rows), XFRSIZE (`0x153`) and XFRCOUNTERS (`0x158`) as `height << 16 | width`, XFRMODE (`0x159`)
  `0x8000`, FILLMODE `0x800000`, IR_ALIAS `0x18`, XFRCONTROL (`0x102`) `0xa` and GLINE_XSTARTF 1, executes IR_ALIAS,
  reads the data, then writes XFRCONTROL 0 and restores CONFIG `0xcac` and XYWIN.
- The data comes as 8-byte units, each read as `0x02d1c0` then `0x02c1c4`, the first word stored first; each row's
  bytes are counted down by eight.
- The server's DMA reads instead write XFRCONTROL `8`, XFRMODE `0x1c000` and FILLMODE `0x1000000` and kick through the
  descriptors.

The XFRCONTROL field names (bit 0 DMA start, bit 1 programmed-I/O start, bit 3 read) are established in the [register table](registers.md). **Inferred:** `0xa` is a read through the data port, `0x8` a
DMA read, `0x2` alone a transfer to the screen that starts no read; a unit carries two 4-byte pixels in the DMA read's
form (red in bits 7:0); rows run top first. **Unknown:** which of the two reads advances the transfer (software always
reads in order), and the one-byte form and any XFRMODE other than `0x8000`. A trace of the server reading a box of
one-byte pixels would settle them.

## What starts a raster DMA read

For a board-to-host read the guest arms the raster side with XFRCONTROL (`0x102`), kicks the host DMA (`0x00080b04`
and a kick byte), writes XFRCONTROL again and polls the DMA status at `0x020200`. **Established** as orders:

| Caller | Order |
|---|---|
| Octane X server, 6.5.22 | raster-interface register 6 (`0x000a0604`) = `0xa`; XFRCONTROL 8; kick header `0x00080b04` then kick word `0xb9`; XFRCONTROL 9; poll `0x020200` until 0; XFRCONTROL 0 |
| Indigo2 X server, 6.5.0 module | descriptor and page-list words; kick `0xbf` before the arming (slot 3 read); FILLMODE `0x01000000`; register 6 = `0xa`; XFRCONTROL 8; GLINE_XSTARTF 1; IR_ALIAS execute `0x18`; XFRCONTROL 9 |
| Indigo2 X server write | register 6 = `0xc`; GLINE_XSTARTF 1; IR_ALIAS execute `0x18`; XFRCONTROL 1; descriptor and page list; kick `0xb7` and the sync token `0x000e0400` |
| GL client read, 6.5.30 | register 6 = `0xa`; kick `(slot << 1) \| 0xb9`; flag clear; register 5 (`0x000a0504`) = the slot; sync token. No XFRCONTROL write in the DMA form |

**Inferred** (one comment in [`HQ3.h`](../hq3/HQ3.h), above the GE11 ERAM access tokens, and nothing else): the kernel
reads GE memory (ERAM) back to the host by arming a board-to-host DMA first (a start word with bit 3 set, one line of
`count * 4` bytes through the kernel's page table), then sending a GE pass-through token (`0xFC`) with the ERAM address and
the count rounded up to even, then a command token. The note names no XFRCONTROL write. That none is sent is not shown, only
unmentioned, and the path is GE-side, with no raster-side start. The kernel's read and the GL client's read are the two
callers that kick a read and never write a 9 (the client writes register 5 instead, **established**; the kernel's case is
inferred from this reading alone). The client's register 5 word as the emulator names it, `0x4009`, was not found in the
sources read, and the 6.5.30 listing writes the slot there; that register 5 is a start is **inferred** from its place after
the kick in a read and before it in a write. No caller read writes a 9 before the kick (**established** for the callers
read; the Octane X server's own DMA read routine in `impactsr.so` was not read).

The IRIX 6.5.7 diagnostic's own raster read writes `8`, the IR alias, then `9`, and its author's note says the DMA
starts after the last write ([raster DMA read start](../../software/opengl/gl-commands.md#raster-dma-read-start),
software expectation).

Register 6 is a DMA type word of class `0x0a` (the public driver names it and writes `0xc` for host to board, `0xa` for
reads); its bits are **unknown**. What starts the transfer is **unknown**: the one rule that fits every order is that it
runs once both the host kick and the raster-side start (XFRCONTROL with bit 0, or the client's register 5 write) have
happened. The Indigo2 module kicks a read before arming it, so "start at an armed kick" is not the whole rule; the write
orders send XFRCONTROL 1 before the kick, so "start at the 9 alone" is not either. What the board does with a 9 after the
transfer ran, or before any kick, is **unknown** (no traced caller sends either). The DMA-status masks software tests
differ by caller (`0x162f` for an Indigo2 read, `0x1eff` before a client read and `0x1f` for done, `0x1f` and `0x200` in the Octane diagnostic, `0x1f` (done) and `0x1eff` (ready) in the public X.Org driver); the bits' meanings are
**unknown**. A board would settle the start with one four-byte read in which a pixel is repainted between the kick and the 9.
