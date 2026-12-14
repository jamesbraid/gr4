# Texture engine: board detection, traced loads and save and restore

Also searched as: TE1, TR1, TRAM, TRAM1, texture mezzanine, TMEZZ, texture daughterboard, SI+T, `bdvers0`,
`bdvers1`, `MgrasGatherInfo`, `MgrasAddTexSpace`, `mgrTM_DoTexLoad`, `mgrTM_DrawSetup`, `mgrTM_SR_TexLoad`,
`MgrasSaveTexData`, `mgras_tex.o`, `mgras_tex_io.o`, `libGLcore`, texture software fallback, `0x072408`, `0x072488`.

How software finds out whether a board has texture RAM, the words the client and kernel send to load, bind, draw,
save and restore a texture, and what the client does when there is none. The register layout and the format and
filter encodings are on [texture-path.md](texture-path.md); the register inventory is [registers.md](registers.md).

## Sources and grades

The client and kernel readings come from the IRIX 6.5.30 `IP27GR532` OpenGL client and the `mgras.a` kernel members
(`mgras_tex.o`, `mgras_tex_io.o`, `mgras_texsr.o`), read by disassembly and from command-stream traces of an SI board
with texture in an emulator running IRIX 6.5.30. **Established** means the code or the trace shows the word; what a
word makes the board do is **inferred** unless stated, because an emulator trace shows what software sent, not what
a board does. The gr4 readings (public gr4 workspace commit `494e4f78558ecdc06f4f43fa77d5c99fcd95b4a2`, `TE1.h`)
come from IRIX 6.5.22 traces on its own Indigo2 emulator and are **inferred**.

## Detecting texture RAM

`MgrasGatherInfo` reads two 32-bit words once each at attach and keeps only the top byte of each: `0x072488`
(board version 1, `bdvers1`) and `0x072408` (board version 0, `bdvers0`), each shifted right by 24. **Established.**
`bdvers1` bits 1:0 are the geometry-engine count, bits 6:5 the product ID, bits 4:2 the revision. This is a **software expectation**: it is how the kernel decodes the words, not a hardware description.

| Product ID (`bdvers1` bits 6:5) | Raster paths | TRAM units, path 0 | TRAM units, path 1 |
|---|---|---|---|
| 1 | 1 | 0 | 0 |
| 2 or 3 | the GE count | 4 unless `bdvers0` bits 1:0 are 3, then 0 | 4 unless `bdvers0` bits 3:2 are 3, then 0 |
| 0 | 1 when `bdvers0` bits 6:4 are 3 or 7, else 2 | `1 << (bdvers0 & 3)` | `1 << ((bdvers0 >> 2) & 3)` on a two-path board |

A **software expectation** (the kernel's decode). The kernel warns when the two paths report different counts. Product 1 is a
board without texture, product 0 a power-of-two population of 1, 2, 4 or 8 units, and products 2 and 3 the fixed 4
units of the Octane texture option (**inferred**: the power-of-two decode matches the Indigo2 populations of 1 MiB
expandable to 4 MiB, but nothing read ties product 0 to those boards).

The path-0 count is the TRAM size in MiB: the kernel's save buffer is `count << 20` bytes and each of its 256
allocation blocks is `count << 12` bytes, so four units give 4 MiB in 256 blocks of 16 KiB (a **software expectation**
from the kernel's arithmetic; the OCTANE Technical Report independently gives 4 MB per texture engine, **established**). `MgrasInitBoardGfx` also reports it in the
IRIX inventory: `add_to_inventory(7, 0xf, 0, unit, state)` with `state` equal to `flag | GE count << 16 | raster
paths << 8 | path-0 TRAM units`, where the flag is `0x2000000` or `0x1000000` by a board-info byte read from `0x028004`
after the GE11 download (`0xff` if the download fails). **Established.** The Octane IDE guide's sample output
("numTRAMS : 4", "No Texture Subsystem in the Graphics Board") fits four per path and none.

An owner `gfxinfo` capture of an SI board with texture prints product ID 2, revision 1, one GE and four TRAMs, which
reads back as a `0x072488` top byte of `0x45`; the `0x072408` top byte is only constrained to a path-0 field other
than 3, and IRIX cannot tell 0, 1 and 2 apart. Held values of `0x45` and `0x0c` are therefore an **approximation**.
`bdvers1` bit 7 and the exact `bdvers0` byte are **unknown**; a read of both words on a board would settle them.

**Physical device count per path** is unresolved and the report contradicts itself: section 4.2.5 says one TRAM ASIC
of 4 MB per engine, Figure 4.5 draws four blocks per TE1 (alpha, blue, green, red) and the diagnostic tests four
TRAMs per path. Four TRAMs of 1 MB per path is **inferred**. A published photograph of an Octane `TMEZZ-2` card shows
one TE1 (part `099-9031-005`) and four TRAM1 (`099-9030-003`) labels; TMEZZ-2 is a later card, so the count stays
inferred for the earlier board.

### Who writes `0x072408`

The same word is written with different top bytes, so it is not plain storage. **Established** from disassembly
(and trace, except genlock).

| Writer | Value |
|---|---|
| `MgrasReset`, after the widget reset | `0x40000000` |
| `MgrasSetTiming`, before DAC timing | `0xc8000000` |
| `MgrasSetTiming`, `MgrasSetGenlock` | `0xe8000000`, or `0xe8` plus bits from the timing record |
| `MgrasSetGenlock`, genlock enabled | `0xec000000` |
| `MgrasDownloadGE11Ucode` | `0xea000000`, then `0xe8000000` 50 ms later |

Whether the value read depends on anything written is **unknown**; a read before and after each top byte on a board
would settle it.

### The TRAM revision register

The IDE guide's sample failure shows a "TRAM Revision register" read as two words, `0x1c011401` and `0x0c000400`,
on a good path of a two-path board, reached over the "TRAM-REBus". The diagnostic's TRAM test reads it with `-r` and
labels sixteen TRAMs `TRAM-00` to `TRAM-33`. **Established** as published output from one board. The diagnostic source
(IRIX 6.5.7 `mgras_hqdma_redma.c`, option `-r`, destination `DMA_TRAM_REV`) shows the access path: it is not a register
read at an offset but a one-texel DMA read from the texture side (one row, one column, four components of 12 bits, 64
bits read) through the same texture read set-up as an ordinary texture read, which yields the two words. This is a
**software expectation** from the diagnostic. The field meanings of the two words are **unknown**; a part description
or a diagnostic that decodes them would settle that.

## No texture window in the aperture

**Established.** No kernel or client routine reads or writes a texture register by memory-mapped access. The
kernel's texture objects touch only the command FIFO (`0x120400`), the source-mapping port (`0x130400`), HQ status
and flags (`0x020000`, `0x020008`, `0x020010`, `0x020018`, `0x020200`, `0x028004`), the DMA set-up words `0x040918` to
`0x040928`, and the VC3 byte port for the line count (`0x072008`, `0x0720b0`). The diagnostic numbers the texture
registers in the raster register space (`0x080` to `0x1af`). A textured board might still decode them in the 2 MiB
aperture: **unknown**, settled by the diagnostic's register trace on a textured board.

## Allocation of texture memory

The kernel divides each path's TRAM into 256 blocks and gives each context a run, set on the board as a base block.
**Established** unless marked.

1. At context creation the client's `mgrTM_SetBasereg` calls `ioctl(fd, 0x6d670010, &count)` with the block count.
2. The kernel entry (inferred to be `MgrasAddTexSpace`) writes texture base 0, saves the blocks of any context whose
   run overlaps (`MgrasSaveOverlap`, `MgrasSaveTexData`), then writes the new base with `0x0000eb04`.
   `MgrasPlaceBaseAddr` picks the least-used run in a 256-entry reference-count table.
3. On a context switch `MgrasRestoreOverlap` restores the incoming context's blocks (`MgrasRestoreTexData`) and
   rewrites the base.

The board sees only base writes and the save and restore DMA. The diagnostic's 8-bit `TXBASE` (`0x186`) and
`TL_BASE` (`0x1a7`) fit a base block out of 256 (that `0xeb04` sets them is **inferred**). How the hardware adds the
base to the block numbers in `TXMIPMAP` and `TL_MIPMAP` is **unknown**; adding it is the reading that makes
per-context bases work.

Block addressing: the client sizes a one- or two-dimensional level as `max(w' >> 5, 1) * max(h' >> 5, 1)` blocks,
with `w'` half the width and `h'` the height (volumes use the full width and multiply by half the depth); small levels
share a block. A 32 by 32 tile of two-texel units per block is **inferred**. The client places a border block after
each large level (a 256 by 256 RGB4 texture takes 8 blocks, border block 8, next level at 9; a 128 by 128 level takes
2, border block 2, level 1 at 3). In every traced pyramid `TXMIPMAP` bit 8 matched the level's parity (esprit's levels
2 to 6 alternate `0x4` and `0x104`); what bit 8 selects inside the block is **unknown**.

## Upload, bind and draw as traced

The words below are what the 6.5.30 client and kernel sent for one program that created a texture, loaded it and
drew one textured quad on an SI board with texture (a four-by-two RGBA image, then the same with three mipmap levels).
They are **established** as sent. The image's texel `i` is R `0x10+i`, G `0x40+i`, B `0x80+i`, A `0xc0+i`.

### Upload

| Step | Words | What the values say |
|---|---|---|
| 1 | `0x0b00`, `0x0c00`, TEXMODE1 `0x111` = `0x40440`, `0x5f04` 0.0 | `mgrTM_SendTexmode1` with no complete texture |
| 2 | `0xeb04`, 0 twice as 8-byte stores | the texture base, then the context's base (0 for the only textured context) |
| 3 | `0x0c00`; `0x1a0` = 0, `0x18b` = 0, TEXMODE1 = `0x40858`; `0x5f04` 0.0 | layout 3 (RGBA), bits 11:9 = 4, bit 0 clear |
| 4 | clear HQ flag 17, query `0xa20c` (3, 0, 0), read `0x028004` | a wait before loading |
| 5 | TL_MODE `0x1a1`, TL_SPEC `0x1a2` | table below |
| 6 | `0xd214` (-1, `0x1400000`, 0, 0, 3), six-word GE load at `0xe3d` | `__glMgrSaveRSS`, then the width, a flag bit, the level, `(image +0x3a) << 8` or'd with the first block, and the border block; traced `4, 0, 0, 0, 0xffffffff, 0` for the one-level image |
| 7 | `0x9b00` | before the image, once per load-loop iteration |
| 8 | pixel program and parameters, destination at `0xe34`, `0x7f08` XFRMODE, `0x8d20`, DMA descriptor, kick | image transfer, differences below |
| 9 | `0x7f08` pair `0x156` = `0xffffffff`; source-mapping port writes | the pixel path's close |
| 10 | `0x9c00`, `0xd300`, TXSIZE `0x181` = 0 | end of level, `__glMgrRestoreRSS`; TXSIZE comes from a record word still 0 before draw set-up |

A mipmapped texture repeats steps 4 to 10 per level, level 0 first. A level wider than 64 texels travels as strips of
64 inside one `0x9b00` bracket (two strips for 128, four for 256, eight for 512 were traced; the strip's x at `0xe34`
runs 0, `0x40`, `0x80`, `0xc0`). When the level's width shifted by record byte `0xa9` is `0x200`, the client sends a
bare `0x9c00`, rewrites TL_SPEC with a width field of `0xa9 + 10` and sends a second transfer with no `0x9b00` before
it. On a reload of the image loaded last, TL_MODE is not re-sent, so it persists across loads.

| Word | `RGBA4`, one level | `RGBA8`, levels 0, 1, 2 |
|---|---|---|
| TL_MODE `0x1a1` | `0x34006` | `0x34e26` (depth 1, bits 9 to 11 set; bit 7 clear) |
| TL_SPEC `0x1a2` | `0x120` | `0x120`, `0x011`, `0x002` |
| `0x8d20` (words a row, ..., routine, flags) | `8, 0, 0, 1, 0, 1, 0x511a, 0x98` | words 8, 2, 1; flags `0x98`, `0x98`, `0x99` |
| destination at `0xe34` | `0, 0, 4, 2, 0x20004, 0` | `...2, 1, 0x10002...`, `...1, 1, 0x10001...` |
| XFRMODE `0x159` | `0xc00080` | `0xc00080`, `0xc00080`, `0xc10080` |
| DMA: pitch, source offset, rows, bytes a row, kick | `0x20`, `0xd70`, 1, `0x20`, `0xa7` | bytes 32, 8, 4; kick `0xa7` |

TL_SPEC bits 3:0 are the level (it also selects the level's image record), bits 7:4 and 11:8 the log2 width and
height. TL_MODE bits 9 to 11 were set only on that load; their meaning is **unknown**. The load uses the pixel program
`glDrawPixels` uses for four unsigned bytes (`0x1f44`, `0x3e65`, `0x156a`, `0x352d`), with four differences from the
image path (**established** as words, meaning unknown): the draw word names engine routine `0x511a` where
`glDrawPixels` names `0x49d0`; its flags are `0x98` rather than `0x99` except on the 1 by 1 level; XFRMODE is
`0xc00080` (the image path's value for three bytes a pixel) and `0xc10080` only on the 1 by 1 level; and the
destination at `0xe34` is `0, 0, w, h` where the image path loads inclusive corners (a 100-pixel row as `0, 0, 99, 0`).
A decoder must take the level's size from TL_SPEC and the size word `h << 16 | w`, and must not infer bytes a pixel
from XFRMODE on a load. The kick `0xa7` is slot 3 with bit 4 clear, the engine's port. That routine `0x511a` routes the
transfer into the texture side is **inferred** from the `0x9b00` and `0x9c00` bracket.

Host texel bytes: the DMA source held the application's bytes in R, G, B, A order with no conversion, padding or
reordering (**established** for RGBA unsigned bytes). The same bytes went out for the `RGBA4` texture, so the
conversion to the kept depth happens after the DMA (inferred). The mipmapped scene's 1 by 1 level read the truncated
mean of the texels, as GLU's box filter makes on the host. `__glMgr_FormatTexels` is not the upload packer: it is
reached only from `mgrTM_DoTexRead`, the `glGetTexImage` path.

### Bind and draw

| Words | `RGBA4`, one level | `RGBA8`, three levels |
|---|---|---|
| TEXMODE2 `0x180` | `0x10000` | `0x901e4` (depth 1, bits 5 and 19, minification linear within and between levels, magnification linear, bit 16) |
| `0x0b00`, TEXMODE1 | `0x40859` | `0x40859` |
| TXBCOLOR `0x184`, `0x185` | 0, 0 | 0, 0 |
| TXADDR `0x190` = 0, TXMIPMAP `0x191` by `0xec10` | `0x0` | `0x0`, `0x100`, `0x0` |
| TXBORDER `0x193` by `0xec10` | not sent | `0x0`, `0x0`, `0x0` |
| TXSIZE `0x181`, TXLOD `0x183`, TXCLAMPSIZE `0x18c` | `0x1212`, `0x1`, `0x8002` | `0x1212`, `0x2`, `0x8002` |
| after the primitive | `0xe910` (1, 0, 0, 0), `0x5f04`, `0x0c00` | same |

TEXMODE2 bit 16 is set when the `+0x14` field of the object at record `+0x4c` is zero; it was set on both traced
textures. Every level's first block was 0 (the three small levels share block 0), so only TXMIPMAP bit 8 tells them
apart in these words; where each level sits inside the shared block is **unknown**.

A later traced program (OpenGL Performer's `perfly`) shows the load's fourth word equals the TXMIPMAP word the draw
sends for that level (`0`, `4`, `0xc` for level 0 of three textures) and the fifth word is the TXBORDER block.

### Volume loads

A volume loads slice by slice. The traced 64-deep volume used TEXMODE2 `0x8101c4`, TXSIZE `0x307778`, TL_MODE
`0x34026` and TL_SPEC `0x780`, with 64 brackets of two 64 by 128 transfers (block pairs). MDDMA_CNTRL (`0x18a`) was
`0x218019dc`; its field split (25:23 and 29:26) is **inferred** from this one sample.

## Kernel and client save and restore

Texture data moves by the host DMA described in [HQ4 host interface](../../software/kernel/hq4-host-interface.md).
Slots: 0 and 3 are X server image transfers; 1 is `MgrasDmaUpdateTMTLB`, which writes slot 1's base pair
(`0x00482208`) after five `0x000e0100` tokens (the name "texture manager page table" is inferred from the routine
name); 2 is the kernel's TRAM save buffer (`mgrasReadDMAPageSetup`), one 16 KiB block a call. **Established.**

| Item | Words |
|---|---|
| Block | 64 rows of 64 words |
| Kernel save | `0xe50c` with rows `0x40` and format `0x400080`, one 16 KiB DMA through slot 2, kick `0xbd`; then `0x000e0100` and a poll of `0x020200 & 0x1eff` for zero for up to 3 s, after waiting up to 2 s for `0x020000` bit 0 and 3 s for bit 1 |
| Kernel restore | TL_T_SIZE `0x40`, then `0xd80c` (0, 8, 0), kick `0xa5`; clears HQ flag 16 at `0x020018`, writes the `0x000e0400` fence and waits for the flag |
| Kernel read set-up | sends `0xf200`, polls `0x020000` bit 0 for about 2 s |
| Client read | format `0x400080` gives 4 bytes a location, `0x400070` (RGB) 3; passes of up to `0x1040` rows (traced maximum; limit `0x2000` rows for one RE), kick `0xb9` |
| Client restore | texture load under TL_SPEC `0xd60`: TL_ADDR 0 and TL_MIPMAP give the first block; the engine rectangle at `0xe34` is x 0, first row, 64 wide and the pass's rows high; `0x9d10` names routine `0x511a` and carries the word count in three 9-bit parts; the bytes come through a page-list form kicked `0xa3` on slot 1 |
| Page-list arithmetic | matches every traced chunk: 32,640 bytes = `0x1000` + 6 x `0x1000` + `0xf80`; 28,800 bytes = `0x80` + 6 x `0x1000` + `0x1000` |

The restore kick has bit 4 clear where every X server image kick seen (`0xb1`, `0xb7`, `0xb9`, `0xbf`) has it set;
that bit 4 chooses a path through the geometry engine is **inferred** and weak. That a page-list entry indexes the
slot's page list is **inferred**. `mgrTM_SR_TexLoad` writes the HQ page-list registers straight to the port:
`0x00080404` = `0x1000`, `0x00080604` = 0, `0x00080010` with four words, `0x00080504`, `0x00080804`, `0x00080904`,
`0x00080704` and `0x00080b04`. An ordinary `glTexImage` load writes none of them itself; its image DMA writes
`0x00080404` = `0x20`, `0x00080504` = 0, `0x00080604` = `0xd70`, `0x00080704` = 1 row, `0x00080804` = `0x20` bytes,
kick `0xa7`, with no `0x00080010` word. The client's own save shape (TXSIZE `0xd6d6`, TL_SPEC `0xd60`, TXCLAMPSIZE
`0x80000`, whose 13-bit height field wraps 8,192 to 0) is 128 blocks of 16 KiB, half of the 256, so what the 8,192
rows cover is **unknown**.

## Detail level and texture coordinates in the traces

The detail level code in TXSIZE bits 18:16 is `clamp(L + 6, 0, 4)` (client arithmetic, established). The board's
use of the word is inferred.

## Software texturing without texture RAM

**Established** from command-stream traces of an SI board with no texture. The client textures on the host and sends
each textured fragment as a point. `tex_cube` (whole window coordinates, one frame) sent 7,200 colour and vertex pairs
in 840 `GL_POINTS` pairs; `ivview` on a textured Inventor model sent 34,397 pairs in 5,258 pairs; `perfly` on a flight
model sent 21,029 point begins for two textures. No texture register, `0x0b00`, `0x9c00` or image transfer appears.
Whether the same client on a physical SI sends the same stream is **unknown**; a trace of it would settle that. A
polygon-mode query answered with zero fits the dots seen at a cube's corners when it was (**inferred**).

## What the X server does with texture RAM

Nothing found. The X server module `impactsr.so` has no routine whose name mentions texture, no access to `0x072408`
or `0x072488`, and no immediate load of `0xeb04`, `0x9c00`, `0x9300`, `0xe910`, `0xea00` or `0xec10`, all of which
except `0xeb04` and `0x9300` the client library does contain (so the scan can find them). The server builds raster
register headers from data rather than immediates, so the scan cannot rule out register writes. Whether the server
behaves differently with TRAM present is **unknown**.

## Reset

On attach the kernel builds its texture manager (`MgrasInitGblTexMgr`); `MgrasCleanTexBdata` frees every save buffer,
zeroes the block table and recomputes the TRAM size from the board info. `MgrasReset` touches no texture register.
**Established.** What a board reset does to TE1 state, TRAM contents and the base is **unknown**; writing a known
texture, resetting and reading back through the kernel's save path would settle it.

## Further readings from gr4

**Inferred** unless marked.

- **Load parameter blocks and tokens.** The client's 6.5.22 sub-image block is at engine address `0xda8` and its
  destination block at `0xdb1`; the 6.5.30 trace above has them at `0xe34` and `0xe3d`, exactly `0x8c` higher, the same
  offset gr4 reports for HQ4 elsewhere (**established** as an arithmetic match). The sub-image block holds the x and y
  origin, width and height, then the transfer size `rows << 16 | columns`; the destination block holds the level width,
  an unknown word, the level, `page | bank << 8`, the border page and the pages the level was given (0 for levels that
  share a page). The host element type is the fifth word of the block at `0xdb7` (at `0xdbb`): 1 bytes, 3 16-bit units
  (16-bit components or the packed 4-4-4-4 and 5-5-5-1 types), 4 32-bit units. A scale of 1/255 with type 3 marks packed
  4-4-4-4, 1/65535 16-bit components. The engine, not the host, writes the transfer size, control, loader page and block
  size from those blocks.
- **Read-back tokens.** A texture read starts with token `0x0f0` (width, height, s and t offsets at texel centres,
  transfer mode, `0x400d`), then raster interface register 5 = `0x400d` (read, texture side, DMA). The kernel's TRAM page
  save uses token `0x0e5` (rows, transfer mode, `0x400d`); the framebuffer read's word is `0x4009`.
- **TEXMODE2 bit 16 is the no-border flag.** A texture specified with a border came with bit 16 clear and the load's
  TL_MODE changed from `0x34e26` to `0x35a26`. Bit 16 set means no border texels, so a clamped fetch takes the border
  colour; clear means border texels were loaded into the level's TXBORDER block. The record field that sources bit 16 is
  consistent with a per-texture border flag. A discriminating probe: a clamped quad with and without a border should flip
  bit 16 and change TL_MODE bits 10 and 12 together.
- **Loader border flags.** The diagnostic names four loader border controls (store the border at the outer edge, replicate
  the edge into the border, use border data at the S boundary between texel groups, store the border on top). Their TL_MODE
  bit positions are **unknown**. TL_MODE bit 14 is set on every load; the diagnostic's word for it reads "bottom-up".
- **TRAM select as one device a component.** With four TRAMs, each component of a four-component cell lives in a
  different TRAM, so a select slot names one device (one-component textures) or a pair (two). It fits the page counts, the
  absence of slots for RGB and RGBA, the 1 MB board being limited to 16-bit texels, and the report's note that 12-bit
  textures other than luminance cannot be sampled and loaded at the same time (PDF page 78). gr4 itself calls it an
  inference without wiring evidence.
- **Sub-image rule.** The 6.5.22 client rejects `glTexSubImage2D` and `glCopyTexSubImage2D` with `GL_INVALID_VALUE`
  unless the sub-image covers the level's full width, or is at least 32 texels wide and ends on a 32-texel boundary or
  at the level's edge. `glCopyTexImage2D` reads the screen into host memory and loads it as an ordinary image; there is
  no screen-to-TRAM path in the client.
- **`glGetTexImage` expansion.** The client widens returned texels by component count alone: one component goes to red,
  two to red and alpha, missing components read 0, so an alpha texture reads back (A, 0, 0, 0) where OpenGL 1.1 wants
  (0, 0, 0, A). This is the client's departure, not the board's.
- **Texture engine revisions.** Two TE1 revisions, B (early IMPACT) and D (Octane and late Indigo2), are told apart by
  three diagnostic expected values: `0x2aa70d210` for revision D, `0x0bdf48fc` for revision B with one TRAM and
  `0x236379000` for revision B with four. What the values checksum is not stated; the diagnostic identifies revisions by
  a render checksum.
- **Widths.** Stored texel components are 4, 8 or 12 bits, one to four components (**established**, report PDF page 84;
  gr4 maps the sized formats the same way: `*4`, `R3_G3_B2`, `RGBA2` to 4 bits; `*8`, `RGB5`, `RGB5_A1`, `L6A2` to 8;
  `RGB10`, `RGB10_A2`, `*12`, `*16`, `L12A4` to 12). Iterated colour in RE4 is 12 bits a component and fog is computed at
  8 bits per pixel (**established**, report PDF pages 75 and 83). Texture colour tables are three tables of 256 8-bit
  entries applied after filtering to luminance or RGB textures and shared with the fog table, so the two cannot be used
  together (**established**, PDF page 75). gr4 publishes no width for the sub-texel fraction, the LOD fraction or the
  bilinear and trilinear weights: filter precision is **unknown**.

### Conflicts with gr4

| Item | This repository | gr4 | Reading |
|---|---|---|---|
| TEXMODE2 bit layout | clamp S, T, R in bits 11 to 13; volume and one-dimensional in 23 and 24 | the comment block agrees on the clamps; its bit definitions put them in bits 2 to 4 and the dimension in bits 9:8 | gr4 calls its definitions guesses and its own traces contradict them; not adopted |
| TXSIZE depth field | log2 depth in bits 22:19 | definitions put log2 R in bits 11:8; its traces show bits 11:8 repeating the width | not adopted |
| TRAM page size and count | 256 blocks of `count << 12` bytes: 16 KiB with four TRAMs | `TE1.h` agrees; one gr4 analysis says 4 KiB pages (256 on 1 MB, 1,024 on 4 MB) | gr4 contradicts itself; the kernel arithmetic supports 256 blocks of any size, so treat the 4 KiB figure as unconfirmed |
