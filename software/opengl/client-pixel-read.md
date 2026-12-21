# MGRAS client pixel reads: glReadPixels, glCopyPixels and XImage reads

What the stock IRIX 6.5.30 OpenGL client (`IP27GR532` `libGLcore.so`, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`, dynamic symbols only) and the X server write to
the board to read pixels back, which register signatures the captured reads carry, how the transfer is split, and
what stays unknown. The command words and headers are in [the GL command stream](gl-commands.md) and
[per-call details](gl-command-details.md); the X server's own read path and the data-port unit layout are in
[HQ4 image writes](../kernel/hq4-image-write.md) and [PIO readback](../kernel/pio-readback-and-texture-load.md).

Also searched as: `glReadPixels` on IMPACT, `glCopyPixels`, `__glMgrim_ReadPixels`, `__glMgrDoReadPixels`,
`__glMgrRE4DMARd`, `__glMgrRE4PIORd`, `__glMgrFastCopyPixels`, tokens `0x9600` `0x9700` `0xdb04` `0x8f08` `0x8e70`
`0xda00`, class-A registers, XFRSIZE, XFRCOUNTERS, XFRMODE `0x159`, BYTE_XFER_PACKING, XImage readback, single-row
read, 41+7 split, descriptor pitch.

## Grades and sources

Words and routines are read from the listing of that library (names are its dynamic symbols; all offsets are
addresses in that object); decoded stream values come from model runs of stock IRIX 6.5.30 guests under an
emulator with the model's port writes traced. A model run shows what the client sends, never what a board returns;
nothing here measures a physical board's answer. **Software expectation** means the listing or a decoded stream shows the
word; **inferred** means a reading another reading survives; **unknown** says what settles it.

## glReadPixels

`__glMgrim_ReadPixels` (`0xd9697d0`) rejects a negative width or height with `GL_INVALID_VALUE`, a read from an
unavailable buffer with `GL_INVALID_OPERATION`, builds a pixel descriptor (`__glMgrMakePixelDesc`, `__glMgrMakeTiles`,
`__glMgrMakePages` to lock the user's buffer), writes `0x00009600`, calls `__glMgrDoReadPixels` (`0xd9688d0`, 958
instructions) in that store's delay slot and afterwards writes `0x00009700` (`0xd969928`, `0xd969958`).

| Step | Words, in order | Where | Label |
| --- | --- | --- | --- |
| bracket | `0x00009600` before, `0x00009700` after the whole read | `0xd969924`, `0xd969958` | software expectation as words; that they open and close a read is inferred from position (no payload) |
| settle the pipe | `__glMgrim_Finish` (HQ status `0x020000` bit 1 poll) once at entry when the RE-count byte of the context's shadow block (`-0x6114`) is 2 or more, and again at the top of `__glMgrRE4DMARd` and `__glMgrRE4PIORd` on every read | `0xd968938`, `0xd968dd0`, `0xd9c8528`, `0xd9c87a8` | software expectation |
| save | `0x0000d214` and five words: `0x11e23929`, `0x01000000`, context `+0x7c94`, `+0x7c98`, `2` | `__glMgrSaveRSS` `0xd9c8da0` called at `0xd968bbc` | software expectation as words (draw and texture loads use the same bracket); meanings unknown |
| parameter load | one `ERAM` push of `0x18d` into both lists, then a flush at the address held at `+0x3cc` of the shadow block | `0xd9bf260` at `0xd968bc8`, `0xd968bdc` | software expectation as words |
| window origin | one query, index from word `+0x414` of the shadow block, arguments `1, 1`; the answer's low and high 16 bits are signed offsets, bit 15 of the low half is tested and the read rectangle is clipped against `0..0x7ff` and the answer | `0xd968be8`-`0xd968cac` | software expectation as code; that the answer is the window's origin and clip is inferred; **which query index it is is unknown** (a load from a shadow block, not a constant) |
| path choice | `__glMgr_UseDMAForRead` (`0xd9c24c0`): true when descriptor byte `+0xc0` is nonzero; otherwise true when descriptor word `+0x1ac` has bit 24 set and the row byte count and stride are non-negative, or has bit 24 clear, bit 23 clear, a non-negative stride and the format is not `GL_BITMAP`. True selects `__glMgrRE4DMARd`, false `__glMgrRE4PIORd` | `0xd968a84`-`0xd968a94` | software expectation as code; what sets the descriptor bits (`__glMgrMakePixelDesc`) was not read |
| transfer mode word | context word `-0x65d4`, the `XFRMODE` (`0x159`) shadow: bits 7:4 are `format & 0xf` for the stencil, depth and colour formats; `GL_ABGR_EXT` (`0x8000`) sets `0x80` and clears `0xf0`; bits 16:14 come from a context byte at `+0x7c1d`; bit 18 and `0x701` are cleared | `0xd9689b0`-`0xd968a38`, `0xd968a64`-`0xd968a80` | software expectation as bit operations; that bits 7:4 name the format is inferred (the draw path's `0x159` words hold `0x80` for RGBA and `0x01` for colour indices) |
| flags | shadow-block word `0x98d0`: bit 0 set, bits 1 and 2 cleared, bit 3 set; word `0x9514`: bit 4 set, low nibble 8 | `0xd968b6c`-`0xd968bac` | software expectation as bit operations; meaning unknown |

Both read routines dispatch on the descriptor's format (word `+0x28`) and type (`+0x34`) (`0xd9c8540`-`0xd9c8780`).
**Software expectation.**

| Format and type | DMA reader | Label |
| --- | --- | --- |
| `GL_LUMINANCE`, `GL_LUMINANCE_ALPHA` | `func_d9c4c30`; pixels reduced on the host by `PackLuminanceData` (`0xd9c3350`) | dispatch software expectation; that the board returns colour and the host reduces it is inferred from the call after the read |
| other formats, `GL_BYTE` to `GL_UNSIGNED_INT` (`0x1400`-`0x1405`) | `func_d9c46d0` | software expectation |
| other formats, `GL_FLOAT` | `func_d9c49a0`, then `PackFloatData` (`0xd9c43e0`) on the host | dispatch software expectation; the host conversion is inferred from the name |
| packed types (`0x8032`-`0x8036`), `GL_BITMAP` | `func_d9c4c10`, `func_d9c4c20`, each a bare return | software expectation: the DMA reader does nothing; what the client then hands the application is unknown |

### The DMA read, in the order the client writes it

Each header is a command-FIFO word (port `0x120400`) followed by its payload words. The client writes raster
registers through `__glMgrRSSRegShadow` and `__glMgrRSSRegSet`, which queue register records and flush them as
the `0x7c08` and `0x7f08` blocks; they are not direct register writes.

| # | Words | Where | Label |
| --- | --- | --- | --- |
| 1 | records `0x153` (`XFRSIZE`) = `height << 16 | width`; `0x158` (`XFRCOUNTERS`) = the same; `0x159` (`XFRMODE`) = the mode word above with bits 10:8 from the destination's low three bits and bits 16:14 the alignment bits | `0xd9c4744`-`0xd9c4800` | software expectation as registers and layout (matches the X server's); the alignment arithmetic is inferred |
| 2 | records `0x46` (`BLOCKXYSTARTI`) = `x << 16 | y`; `0x47` (`BLOCKXYENDI`) = `(x + width - 1) << 16 | (y + height - 1)` | `0xd9c4810`-`0xd9c484c` | software expectation as words; that the high half is x is inferred from argument order (note `XFRSIZE` puts height high, so do not assume one convention for both) |
| 3 | `0x0000db04` and the `0x98d0` word | `0xd9c4868` | software expectation as words; meaning unknown |
| 4 | `0x000c0004` and the HQ pixel-format word: `0x200`, or when context byte `+0x478` is set `0x240 | (width - 1 & 3) << 2 | elementSize`, element size from `__glBytesPerElement(type)`, 1 to 3 | `0xd9c4864`-`0xd9c48c4`, `0xd9c3154` | software expectation as words; same token and form as the draw path's |
| 5 | when the destination's low three bits are nonzero: `0x0000f200`, then poll `0x020000` bit 0 (six unrolled reads) | `0xd9c30bc`-`0xd9c3140` | software expectation as words; why `0xf200` flushes is unknown |
| 6 | `0x00080004` and `0x80000000`; `0x00080404` and the descriptor pitch (`+0x98`); `0x00080504` and 0; `0x00080604` and the destination offset; `0x00080704` and the row count; `0x00080804` and the bytes per row | `0xd9c3158`-`0xd9c31a8` | software expectation as words; the class `0x0008` bank the draw path fills; that register `0x06` takes the buffer offset and `0x07` the row count is inferred from that bank's meaning |
| 7 | `0x000a0204` and bytes per row; `0x000a0304` and `height << 16 | width`; `0x000a0404` and the `XFRMODE` word as shadowed; `0x000a0604` and `0xa` | `0xd9c31b4`-`0xd9c31f8` | software expectation as words; class `0x000a` is the `0x28000` bank. **Unknown: what registers 2, 3, 4 and 6 of that bank do on a read.** `0xa` is not the X server's `XFRCONTROL` value for a DMA read (8) and the two may not be the same register |
| 8 | `0x00080b04` and kick `(slot << 1) | 0xb9`; flag clear `0x020018 <- 0x10000` (`0xd9c3208`); `0x000a0504` and `slot`; header `0x000e0400` | `0xd9c3210`-`0xd9c3224` | software expectation as words and order. The slot is 3, or 0 when descriptor byte `+0xc0` is set: kick `0xbf` or `0xb9`. Bit 4 is set, so these are raster-engine kicks even while a pixel draw waits. What `0x0a0504` selects is unknown. The last two words reach the FIFO as one 64-bit store (`__glMgrim_pipe` `0xdac6210`) |
| 9 | `0x000e0100`, then poll `0x020200 & 0x1eff == 0` | `0xd9c2fe0` | software expectation as words and poll; the mask's bits are unknown |
| 10 | after the kick: poll HQ status `0x020000` bit 1, then `0x0000da00` | `0xd9c4904`-`0xd9c4990` | software expectation as words |
| 11 | `0x000a0704` and 0; `0x000c0004` and `0xe00` | `0xd9c3268`-`0xd9c328c` | software expectation as words; the second restores the pixel format as the draw path does; whether this tail runs on the path of step 9 or only an earlier-exit path is unknown (it follows a tail call) |
| 12 | `0x0000d300` | `__glMgrRestoreRSS` `0xd9c8dd0` | software expectation |

When a descriptor size check fails the client calls its ioctl wrapper with request `0x6d67002b` and skips the wait
(`0xd9c3228`-`0xd9c32ac`): software expectation only as a branch.

Data returns by DMA into the application's own buffer: the descriptor carries the buffer's offset within the pages
the client locked and the kernel mapped into DMA slot 3 (or 0). **Inferred**: pixels arrive in the raster read's
4-byte form (red in bits 7:0), rows by the descriptor's pitch and bottom-up as the X server's read already is, and
the client converts or repacks on the host only for luminance, float and the `GL_ABGR_EXT` swap. **Unknown for every
format: whether the board packs three-byte or two-byte pixels itself**, because the only `XFRMODE` values the X
server sends are `0x8000` and `0x1c000`.

### The data-port read

`__glMgrRE4PIORd` (with `func_d9c4e90` and a sibling per type) sends the same raster records and the `0xdb04` word,
then `0x00008f08` and two zeros (`0xd9c52ec`-`0xd9c530c`), polls HQ status `0x020000` bit 0, polls `RESTATUS`
(`0x02c578`) bit 8 and reads the data as units, each `0x02d1c0` then `0x02c1c4` (`0xd9c4fe8`, `0xd9c5000`). That is
the port the X server's `mgrasReadPixels` uses (see [PIO readback](../kernel/pio-readback-and-texture-load.md)).
It also writes registers `0xc` and `0x15f` first (`0xd9c4f58`, `0xd9c4f74`), meaning unknown. Whether `0x8f08` is
the X server's `IR_ALIAS` execute is unknown. **Software expectation**: the register list, the poll order and the unit reads;
**inferred**: the box geometry and the unit layout, taken from the server's.

### glCopyPixels

`__glMgrim_CopyPixels` (`0xd96a6d0`) accepts `GL_COLOR`, `GL_DEPTH`, `GL_STENCIL` (`0x1800`-`0x1802`), builds a
pixel descriptor and calls `__glMgrCopyPixels` (`0xd968790`), which picks from context word `+0x1ac` (bits 11, 12 and
24) and the zoom query (`0xb07`):

- **Fast** (`__glMgrFastCopyPixels` `0xd967c50`): brackets with `__glMgrSaveTexmode` and `__glMgrSaveRSS`, calls
  `__glMgrInitRSSToRSS` (`0xd9653a0`, edits only the `XFRMODE` shadow), loads parameters by `ERAM` pushes and per
  tile (`__glMgrCopyTile` `0xd9677c0`) sends `0x00008e70` and 28 words, then about a dozen more words ending in the
  `0x98d0` word, a row count and flags (`0xd967a38`-`0xd967b18`). It restores with `0xd300` and the texmode restore
  and writes `0x00008600` at the end when context word `+0x104` has bit 0 set (`0xd967f68`). The copy happens on the
  board and returns no data. **The meaning of `0x8e70`'s words and of `0x8600` is unknown** (they drive a GE
  program).
- **Slow** (`__glMgrSlowCopyPixels` `0xd968150`): locks a single DMA pool, reads the source with
  `__glMgrDoReadPixels` bracketed by `0x9600` and `0x9700` (`0xd968368`-`0xd968398`), then draws the buffer back
  through `__glMgrSendPixels`, the `glDrawPixels` routine, at the raster position. Software expectation from the call graph.

Which path a call takes depends on descriptor bits not decoded; the condition is software expectation as code at
`0xd968790`-`0xd968860` and mapped to OpenGL state only as "zoom and substitution use the slow path" (inferred
from names). No capture holds a client `glCopyPixels` packet. What would settle the board's side: a trace of a
program that reads or copies pixels while the read kicks and `0x028004` are traced.

## What the captured reads sent

All values below are decoded from model runs of stock clients on an SI with texture option in an Origin 2000, IRIX
6.5.30, and are the client's words, not hardware meanings. Class-A registers 2, 3, 4 and 6 are the bank-`0x000a`
payloads of step 7; the raster registers are step 1 and 2.

| Request (ordinary RGBA, unsigned byte unless noted) | Class-A 2 / 3 / 4 / 6 | Descriptor pitch / rows / bytes per row | Notes |
| --- | --- | --- | --- |
| 1 x 1 | `4 / 0x00010001 / 0x00c00080 / 0xa` | 4 / 1 / 4 | |
| 2 x 2 | `8 / 0x00020002 / 0x00c00080 / 0xa` | 16 / 1 / 16 | |
| 2 x 1 | `8 / 0x00010002 / 0x00c00080 / 0xa` | 8 / 1 / 8 | raster endpoints `0x46=0x00000000`, `0x47=0x00010000` at the corner, `0x00010001` and `0x00020001` away from it |
| 1 x 2 | `4 / 0x00020001 / ...` | 4 / 2 / 4 | |
| 3 x 2 | `12 / 0x00020003 / ...` | 12 / 2 / 12 | |
| 2 x 3 | `8 / 0x00030002 / ...` | 24 / 1 / 24 | |
| 8 x 4 | `32 / 0x00040008 / ...` | 128 / 1 / 128 | |
| 1 x 1 and 2 x 2 on a double-buffered 15-bit visual, read at (4, 4) | `4` or `8 / 0x10001` or `0x20002 / 0x00400080 / 0xa` | 4 / 1 / 4 and 16 / 1 / 16 | raster bounds `0x40004` to `0x40004` and `0x40004` to `0x50005`; register 6 of the descriptor `0xd50`; read-buffer triple `(0, 0, 0x404)` |
| 1 x 1 at drawable (3, 3) | `4 / 0x00010001 / 0x00c00080 / 0xa` | 4 / 1 / 4 | bounds `0x00030003` to `0x00030003` |
| 1 x 1 on the 12-bit single-buffered visual at (100, 100), then (1100, 900) | `4 / 0x00010001 / 0x00400080 / 0xa`, then `... / 0x00400480 / 0xa` | 4 / 1 / 4 | destination offsets `0xe20` and `0xe24`; the transfer mode `0x159` equals register 4 in both |
| 41 x 1 then 7 x 1 (48-pixel row, byte or float input) | `0x00c10080` then `0x00c10480` | pitch 192 (and 256 in earlier captures) / 1 / 164 then 28 | destination offsets `0x310` and `0x3b4`; the second segment starts 164 bytes into the row |
| 41 x 1 + 7 x 1, 41 + 23 (widths 48 and 64) | signature/mode pairs `0xc10080` and `0xc10480` | pitch `0x100` | |

- In every bracketed read of the ordinary-RGBA captures register 4 was `0x00c00080` and register 6 `0xa`. A visual
  capture with a different probe showed `0x00400080` for the same sizes. The values differ between probes, so
  neither is a fixed property of the request shape. (**Observed**, a software signature, not a hardware meaning.)
- The captured reads fit `register 2 = 4 x width` and `register 3 = (height << 16) | width` (**inferred**, the
  ordinary client request).
- The descriptor is one row holding the whole rectangle (pitch and bytes per row equal `4 x width x height`) or one
  descriptor row per image row (`4 x width` each). Both layouts occur: 2 x 3 gave a single 24-byte row, 3 x 2 two
  12-byte rows.
- The window-origin query for the context answered `0x02fc0100` in the ordinary-pixel probe and `0x02f80100` (read as (256, 760)) in the XImage
  probe; each answer's halves are signed offsets (**inferred**, per the arithmetic above).
- **Bit `0x400` of register 4 and the mode word is inferred to record destination address bit 2**: the 4-mod-8
  destination (`0xe24`) used `0x00400480` where the 0-mod-8 destination used `0x00400080`, and the second segment of
  the split row (164 bytes in, 4 mod 8) uses `0xc10480` where the first uses `0xc10080`. A probe varying only the
  destination offset (0, 4, and 1 to 3 with `GL_PACK_ALIGNMENT` 1) would settle it. Unknown: the signature for
  other alignments, other sizes at 4 mod 8 and other visuals.
- Colour order in the returned bytes: for a 24-bit RGB drawable, bytes arrive as red, green, blue, `0xff` alpha when
  the visual has no alpha (the GL API's absent-alpha rule), and the 15-bit visual's alpha comes from its alpha bit
  (alpha storage was not available for the 12-bit RGB case; leave it unknown rather than treat `0xff` as
  hardware behaviour). The X server's unbracketed raster read packs a pixel as zero, blue, green, red; a bracketed
  client read that is not recognised and falls through to that path returns `00 ff 00 00` for a blue pixel
  (**observed** in a model run, where the pixel was blue and the probe read RGBA `0,255,0,0`).
- Row order: the first returned row is the lower Y of the requested rectangle; a nonzero window origin does not change
  the application coordinates (the public GL rule; the client's own origin arithmetic is above).
- A kernel context read-out kicked while a client sits inside its read bracket would find that client's stale
  signature registers. No capture shows a read-out inside a bracket. A capture of a client preempted between
  `0x9600` and `0x9700`, recording the kick byte and registers, would settle whether the board distinguishes the two.

### Further captured facts on reads

- In the ordinary-pixel probe the window-origin query was index `0x31f` and answered `0x02fc0100` (**observed** as the
  client's query; which shadow-block entry holds the index stays unknown, see the unknowns table). The same read
  programmed raster endpoints `0x46 = 0x00010001`, `0x47 = 0x00020002` for a 2 x 2 rectangle, with a one-row descriptor
  of 16 bytes and a 16-byte pitch.
- A read as large as 64 x 32 (2,048 pixels) is described as one flattened descriptor row, which exceeds one
  framebuffer row of pixels; a reader of the descriptor must check the logical rectangle, not the row length
  (**observed** shape, **inferred** reason).
- A bracketed read whose signature is not one the client is known to send must be treated as unsupported, never as
  the X server's unbracketed raster read: the two paths pack pixels differently (the unbracketed one yields zero,
  blue, green, red).
- Public GL rules the client follows for these reads (OpenGL 1.2.1, 14 October 1998): an RGBA read of a drawable
  with no alpha component returns 1.0 for alpha (printed page 159), and an unsigned-byte component converts as
  `f / (2^8 - 1)` (table 4.7, printed page 161). These are API rules, not hardware transfer evidence.
- XImage of a depth-24 visual in the rectangle probes: red, green, blue masks `0xff`, `0xff00`, `0xff0000`. Depth-15 images report the same orders with 16 bits per pixel; the masks are in
  [visual buffers](../../devices/mgras/visual-buffers.md).

### Float output

`GL_FLOAT` readback through the 8 x 1 and 8 x 8 byte-input and 8 x 1 float-input paths returned values that equal
the DMA words read as unsigned 32-bit integers divided by `0xffffffff`: a byte component written as the big-endian
word `component x 0x01010101` produced the expected float within `0.00196078443`; an IEEE float bit pattern written
in its place returned `0.240242034` (red byte `0x10`, word `0x3d808081`) and `0.248046905` (alpha `0xff`, word
`0x3f800000`), and an untouched sentinel word `0xbf800000` returned `0.748046935`. **Observed** in model runs; it
supports a normalised unsigned 32-bit transport for the client's float output path, **inferred**. The physical DMA
format is unproven. The 8 x 8 float-input, byte-output shape was rejected with descriptor `row_words=128` and
unsupported format 6; the block lengths, offsets and grouping of its inline payload are unknown. A 32 x 1 float
draw has no recorded identified invocation; the 2 x 32, 48 x 1 and 64 x 1 float shapes do.

### XImage reads (the X server's path)

- A one-pixel XImage read at drawable (4, 3) in a window whose origin query answered `0x02f80100` (screen
  coordinate (260, 763)) programmed bounds `0x010402fb` to `0x010502fb`, wrote `XFRSIZE` and `XFRCOUNTERS`
  `0x00010002`, `BYTE_XFER_PACKING` `0x0004008a`, `XFRCONTROL` `0xa` and executed `IR_ALIAS` `0x18`. This request
  uses a two-pixel unit: its bounds, size and counters span two columns. **Observed** words; the board's returned
  values were not measured (the emulator returned zero then).
- A 2 x 1 XImage read sends the same endpoint words (`0x18460401800280`, `0x18470401810280`), size and counters
  `0x00010002`, with mode word `0x80`; a 1 x 1 read sends mode word `0x10080`. The sequences written to `0x120400`
  for the 2 x 1 case are `0x18460401800280`, `0x18470401810280`, `0x19530400010002`, `0x19580400010002`,
  `0x19590400000080`, `0x19100400800000`, `0x18450400000018`, `0x1902040000000a`, `0x180c0400000001`,
  `0x1c450400000018`; the padded 1 x 1 case differs only in the `0x1959` word (`0x19590400010080`). The reads that
  follow (`0x2d1c0` then `0x2c1c4`) returned zero in the failed model run and `0xff` and `0xff` in the successful one
  (model results, not hardware).
- Storage layout of the images the client returned (depth 24): ZPixmap, zero x-offset, big-endian byte and bit
  order, 32 bits per pixel; a one-by-one red image is four bytes per line and raw bytes `00000000`, a two-by-two red
  image eight bytes per line and `000000ff000000ff`, and a blue point changes the first pixel to `00ff0000`,
  keeping the second red pixel (**observed**). Depth-15 images: the same orders with 16 bits per pixel.

### Double-buffered depth-15 XImages

A double-buffered visual of depth 15 (16 bits per pixel, five bits each of red, green and blue, one alpha bit) reports
most-significant-byte-first XImage byte order and masks red `0x001f`, green `0x03e0`, blue `0x7c00`, so a 15-bit
pixel word holds red in bits 4:0, green in 9:5 and blue in 14:10 (**observed** fields of the visual). A 2 x 2 read at
drawable (4, 3) was a descriptor of pitch 4, two rows and four bytes per row, followed by a read kick and a page-list
fetch (**observed** software writes; a different page-list entry from the glReadPixels route, which is followed by
`0xda00`). Raster block coordinates were x 4 to 5 and hardware y 764 down to 763; the drawable-to-raster y origin is not
established by this capture. The high bit of the 16-bit word is outside the three masks;
whether the board stores alpha or padding there is **unknown**. The pass or fail of these reads on a board, and which
buffer a read after a swap selects, are **unknown**: no board capture exists, and the model runs that exist say only what
the model returned. **Settled by:** the same probe on a board, read back before and after a buffer swap.

## Unknowns

| Unknown | Settled by |
| --- | --- |
| What a physical board returns to the client's read and copy sequences | a captured trace of a program reading and copying pixels on an SI with the read kicks and `0x028004` traced; no board is available |
| Meaning of bank-`0x000a` registers 2, 3, 4 and 6 on a read, of the `0xdb04`, `0xf200`, `0x8f08`, `0x9600`, `0x9700`, `0xda00`, `0x8e70`, `0x8600` words and of the `0x98d0`, `0x9514` words | a GE program reading or a hardware capture |
| Which query index is the window-origin query | the shadow-block store that holds `+0x414` |
| Whether the board packs 3- and 2-byte pixels itself, and the signature for other alignments and sizes | a probe varying format, size and destination offset, read back from a board |
| Whether a kernel context read-out inside a client's bracket is told from a client read by the board | capture of a client preempted between `0x9600` and `0x9700` |
| What `XFRCONTROL`-equivalent bank-`0x000a` register 6 value `0xa` selects against the server's `8` | hardware or the HQ program |

