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

The raw SI-with-texture traces held are those of small 2D test scenes. The words from the `perfly`, town-database,
volume and pixel texture runs are carried from notes taken in those sessions. **Unknown:** whether each was
transcribed exactly; a new trace of each scene would settle it. The `TL_MODE`, TEXMODE1 and TXSIZE words listed for
them can all be produced by the client's senders ([routines](#what-the-texture-routines-do)), which catches a slipped
digit in most fields but not a value taken from the wrong run. The `mgras-texdiag` logs in the evidence store hold the
load words of `perfly` runs: they show `TL_MODE` `0x34e04` and `0x34e06` and border blocks spaced 0, 3, 5, 6 and 7 from
the first level's, the spacing [quoted for `perfly`](#more-client-and-kernel-words-from-the-sit-runs), at other base
blocks. Their town run loads under `0x34e06` only and is not the town-database run quoted here. The 6.5.22 words can
be checked against the comments in `TE1.h` at the gr4 commit.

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
(IRIX 6.5.7 source, the diagnostic's HQ DMA read-back test, option `-r`, destination `DMA_TRAM_REV`) shows the access path: it is not a register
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
2. The kernel entry, `MgrasAddTexSpace`, writes texture base 0, saves the blocks of any context whose
   run overlaps (`MgrasSaveOverlap`, `MgrasSaveTexData`), then writes the new base with `0x0000eb04`.
   `MgrasPlaceBaseAddr` picks a run from a 256-entry reference-count table ([how](#what-the-texture-routines-do)).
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
They are **established** as sent; the one-level and three-level columns below were checked again against the held
traces (the `gl-texture-rgba4-quad.replay` test data in QEMU at `632d1149b12c`, and `texrgbaq1.trace` in the
evidence store's `mgras-texture-ingress-20260930`). The image's texel `i` is R `0x10+i`, G `0x40+i`, B `0x80+i`, A `0xc0+i`.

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
`0x218019dc`; [its field split](pixel-texture-captures.md#what-the-0x18a-words-encode) is **inferred**.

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

## What the texture routines do

Read from the IP28 `mgras.a` kernel members and the IP28GR432 `libGLcore.so`; addresses are from those two builds.
Offsets such as `+0xa6` are into the client's texture record or level record unless a structure is named.

### Kernel

The kernel keeps its texture manager, `0xd28` bytes, at board state `+0x6d0`: a mutex beside it at `+0x6c0`, the list
of texture records at manager `+0x18`, one resident byte per block at `+0x20`, one owner pointer per block at
`+0x120`, one reference count per block at `+0x924` and the highest count at `+0xd24`.

- `MgrasInitGblTexMgr` in `usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` at `0x16cc`
  **Established.** Sets up the manager. With no manager at board state `+0x6d0` it allocates 3,368 bytes with
  `kern_malloc` and zeroes them; otherwise it destroys the old mutex. It then calls `init_mutex` on board state
  `+0x6c0` and `MgrasCleanTexBdata`.
- `MgrasCleanTexBdata` in `usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` at `0x15a8`
  **Established.** Empties the manager. For each record on the list it releases the save pages with `kvpfree`, the
  page count being the record's block count at `+0x18` times the unit count shifted left 12, rounded up to 16 KiB,
  then frees the record with `kern_free`. It zeroes the whole manager and the three block tables, and stores 2 at
  manager `+0xc` when the board record's unit byte `+0x2d` is 4, else 0.
- `MgrasPlaceBaseAddr` in `usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex.o)` at `0x4c4`
  **Established.** Chooses the first block for a context needing `count` blocks. Starting at reference count 0 it
  scans the 256 counts for blocks at that level and keeps the start of the longest run; only a level with no block at
  all moves it to the next, up to the highest count. It then adds 1 to `count` blocks from that start, wrapping at
  256, raises the highest count at manager `+0xd24` if needed, and returns the start. The run length is not reset by
  a shorter run that ends, and nothing checks that the chosen run holds `count` blocks.
- `MgrasRestoreOverlap` in `usr/cpu/sysgen/IP28boot/mgras.a(mgras_texsr.o)` at `0x2f0`
  **Established.** Brings an incoming context's blocks back into TRAM under the manager mutex. For each block that has
  a saved copy in the context's record it looks at the owner table: a block the record already owns is skipped, and
  another record's block is first saved with `MgrasSaveTexData`. Before the first transfer it switches the board to the
  kernel's context (call at `0x59c`), waits for the pipe to finish, writes texture base 0 (call at `0x6c4`) and installs
  its page table (call at `0x6e0`). It then loads the block with `MgrasRestoreTexData`, records the owner
  and the record's byte `+0x20`, and on leaving undoes the page table (call at `0x634`). It returns 0 when
  nothing had to be switched, 1 after a switch and -1 when the switch failed. A failed save or restore drops the
  record (call at `0x718`).
- `MgrasDmaUpdateTMTLB` in `usr/cpu/sysgen/IP28boot/mgras.a(mgras_dma.o)` at `0x2de4`
  **Established.** Points HQ DMA slot 1 at a texture manager page buffer. It returns 14 when the context has no
  buffer descriptor or `RRM_CheckValidFault` fails and 22 when the descriptor is empty. Otherwise it takes the
  physical address with `kvtophys` and writes the slot: on IP28 it stores 0 at register offset `0x50900`,
  `0x00482208` at `0x50084` and two doublewords at `0x50080`. The 6.5.22 IP27 build writes a header doubleword,
  `0x000e0100` five times, `0x00482208` and the same two doublewords to the source-mapping port at `0x130400`. The
  first doubleword is the physical address with bit 0 set when a descriptor word is nonzero; the second is the product
  of two descriptor words, a byte count, combined with a constant.
- `0x6d670010` ioctl on the graphics device
  **Established.** The kernel's allocate-texture-blocks call, dispatched in `MgrasPrivate` of `mgras.a(mgras.o)`. It
  returns 6 when the board has no texture manager, copies in 8 bytes (the block count and a result word) and calls
  `MgrasAddTexSpace`, then copies the 8 bytes back when that succeeds. `MgrasAddTexSpace` (`mgras_tex.o` at `0x2c`)
  returns -22 for a context with no texture pointer, makes the 2,064-byte texture record on first use, places the run
  with `MgrasPlaceBaseAddr`, writes base 0, calls `MgrasSaveOverlap` and writes the new base. The result word is 1
  when the overlap save reports that it moved another context's blocks.

### The other kernel builds

The 6.5.22 and 6.5.30 members were compiled separately. Their calls and branches were checked against the base-release
readings above; what differs is the code addresses, the structure offsets and, for the DMA slot, the port.

- `MgrasInitGblTexMgr` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex_io.o)` at 0x1588
  **Established.** Allocates and zeroes the manager, or destroys its old mutex: pointer test at `0x158c` on board state `+0x700`, then `kern_malloc` at `0x15a8`, `bzero` at `0x15b8`, `init_mutex` at `0x15e0` and the clean-out call at `0x15ec`.
- `MgrasInitGblTexMgr` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` at 0x1614
  **Established.** Allocates and zeroes the manager, or destroys its old mutex: pointer test at `0x1618` on board state `+0x6d0`, then `kern_malloc` at `0x1634`, `bzero` at `0x1648`, `init_mutex` at `0x1670` and the clean-out call at `0x167c`.
- `MgrasInitGblTexMgr` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` at 0x1584
  **Established.** Allocates and zeroes the manager, or destroys its old mutex: pointer test at `0x1588` on board state `+0x6d8`, then `kern_malloc` at `0x15a4`, `bzero` at `0x15b4`, `init_mutex` at `0x15dc` and the clean-out call at `0x15e8`.
- `MgrasInitGblTexMgr` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex_io.o)` at 0x1588
  **Established.** Allocates and zeroes the manager, or destroys its old mutex: pointer test at `0x158c` on board state `+0x700`, then `kern_malloc` at `0x15a8`, `bzero` at `0x15b8`, `init_mutex` at `0x15e0` and the clean-out call at `0x15ec`.
- `MgrasInitGblTexMgr` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` at 0x1584
  **Established.** Allocates and zeroes the manager, or destroys its old mutex: pointer test at `0x1588` on board state `+0x6d8`, then `kern_malloc` at `0x15a4`, `bzero` at `0x15b4`, `init_mutex` at `0x15dc` and the clean-out call at `0x15e8`.
- `MgrasCleanTexBdata` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex_io.o)` at 0x1458
  **Established.** Empties the manager at board state `+0x700` (load at `0x1468`): `kvpfree` of each record's save pages at `0x14b4`, `kern_free` at `0x14c8` and `0x14d4`, four `bzero` calls at `0x1518` and `0x1544` and `0x1558` and `0x1568`, then 2 or 0 at manager `+0xc` from unit byte `+0x2d`.
- `MgrasCleanTexBdata` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` at 0x14dc
  **Established.** Empties the manager at board state `+0x6d0` (load at `0x14ec`): `kvpfree` of each record's save pages at `0x1538`, `kern_free` at `0x154c` and `0x1558`, four `bzero` calls at `0x159c` and `0x15cc` and `0x15e0` and `0x15f0`, then 2 or 0 at manager `+0xc` from unit byte `+0x2d`.
- `MgrasCleanTexBdata` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` at 0x1454
  **Established.** Empties the manager at board state `+0x6d8` (load at `0x1464`): `kvpfree` of each record's save pages at `0x14b0`, `kern_free` at `0x14c4` and `0x14d0`, four `bzero` calls at `0x1514` and `0x1540` and `0x1554` and `0x1564`, then 2 or 0 at manager `+0xc` from unit byte `+0x2d`.
- `MgrasCleanTexBdata` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex_io.o)` at 0x1458
  **Established.** Empties the manager at board state `+0x700` (load at `0x1468`): `kvpfree` of each record's save pages at `0x14b4`, `kern_free` at `0x14c8` and `0x14d4`, four `bzero` calls at `0x1518` and `0x1544` and `0x1558` and `0x1568`, then 2 or 0 at manager `+0xc` from unit byte `+0x2d`.
- `MgrasCleanTexBdata` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` at 0x1454
  **Established.** Empties the manager at board state `+0x6d8` (load at `0x1464`): `kvpfree` of each record's save pages at `0x14b0`, `kern_free` at `0x14c4` and `0x14d0`, four `bzero` calls at `0x1514` and `0x1540` and `0x1554` and `0x1564`, then 2 or 0 at manager `+0xc` from unit byte `+0x2d`.
- `MgrasPlaceBaseAddr` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex.o)` at 0x400
  **Established.** Longest run of blocks at the lowest reference count, as above, with the same run-length behaviour: manager `+0x700` loaded at `0x400`, the 256-block scan bounded at `0x478`, counts at `+0x924` incremented and the maximum at `+0xd24` raised; returns the start block.
- `MgrasPlaceBaseAddr` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex.o)` at 0x448
  **Established.** Longest run of blocks at the lowest reference count, as above, with the same run-length behaviour: manager `+0x6d0` loaded at `0x448`, the 256-block scan bounded at `0x4c4`, counts at `+0x924` incremented and the maximum at `+0xd24` raised; returns the start block.
- `MgrasPlaceBaseAddr` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex.o)` at 0x400
  **Established.** Longest run of blocks at the lowest reference count, as above, with the same run-length behaviour: manager `+0x6d8` loaded at `0x400`, the 256-block scan bounded at `0x478`, counts at `+0x924` incremented and the maximum at `+0xd24` raised; returns the start block.
- `MgrasPlaceBaseAddr` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_tex.o)` at 0x400
  **Established.** Longest run of blocks at the lowest reference count, as above, with the same run-length behaviour: manager `+0x700` loaded at `0x400`, the 256-block scan bounded at `0x478`, counts at `+0x924` incremented and the maximum at `+0xd24` raised; returns the start block.
- `MgrasPlaceBaseAddr` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex.o)` at 0x400
  **Established.** Longest run of blocks at the lowest reference count, as above, with the same run-length behaviour: manager `+0x6d8` loaded at `0x400`, the 256-block scan bounded at `0x478`, counts at `+0x924` incremented and the maximum at `+0xd24` raised; returns the start block.
- `MgrasRestoreOverlap` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_texsr.o)` at 0x2d0
  **Established.** Restores a context's blocks: mutex taken at `0x314`, context switch at `0x370` and `0x44c`, another owner's block saved at `0x390`, the block loaded at `0x46c`, page table installed at `0x630` and `0x674` and removed at `0x5a8`; returns 0, 1 or -1.
- `MgrasRestoreOverlap` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_texsr.o)` at 0x31c
  **Established.** Restores a context's blocks: mutex taken at `0x360`, context switch at `0x3bc` and `0x4a4`, another owner's block saved at `0x3e4`, the block loaded at `0x4cc`, page table installed at `0x6a8` and `0x6ec` and removed at `0x618`; returns 0, 1 or -1.
- `MgrasRestoreOverlap` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_texsr.o)` at 0x2d0
  **Established.** Restores a context's blocks: mutex taken at `0x314`, context switch at `0x370` and `0x44c`, another owner's block saved at `0x390`, the block loaded at `0x46c`, page table installed at `0x630` and `0x674` and removed at `0x5a8`; returns 0, 1 or -1.
- `MgrasRestoreOverlap` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_texsr.o)` at 0x2d0
  **Established.** Restores a context's blocks: mutex taken at `0x314`, context switch at `0x370` and `0x44c`, another owner's block saved at `0x390`, the block loaded at `0x46c`, page table installed at `0x630` and `0x674` and removed at `0x5a8`; returns 0, 1 or -1.
- `MgrasRestoreOverlap` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_texsr.o)` at 0x2d0
  **Established.** Restores a context's blocks: mutex taken at `0x314`, context switch at `0x370` and `0x44c`, another owner's block saved at `0x390`, the block loaded at `0x46c`, page table installed at `0x630` and `0x674` and removed at `0x5a8`; returns 0, 1 or -1.
- `MgrasDmaUpdateTMTLB` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_dma.o)` at 0x2ab8
  **Established.** Points DMA slot 1 at the manager's page buffer (descriptor pointer at `+0x498`, loaded at `0x2abc`): `RRM_CheckValidFault` at `0x2aec`, `kvtophys` at `0x2b74`, then `0x00482208`, the address and the byte count go to the source-mapping port at `0x130400`, after a header doubleword holding the master node ID and five `0x000e0100` words.
- `MgrasDmaUpdateTMTLB` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_dma.o)` at 0x2a84
  **Established.** Points DMA slot 1 at the manager's page buffer (descriptor pointer at `+0x468`, loaded at `0x2a88`): `RRM_CheckValidFault` at `0x2ab8`, `kvtophys` at `0x2b1c`, then `0x00482208`, the address and the byte count go to register offsets `0x50900`, `0x50084` and `0x50080`.
- `MgrasDmaUpdateTMTLB` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_dma.o)` at 0x2828
  **Established.** Points DMA slot 1 at the manager's page buffer (descriptor pointer at `+0x470`, loaded at `0x282c`): `RRM_CheckValidFault` at `0x285c`, `kvtophys` at `0x28d0`, then `0x00482208`, the address and the byte count go to the source-mapping port at `0x130400`, after a constant header doubleword and five `0x000e0100` words.
- `MgrasDmaUpdateTMTLB` in `6.5.30/usr/cpu/sysgen/IP27boot/mgras.a(mgras_dma.o)` at 0x2ab8
  **Established.** Points DMA slot 1 at the manager's page buffer (descriptor pointer at `+0x498`, loaded at `0x2abc`): `RRM_CheckValidFault` at `0x2aec`, `kvtophys` at `0x2b74`, then `0x00482208`, the address and the byte count go to the source-mapping port at `0x130400`, after a header doubleword holding the master node ID and five `0x000e0100` words.
- `MgrasDmaUpdateTMTLB` in `6.5.30/usr/cpu/sysgen/IP30boot/mgras.a(mgras_dma.o)` at 0x2828
  **Established.** Points DMA slot 1 at the manager's page buffer (descriptor pointer at `+0x470`, loaded at `0x282c`): `RRM_CheckValidFault` at `0x285c`, `kvtophys` at `0x28d0`, then `0x00482208`, the address and the byte count go to the source-mapping port at `0x130400`, after a constant header doubleword and five `0x000e0100` words.

### Client

- `mgrTM_process_level` in `libGLcore.so` at `0xdab84d8`
  **Established.** Gives a mipmap level its TRAM blocks. It halves the width for record byte `+0xb3` below 4, shifts
  width and height by bytes `+0xa9` and `+0xb4`, and counts `(w >> 5) * (h >> 5)` blocks, each at least 1, times half
  the depth and times the fourth size; border blocks are added for bordered or one-dimensional levels, and the total
  goes to level record `+0x30`, the border block offset to `+0x38`. A level at most 16 high and 8 halved texels wide
  shares one block with the other small levels. When the total would pass the halfword at `+0x4d2` of the texture
  state it raises `GL_INVALID_VALUE`, zeroes the level and returns 0; a first, borderless level whose own blocks fit
  keeps only those and sets record byte `+0xb6`. Otherwise it adds the total to the used count at `+0xa0`.
- `mgrTM_DrawSetup` in `libGLcore.so` at `0xdabb8ac`
  **Established.** Sends the sampler state before a textured draw. With texturing off or the object incomplete it
  sends the off token `0x0c00` once. Otherwise it computes the first and last level from the base level, the level
  clamps and the minimum and maximum LOD (floats at `+0x80` and `+0x84`): TXLOD takes the last level (1 if zero) in
  bits 3:0, the minimum LOD times 64 in bits 25:16 and, only with detail on, a context word in bits 15:10. It sets
  TEXMODE2 bits 5 and 19 for a mipmap filter with a last level above 0, and bits 5, 6, 9 and 19 for detail, with bit 10
  for a detail image of log2 width 7. TXSIZE takes log2 width in bits 3:0 and 11:8, log2 height in 7:4 and 15:12 and
  log2 depth in 22:19, plus 1 in bits 3:0 for record byte `+0xb3` of 4 or more (volumes, which also get `0x18a`). It
  makes the levels resident, runs the TRAM select routine at `0xdabc4c8` when a select byte is set, calls `mgrTM_SendTexmode1`, then writes
  `0x180`, `0x184` and `0x185` (no border), `0x190`, the two level tables, `0x181`, `0x183` and `0x18c` =
  `(width << 13 | height) << first level`.
- `mgrTM_SendTexmode1` in `libGLcore.so` at `0xdabcc34`
  **Established.** Builds TEXMODE1 and writes `0x111`, after token `0x0b00` for a complete object or `0x0c00`. Bit 0 is
  the enable, bits 2:1 the environment mode (context `+0x915c`), bits 4:3 the layout code `+0xa6`, replaced by
  `1 - select` or `2 - select` for layouts 1 and 3 when byte `+0xbb` is set, bits 6:5 the TRAM size code (context
  `+0x924c`), bits 8:7 the select word at `+0x494` of the texture state, bits 11:9 the class (alpha 1, luminance 2,
  intensity 3, colour 4; alpha also forces bits 2:1 to 3), bits 15:12 the colour table mode, bits 18:16 4 for depth
  codes below 2 and 1 above (or a context flag's 1 or 4), and bit 19 a context condition. It then writes the float
  texture offset (`+0x78`, negated, or a constant) to the command port.
- `mgrTM_SendTlMode` in `libGLcore.so` at `0xdabc9f4`
  **Established.** Builds the loader mode from record bytes `+0xa6`, `+0xa7`, `+0xb3`, `+0xb5`, `+0xb6`, `+0xb7`,
  `+0xba` and `+0xc2` and writes it to raster register `0x1a1`; the bit rules are in
  [TL_MODE composition](#more-client-and-kernel-words-from-the-sit-runs).
- `__glMgr_FormatTexels` in `libGLcore.so` at `0xdad144c`
  **Established.** The read-back unpacker: it converts a run of texels read from TRAM into the application's buffer.
  It switches on the OpenGL type (`GL_BYTE` to `GL_FLOAT`, `0x1400` to `0x1406`), then on the format
  (`0x1903` to `0x190a`), and loops over a texel count storing bytes, halfwords or floats. Its one caller is
  `mgrTM_DoTexRead`, so it is on the `glGetTexImage` path and not on upload.
- `__glMgrExtractTypeInfo` in `libGLcore.so` at `0xdaf4f00`
  **Established.** Describes a pixel type for the transfer. It stores the host element code at `+0x3c` (1 for bytes,
  2 for signed short, 3 for 16-bit units including 4-4-4-4 and 5-5-5-1, 4 for 32-bit), the component size code at
  `+0x40`, scale floats at `+0x6c` to `+0x74` and the alignment skip at `+0x69`, and puts a type index in the low
  nibble at `+0x610` and context `+0x97e4`. An unlisted type returns `0x500`; a packed type without bits `0x1020000`
  in the flags at `+0x1a8` returns `0x502`.
- `__glMgrNeedSoftFilter4` in `libGLcore.so` at `0xda92de0`
  **Established.** Returns 1 when the enabled 1D (`0xde0`) or 2D (`0xde1`) texture has `GL_FILTER4_SGIS` (`0x8146`)
  as its minification (`0x2801`) or magnification (`0x2800`) filter, else 0; it asks `glIsEnabled` at `0xdbd95b8`
  and the integer texture parameter query at `0xdbd9594`. A result of 1 sends drawing to the software filter.
- `__glMgrim_TexEnvi` in `libGLcore.so` at `0xda95508`
  **Established.** For `GL_TEXTURE_ENV_MODE` (`0x2200`) it passes the address of the argument to
  the array form at `0xda95320`; any other parameter name records the error `0x500`.
- `__glMgrim_TexSubImage2DEXT` in `libGLcore.so` at `0xda96fd8`
  **Established.** Returns at once for a null pixel pointer. Otherwise a check routine at `0xda97258` validates the
  call and `mgrTM_DoTexLoad` loads the rectangle. The check raises `0x502` inside `glBegin`, `0x500` for a target
  other than 2D or detail 2D, and `0x501` for a level outside 0 to 13, a rectangle outside the level and its border,
  a right edge that is neither a multiple of 32 texels nor the level's edge, or a width below 32 that is not the whole
  level.
- `glTexImage2D` in `libGLcore.so` at `0xdbd90e4`
  **Established.** A three-instruction stub that loads the current context's dispatch slot at offset 0x10fc and jumps
  to it; texture loads go to the Impact routine installed there.
- `glDrawPixels` in `libGLcore.so` at `0xdbd945c`
  **Established.** The same three-instruction stub for the dispatch slot at offset 0x1224, so pixel draws reach the installed routine.
- `glGetTexImage` in `libGLcore.so` at `0xdbd957c`
  **Established.** The same three-instruction stub for the dispatch slot at offset 0x1284, the way into the read-back path.
- `glHint` in `libGLcore.so` at `0xdbd8fb8`
  **Established.** The same three-instruction stub for the dispatch slot at offset 0x1098; the multi-buffer hint it records reaches TEXMODE2 bit 4.
- `glDetailTexFuncSGIS` in `libGLcore.so` at `0xdbd99d8`
  **Established.** The same stub for the dispatch slot at offset 0x13f0, whose routine replaces the `DETAILSCALE` table.

## Client routine addresses behind the traced words

Software expectation, read from the shipped OpenGL client library (the IP27 6.5 build, listing addresses; file offset is
the listing address less `0xd900000` for the data words noted). The words themselves are **established** as what the
client sends; what the board does with them is not.

- **Page-list save and restore path.** The kernel-side save and restore routine in the client writes the HQ page-list
  registers directly: `0x00080404` = `0x1000` (page width), `0x00080604` = 0 (start address), `0x00080010` with four
  words (first page list), `0x00080504` (offset), `0x00080804` (first-page byte count), `0x00080904` (name unknown),
  `0x00080704` (line count) and `0x00080b04` (DMA control), at `0xd9a44b4` to `0xd9a4798`. An ordinary texture load
  writes none of these itself: its image DMA installs slot 3's page list through the source-mapping port `0x130400` and
  writes the transfer descriptor (pitch `0x20`, offset 0, source offset `0xd70`, one row of `0x20` bytes, kick `0xa7`).
- **Order of an ordinary level load.** The load routine skips the buffer-select and TL_MODE pair when the last-loaded
  image at context `+0x1e8` is the same one (`0xd9a187c`-`0xd9a1880`); the buffer pair is written only when record byte
  `0xb7` is set. TL_SPEC is written at `0xd9a1944`, then the render-state save, a six-word GE load at `0xe3d`, a
  two-deep loop over the image's `+0x2e` and `+0x2c` counts around `0x9b00`, the pixel transfer and `0x9c00` (the
  `0x9b00` emission is at `0xd9a1d98`), then the restore and TXSIZE (`0xd9a1f00`). The level-table words TL_ADDR,
  TL_MIPMAP and TL_BORDER go out only for a copy (record byte `0xc2`, tested at `0xd9a1d90`-`0xd9a1da0`) or from the save
  helper at `0xd99fe10` (TL_ADDR at `0xd99ff20`, a TL_MIPMAP entry at `0xd99ff64`-`0xd99ff74`, beside TL_SPEC `0xd60`);
  the framebuffer copy path calls the table sender at `0xd9a3b88`. The wide-level branch (level width shifted by record
  byte `0xa9` equal to `0x200`, tested at `0xd9a1e8c`-`0xd9a1e9c`) stores a bare `0x9c00` at `0xd9a2454` and sends the
  second transfer at `0xd9a24e4`-`0xd9a2534`. The level's image record is selected at `0xd9a18e8`-`0xd9a1904`.
- **Texel bytes on the host.** In one trace the DMA source page held, at offset `0xd70`, the 32 bytes of eight RGBA
  texels in write order with no conversion, padding or reordering; the 16 bytes before them looked like an allocator
  block header (size word `0x21`). The same bytes went out for a 4-bit-per-component texture, so the reduction to the
  kept depth happens after the DMA (inferred; nothing on the host path packs it). A 1 by 1 mipmap level read the
  truncated mean of the texels. The client's texel-formatting helper is used only by the texture read path (the single
  reference to its global-offset-table slot is at `0xd9a3138` in the read routine), not by upload. Observed once, on an
  RGBA unsigned-byte image.
- **Words on a first draw.** Before a first textured draw the client sends TEXMODE1 `0x40440` with no complete texture
  and `0x40858` once a texture is defined; the buffer pair TL_WBUFFER `0x1a0` and TEXRBUFFER `0x18b` is zero, and its
  writer was not traced (the usual buffer-select routine returns without writing when record byte `0xb7` is zero,
  `0xd99d85c`). The render-state save routine and the six-word push run at `0xd9a1c28` and `0xd9a1b98`-`0xd9a1c28`.
  TEXMODE2 bit 16 comes from the `+0x14` field of the object at record `+0x4c` being zero (`0xd99e6d0`,
  `0xd99e930`-`0xd99e94c`); it was set on both traced textures, the mipmapped one included. Nothing shows the object is
  the base image, so the reading "no next level" is not supported and the meaning is **unknown**; a trace of a load of a mipmapped texture that shows the object's use, or a texture engine description, would settle it.
- **Registers not in the first table.** `0x188` and `0x189` (maximum pixel red-green and blue-alpha) are written once per
  context by the texture-manager initialiser, `0x800800` and a per-board table word. `0x187` (TRAM control) carries
  `0x101` in the context setup pair list. The restore helper at `0xd99fe10` also writes TL_MIPMAP, while an ordinary load
  passes the level's TXMIPMAP and TXBORDER values to the GE at `0xe3d` instead.
  In a held SI-with-texture trace the client also writes `0x182` (TXTILE) as 0, beside `0x188` and `0x189` at
  `0x7ff7ff` in one setup list and at `0x800800` in a later one (**established** as sent; trace
  `mgras-texture-ingress-20260930/cap/texrgbaq1.trace` in the evidence store).
- **Texture generation words.** `glTexGen` mode goes out as `0x00005a0c` (coordinate `0x2000`-`0x2003`, `0x2500`, mode),
  the plane selector as `0x00005b08` (coordinate, selector `0x2501` object or `0x2502` eye) and the plane as `0x00005c10`
  with four floats (`0x18005c10` with four integers for the integer form), sent by the texgen routine at `0xd960670`.
  The eye plane is sent untransformed; the geometry engine is inferred to transform it. The enables `0x7504` and `0x7604`
  take the capability (`0x0c60`-`0x0c63`), and `0x2a04` carries the matrix-mode value for `GL_TEXTURE`. The save and
  restore words are `0xe910` (four argument words) and `0xea00`.
- **TRAM select derivation.** A routine at `0xd99ac60` (a caller of the residency routine) clears record bytes `0xb9` and
  `0xba` on its path where record word `+0x4c` is zero (`0xd99ac8c`) and sets `0xb9` to 1 when context word `+0x9248` is
  non-zero and the component layout `0xa6` is below 2 (`0xd99ac94`-`0xd99acbc`). Context word `+0x9248` is the TRAM size
  code the texture-manager initialiser stores and the TEXMODE1 sender puts in bits 6:5, so the condition means a
  four-TRAM board only as far as that code's meaning, which is inferred. In the IP28 build the sender takes bits 6:5
  from `+0x924c` and `+0x9248` is the flag that texture state has been sent; the IP27 offsets were not re-read. Byte `0xba` is the residency allocation index
  less one, shifted right once when allocation byte `+0x52` is 1 (`0xd99b678`-`0xd99b694` and `0xd99b890`-`0xd99b8ac`);
  it is also written at `0xd99acf0`, `0xd99d190` (from allocation byte `0x54` of another structure), `0xd99e410` and
  `0xd99ea64`. The select routine at `0xd99e640` stores at `+0x494` the TEXMODE1 bits 8:7: with `0xb9` set it is `0xba`, or
  `0xbc | (0xba << 1)` for a texture-select format (`0xbb` non-zero); with `0xb9` clear it is `0xbc` for a dual format,
  `0xbd` for a quad format, and otherwise a word read from the routine's own stack frame that nothing in it writes
  (`0xd99e6ac`-`0xd99e6b0`), so an ordinary RGB or RGBA texture sends an undefined value in bits 8:7. The save routine
  (`0xd99fcc8`-`0xd99fd4c`) puts the texture's select (allocation byte `0x54`) in TEXMODE1 bits 8:7 and, in TL_MODE bits
  4:3, state word `+0x48c`, which it first sets to the select XOR 1 when it equals the select, so a save's TL_MODE
  select is never the texture's. The restore helper (`0xd99fe78`-`0xd99fe94`) builds TL_MODE from the same allocation
  bytes, so a restore's TL_MODE select is the texture's.
- **TRAM select words seen in a town-database trace** (one-component and luminance-alpha textures, four-TRAM board).
  Loads used TL_MODE `0x34e20`, `0x34e28`, `0x34e30` and `0x34e38` for selects 0 to 3 of 8-bit one-component levels,
  `0x34e22` for luminance-alpha, and `0x34e06` (select 0) for RGBA 4-bit. Two textures loaded level 1 (32 by 32) at the
  same TXMIPMAP word `0x1fe` with selects 0 and 3, and level 3 at `0x1ff`. Draws sent TEXMODE1 `0x404c1`, `0x40541` and
  `0x405c1` (selects 1 to 3) for one-component, `0x404c9` (select 1) for luminance-alpha and `0x408d9` and `0x40959`
  (selects 1 and 2) for RGBA although every RGBA level loaded with select 0. Save and restore of such blocks moved one
  and two bytes per TRAM word over 64 rows of 64 words, restores under TL_MODE `0x4038`, `0x4030` and `0x402a`; a read-back
  after a load under `0x34e30` was followed by saves under TL_MODE `0x18` (select 3) and TEXMODE1 `0x140` (select 2).
  Unknown: which TRAM each select names and whether the board honours bits 8:7 for RGB and RGBA; would be settled by a
  revision-matched TE1 or TRAM specification, or a save from a physical board after loading four one-component textures
  to one block with selects 0 to 3.
- **Volumes and pfCity-style loads.** A 128 by 128 by 64 RGBA8 volume drew with TEXMODE1 `0x40859`, TEXMODE2
  `0x8101c4` (depth code 1, bits 6, 7 and 8, bit 16, bit 23, no clamp bits), TXSIZE `0x307778` (22:19 = 6, 11:8 and 15:12
  = 7, low nibble 8), TXCLAMPSIZE `0x100080`, TXLOD 1 and TXMIPMAP entry 0 `0x100`; its load used TL_MODE `0x34026` and
  TL_SPEC `0x780`. The routines are at `0xd9a17f0` (level load), `0xd99a770` (level processing) and `0xd99eb60` (TL_MODE
  sender). The client's unpack block for the pixel program is the word at `ge[ge[0x13e] + 1]`: the component count word
  is `0x4064` four, `0x40f2` three, `0x417e` two, `0x420c` one, and the scale at `+5` is `0x3b808081` for one byte a
  component and `0x37800080` for two (observed in three programs only; the meaning is inferred).
- **Restore through the page-list form.** A client restore under TL_SPEC `0xd60` sets TL_ADDR 0 and TL_MIPMAP (through
  `0xec10`) to the first block, a GE rectangle at `0xe34` (x 0, first row, 64 wide, the pass's rows high), names routine
  `0x511a` in `0x9d10`, and kicks `0xa3` on slot 1 with eight halfword entries, bit 15 on the last, the page offset,
  the first page's bytes in the width-a register and the last page's bytes in register 9. The arithmetic matches every
  traced chunk: 32,640 bytes is `0x1000` + 6 x `0x1000` + `0xf80`; 28,800 is `0x80` + 6 x `0x1000` + `0x1000`.
- **Filter and LOD words per setting.** `LINEAR_DETAIL_SGIS` and `LINEAR_DETAIL_COLOR_SGIS` set bit 7 and detail on
  (TEXMODE2 bits 5, 6, 9, 19, TXSIZE bits 18:16, TXDETAIL) identically; `LINEAR_DETAIL_ALPHA_SGIS`, the sharpen filters
  and `CLAMP_TO_EDGE_SGIS` (`0x812f`) are refused with `GL_INVALID_ENUM` and have no encoding. `TEXTURE_MIN_LOD_SGIS`,
  `MAX_LOD`, `BASE_LEVEL` and `MAX_LEVEL` go to TXLOD (minimum LOD in levels times 64, last level) and to the drawn level
  range in TXSIZE, TXCLAMPSIZE and the level tables; `DETAIL_TEXTURE_LEVEL_SGIS` L becomes `clamp(L + 6, 0, 4)` in TXSIZE
  bits 18:16 (default 2, L = -4); `GL_DETAIL_TEXTURE_MODE_SGIS` accepts only `GL_ADD` and sends nothing.
- **Alpha and intensity flag.** The two arms of the format switch that keep alpha and intensity formats raise
  `GL_INVALID_VALUE` and fail when context byte `+0x9ef9` is 0 (the board record byte `+0x39` beside `+0x2d` and `+0x2e`,
  by address arithmetic; inferred). Unknown: whether the SI-plus-texture board sets it; would be settled by a trace of
  `glTexImage2D(GL_ALPHA)` showing whether a load follows. `GL_REPLACE` is stored as modulate by the client's
  environment setter (listing `0xd977600`-`0xd977610`), and nothing else in the texture code reads the stored mode.
- **Unexplained slot-0 DMA kicks.** An ivview run on an SI-plus-texture board sends four and two DMA kicks `0xb9` and `0xb1`
  naming slot 0 right after a new GL context's texture-manager records (`0x188`, `0x189`, `0x182`), with no slot-0 pages
  mapped. The plain SI client, which runs no texture manager, never sends them. What they ask for is **unknown**; a trace
  of the client around the first texture-manager call would settle it.
- **Host texturing on a board with no texture RAM.** On a board that reports no texture the client textures on the host
  and sends each textured fragment as a point. Three programs showed it (observed, SI board, four-node Origin 2000): one
  set a 100 by 100 viewport, an orthographic range of 0 to -16,777,216, identity modelview, clip-plane disables (`0xa704`),
  point size 1, point smoothing and fog off (`0x6c04`, `0x6804` with 0) and lighting off, then sent 7,200 colour and 2D
  vertex pairs in 840 point begin/end pairs for one frame; another sent 34,397 colour and 3D vertex pairs in 5,258 point
  pairs; a third sent 21,029 point begins for two textures. `0xe804` is the polygon-offset enable. All come from setup around
  the point stream, not from texture state.
- **TEXMODE1 on a textureless board.** The client also writes TEXMODE1 (`0x40400`, `0x40000` in one retained session) on a
  board with no texture RAM, so a TEXMODE1 write alone does not show a texture board. The texture-presence reads are
  `0x072488` and `0x072408` (see above); a reading whose product field is 1 (`0x21` in the top byte) makes the kernel
  record no texture on either path, and `0x0f` also means absent (inferred).

## Further traced words from the texture datasheet migration

Software expectations: what the IRIX 6.5.30 client and kernel sent in emulator runs, not what a board did.

- **Strip coordinates.** A level wider than 64 texels is loaded as strips of 64 inside one `0x9b00` bracket. The strip's x and y in the GE words at `0xe34` and `0xe35` take the values 0, `0x40`, `0x80` and `0xc0` along the level, the size word is the strip's own, and the DMA source steps 64 texels along the image's rows from one strip to the next. A three-byte RGB image is loaded with the three-byte pixel program (192-byte DMA rows for 64 texels) while TL_MODE names RGBA.
- **Volume load loop.** `mgrTM_DoTexLoad` loops over the image's depth (record `+0x2c`) inside its fourth size (`+0x2e`), sending `0x9b00`, the slice's pixel transfer and `0x9c00` each time. It keeps a parity (record `+0x24` bit 0, the GE word at `0xe3e`) and after each odd slice advances its own copy of the block word by the pair's block count (record `+0x36`, the GE word at `0xe42`), sending neither to the board inside the loop. `mgrTM_process_level` counts a volume's blocks from the full width, not half of it, times half the depth. A run whose first slice is the odd one of its pair was never traced.
- **Other class-0 words logged.** In the SI+T runs the client also sent `0x8204` (payloads `0x27`, `0x40`, `0x20`), `0x9a08`, `0xed08` (payloads `0x404`, `0x405`, `0xc15`, `0xc16`) and `0xf400`; their meanings were not read.
- **Where the unit count is answered.** The kernel's board-version reads at `0x072488` and `0x072408`: a `0x072488` top byte of `0x21` (product 1) makes the kernel record no texture on either path whatever the other word holds, and a `0x072408` top byte of `0x0f` would also mean absent under products 2 and 3 (applying the kernel's decode; see [board identity](../mgras/board-identity.md)).
- **Texgen packets.** `glTexGen` mode goes as `0x5a0c`, coordinate (`GL_S` to `GL_Q`, `0x2000` to `0x2003`), `0x2500` and the mode enumerant, and the client refuses `GL_SPHERE_MAP` for R and Q before sending. `0x7504` or `0x7604` with `0x0c60` to `0x0c63` enables or disables `GL_TEXTURE_GEN_S` to Q on a textured board; the same token pair also carries the other capabilities in the generic enable path, so which capabilities take which path is **unknown** beyond [the ones listed](../../software/opengl/gl-command-details.md#the-per-capability-token-map). A Performer city demonstration sent the texgen words only to set each coordinate to its defaults (eye-linear, planes S = (1,0,0,0), T = (0,1,0,0), R and Q zero) and sent `0x7604` for all four capabilities, never `0x7504`; its volume draws carried explicit coordinates (s and t per vertex, r 0, q 1, identity texture matrix).
- **Level tables.** The TXCLAMPSIZE word is `(width << 13 | height) << first level`, the base level's size without border. TXENV colour is 12 bits per component (R in 11:0 and G in 23:12 of the first register, B in 11:0 of the second); alpha is never sent. The colour-table device address is `0x90000000 | channel << 8 | index`, advancing per data write (inferred).

## More client and kernel words from the SI+T runs

What the IRIX 6.5.30 client and kernel send, a software expectation; nothing here is a board read. Items marked *re-read*
were checked against the shipped objects for this page (`libGLcore.so` of `IP27GR532`, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`; kernel objects are the IP27 `mgras.a` members). The rest are traced words
carried from the earlier datasheet and were not re-decoded.

- **TL_MODE composition (re-read, `mgrTM_SendTlMode` at `0xd99eb60`).** The routine builds the word from the level record the
  client keeps and writes it to raster register `0x1a1`. Bits 17:16 are always 3. Bits 2:1 take the record byte at `+0xa6`
  (the layout code), bits 4:3 the byte at `+0xba` (the TRAM select), bits 6:5 the byte at `+0xa7` (the depth code) and bit 8
  the low bit of the byte at `+0xb7` (multi-buffer). Bit 14 is set when the byte at `+0xc2` is zero, which is the ordinary
  load (`0x34000`); when that byte is nonzero bit 14 stays clear and bit 7 is set instead if the byte at `+0xb5` is nonzero,
  so bits 7 and 14 are never both set. Bits 9 to 12 come from a second input (the word at `+0x14` of the caller's record,
  called P here) and a flag that is true when the byte at `+0xb5` is nonzero and the byte at `+0xb6` is zero: bits 9 and 11 are set
  when P is nonzero or the flag is true, bit 10 when P is zero and the flag is true, and bit 12 takes the low bit of P. A
  last override on the byte at `+0xb3`: 0 forces bits 0 and 12 on, 8 forces bits 9, 11 and 12 off, other values leave the word
  alone. Both traced words fit: `0x34006` (flag false, layout 3) and `0x34e26` (flag true, P zero, depth code 1). The earlier
  reading that bit 7 means a mipmapped minification filter at load time and bit 12 a level count is **not supported** by
  this code: the record fields behind `+0xb5` and P are not named, so what they mean is **unknown**; a trace of a load whose
  P is odd would show which.
- **TEXMODE1 in the kernel's restore (re-read, `MgrasRestoreTexData`, `mgras_tex_io.o` `0xdb0`-`0xdc4`).** The kernel
  writes raster register `0x111` (TEXMODE1) as `(byte at record +35) << 3 | (word at +12 of the texture record) << 5`; by bit
  position the first lands in the layout field (bits 4:3) and the second in the size code (bits 6:5) (inferred from the positions). The same routine
  builds TL_MODE with `(select) << 3`, `((byte at +36) + 1 & 3) << 5` and bit 14.
- **Fog colour (re-read).** Two raster registers, `FOG_RG` at `0x144` (diagnostic mask `0xffffff`) and `FOG_B` at `0x145`
  (mask `0xfff`), in the shape of the environment colour pair `0x142`/`0x143`. From the Octane diagnostic's name table
  (records at file offsets `0x133934` and `0x133948` of `ide.IP30`) and [the GE-to-RE window table](../ge11/ge-to-re-stream.md).
- **Per-level load-side words.** The six words under the `0xe3d` load for the three levels of the mipmapped one-quad scene
  were `4, 0, 0, 0, 0, 0`, then `2, 0, 1, 0x100, 0, 0`, then `1, 0, 2, 0, 0, 0`; the fifth is the level's TXBORDER block, not
  a border offset. That the one-level texture's `0xffffffff` is why no TXBORDER write followed is inferred.
- **`perfly`.** Its 512 by 64 mipmapped texture carries `0x10`, `0x13`, `0x15`, `0x16` and `0x17` in the fifth word, and the
  draw sends the same values back through the TXBORDER table. The transfers cover each power-of-two level exactly, so the
  images carry no border; the word says where a border would sit whether or not the image has one. It loads three textures
  into one context and keeps its 256 by 256 three-byte RGB body texture as `RGBA4`.
- **Volume loads.** The six words at `0xe3d` to `0xe42` were `0x80` (width), 0, 0 (level), `0x100` (TXMIPMAP), `0xffffffff` (no
  border block) and 8, once; every bracket after TL_SPEC was written differs only in its DMA source, and every one- and
  two-dimensional load in the run sent exactly one bracket per TL_SPEC write. A pair of slices takes the blocks of a level
  of TL_SPEC's shape (the count `mgrTM_process_level` makes): 8 per pair for the traced 128 by 128 by 64 RGBA8 volume, 256 blocks
  across its pairs, the whole of TRAM. The count was not re-derived for this page (`mgrTM_DoTexLoad` at `0xd9a17f0` was only
  inventoried).
- **TEXMODE1 and TEXMODE2 fields.** TEXMODE1 bit 19 comes from a context byte (the sender at `0xd99eda0` sets it with a
  `lui 0x8` at `0xd99eef8`; which byte is unresolved). TEXMODE2 bit 23 is volume and bit 24 one-dimensional, the latter set
  with 12 in a traced word. The two bits are from traces, not re-read.
- **Level 0 save.** A save of level 0 read one block more than the level's own: 128 rows for a 64 by 64 level and 320 for a
  128 by 128 one. What the extra block holds is unknown; it may be the border block the client allots after a large level,
  but nothing read shows that. A physical texture RAM save of a level with a known pattern and border would settle it.
- **Colour table.** A table of fewer than 256 entries is expanded by repeating each entry (not re-read).
- **SGIS_texture_select.** The `DUAL_*` and `QUAD_*` formats are stored as two- or four-component texels, the group
  chosen by TEXMODE1 bits 8:7, and only the four-TRAM board advertises the extension. The client picks one of three
  extension strings by board-record byte `+0x2d`; the strings are in `.rodata` (`SGIS_texture_select` at file offset
  `0x1c9497`), but the code that chooses between them was not found, so which byte value picks which string is **unknown**,
  and would be settled by reading the extension-string query's caller in `libGLcore.so`.
- **Extension strings.** Each of the three strings advertises these texture extensions
  (**established** as the strings' text in the client library's `.rodata`; not re-read for this
  page):
  - the string for a board with no texture RAM: `EXT_texture`, `EXT_texture3D`, `EXT_texture_object`, `EXT_subtexture`,
    `EXT_copy_texture`, `SGI_texture_color_table`, `SGIS_texture_filter4` and `SGIX_texture_scale_bias`; texturing is done
    in software;
  - the string for a board with texture RAM: the first without `SGIX_texture_scale_bias`, plus `SGIS_detail_texture`,
    `SGIS_texture_border_clamp`, `SGIS_texture_lod`, `SGIX_pixel_texture` and `SGIX_texture_multi_buffer`;
  - the string for the four-TRAM board: the second plus `SGIS_texture_select`.

  Which byte value selects which string stays **unknown**, as above, and so does where the kernel fills bytes `+0x2d` and
  `+0x2e` (the routine that answers request `0x66`, not read); reading it would settle both. That the third string belongs
  to the four-TRAM board is **inferred** from `SGIS_texture_select` being advertised only there. Beyond the strings
  (**software expectation**, from the client's behaviour, not re-read): the library holds
  `SGIS_texture4D` without advertising it (**inferred** to be what pixel texture uses), and accepts and stores the
  `SGIX_impact_pixel_texture` Q filters without advertising them. On the textured path it refuses `SGIS_sharpen_texture`
  and `SGIS_texture_edge_clamp`, and `SGIS_texture_filter4` always takes the software renderer.
- **What the guide recommends.** *OpenGL on Silicon Graphics Systems*, `007-2392-002`, chapter 16 ("Using Textures"),
  lists "OCTANE SI with hardware textures" and MXI as the hardware-texturing configurations and recommends texture
  objects, `SGIS_texture_lod`, subtextures, `GL_RGBA4`, `EXT_texture3D` and `SGIS_texture_select` for them. **Established**
  as published guidance.
- **What the OCTANE report says.** Section 4.4.9.2 (printed p. 4-16 [PDF 83]): perspective correction is done for one- and
  two-dimensional textures; perspective correction and mipmapping of volume textures was judged too expensive; all core
  OpenGL 1.0 filtering modes are supported, including trilinear mipmapping. Established as the report's statement.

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
  bit 16 and change TL_MODE bits 10 and 12 together. The header records that a bordered image loads from
  (-1, -1): the sub-image origin that goes to `0x1ab` and `0x1ac` is signed, and the outermost row and column are
  border texels (**inferred**, from the gr4 repository's traces).
- **Loader border flags.** The diagnostic names four loader border controls (store the border at the outer edge, replicate
  the edge into the border, use border data at the S boundary between texel groups, store the border on top). Their TL_MODE
  bit positions are **unknown**; a trace of a load with each border option set, or the loader's register description, would settle them. TL_MODE bit 14 is set on every ordinary load (a copy clears it, see the TL_MODE composition above); the diagnostic's word for it reads "bottom-up".
- **TRAM select as one device a component.** With four TRAMs, each component of a four-component cell lives in a
  different TRAM, so a select slot names one device (one-component textures) or a pair (two). It fits the page counts, the
  absence of slots for RGB and RGBA, the 1 MB board being limited to 16-bit texels, and the report's note that 12-bit
  textures other than luminance cannot be sampled and loaded at the same time (PDF page 78). gr4 itself calls it an
  inference without wiring evidence.
- **Sub-image rule.** The 6.5.22 client rejects `glTexSubImage2D` and `glCopyTexSubImage2D` with `GL_INVALID_VALUE`
  unless the sub-image covers the level's full width, or is at least 32 texels wide and ends on a 32-texel boundary or
  at the level's edge. The IP28 build's check is [read above](#what-the-texture-routines-do). `glCopyTexImage2D` reads the screen into host memory and loads it as an ordinary image; there is
  no screen-to-TRAM path in the client.
- **`glGetTexImage` expansion.** The client widens returned texels by component count alone: one component goes to red,
  two to red and alpha, missing components read 0, so an alpha texture reads back (A, 0, 0, 0) where OpenGL 1.1 wants
  (0, 0, 0, A). This is the client's departure, not the board's.
- **Texture engine revisions.** Two TE1 revisions, B (early IMPACT) and D (Octane and late Indigo2), are told apart by
  three diagnostic expected values: `0x2aa70d210` for revision D, `0xbdfc48fc` for revision B with one TRAM
  ([diagnostic instruction words](../mgras/ide-raster-tests.md)) and
  `0x236379000` for revision B with four. What the values checksum is not stated; the diagnostic identifies revisions by
  a render checksum.
- **Widths.** Stored texel components are 4, 8 or 12 bits, one to four components (**established**, report PDF page 84;
  gr4 maps the sized formats the same way: `*4`, `R3_G3_B2`, `RGBA2` to 4 bits; `*8`, `RGB5`, `RGB5_A1`, `L6A2` to 8;
  `RGB10`, `RGB10_A2`, `*12`, `*16`, `L12A4` to 12). Iterated colour in RE4 is 12 bits a component and fog is computed at
  8 bits per pixel (**established**, report PDF pages 75 and 83). Texture colour tables are three tables of 256 8-bit
  entries applied after filtering to luminance or RGB textures and shared with the fog table, so the two cannot be used
  together (**established**, PDF page 75). gr4 publishes no width for the sub-texel fraction, the LOD fraction or the
  bilinear and trilinear weights: filter precision is **unknown**; a texture engine data sheet or a rendered gradient on a board would settle it.

### Where TE1.h and the other gr4 notes differ

| Item | Traced words on this page | `TE1.h` and the other gr4 notes | Reading |
|---|---|---|---|
| TEXMODE2 bit layout | clamp S, T, R in bits 11 to 13; volume and one-dimensional in 23 and 24 | the comment block agrees on the clamps; its bit definitions put them in bits 2 to 4 and the dimension in bits 9:8 | gr4 calls its definitions guesses and its own traces contradict them; not adopted |
| TXSIZE depth field | log2 depth in bits 22:19 | definitions put log2 R in bits 11:8; its traces show bits 11:8 repeating the width | not adopted |
| TRAM page size and count | 256 blocks of `count << 12` bytes: 16 KiB with four TRAMs | `TE1.h` agrees; one gr4 analysis says 4 KiB pages (256 on 1 MB, 1,024 on 4 MB) | gr4 contradicts itself; the kernel arithmetic supports 256 blocks of any size, so treat the 4 KiB figure as unconfirmed |
