# MGRAS screen copy and host image transfer

Whether any IMPACT software copies pixels from one part of the frame buffer to another inside the board, what the shipped X server does instead, and the exact packet sequences of its host-memory pixel transfers (the DMA write and the DMA read). It answers the copy question for a Windows NT display driver: a screen-to-screen copy is built from a read into host memory and a write back, and no board-side block move is used or tested anywhere in the shipped software. The inline write forms are in [hq4-image-write.md](../kernel/hq4-image-write.md); the copy entry in [2d-transactions.md](../../devices/re4/2d-transactions.md) records OpenBSD's "unreliable" remark, which this page puts against what IRIX does. Earlier settled facts are cited by gr4 commit: `45d27ad` and `ecd1edf` for the control commands and the DMA-slot facts, `a33c43a` for the boot calls.

## Sources and grades

- X server `usr/lib/X11/dyDDX/impactpc.so`, IRIX 6.5.0 (SHA-256 prefix `e501c75dc120a7fe`), disassembly of the window and image modules under `software/xsgi/asm/`. Load addresses: `mgrasCopyRect8` 0x5e3a15a0, `mgrasCopyRect12` 0x5e3a180c, `mgrasCopyRect24` 0x5e3a1b7c, `mgrasCopyBigRect` 0x5e3a1e48, `mgrasCopyWindow` 0x5e3c70b0, `mgrasReadImage` 0x5e384250, `mgrasTileRects` 0x5e38274c, `mgrasWriteFBSubBlock` 0x5e49f3e8, `mgrasReadFBBlock` 0x5e49fec8.
- The X driver's screen-to-screen routine `mgrasCopyPixels` of the 6.5.13f and 6.5.30m builds is not in the held root. It is cited from [host transfer tables](../kernel/host-transfer-tables.md#who-programs-the-display-servers-slot-and-whether-it-restores-it) (kick words 0xB9 and 0xB1, no table request), not re-derived.
- The diagnostic's register-test table, hardware header and its raster-engine-interface and DMA tests (6.5.7 source, read in our own words).
- The text-port library (6.5.7 source and the kernel object `mgras_tport.o`), for the console path.

Grades: **software expectation** is what a shipped routine stores or what a source says, and what software therefore assumes the board does; **inferred** and **unknown** as in [AGENTS.md](../../AGENTS.md#7-published-documents). **Established** and **observed** are as in [AGENTS.md](../../AGENTS.md), and so is **approximation**. No claim here is from a board.

## Answer

**No shipped IRIX software uses a board-side block move.** Software expectation by absence, as far as it was read:

| Place read | Result |
|---|---|
| X server module, every module's assembly | a search for the instruction pair that builds the packet for BLOCK_XYMOVE (0x48), `0x00184804` in the high word, finds none; BLOCK_XSAVEOCT (0x49) is not searched separately |
| Kernel text port and board initialisation, the literal pool of `mgras_init.o` and `mgras_tport.o` (6.5.22 IP28, 6.5.30 IP27 and IP30) | the pools hold block corners, fill modes and IR executes only |
| Diagnostic's register-test table | BLOCK_XYSTARTI and BLOCK_XYENDI are tested; BLOCK_XYMOVE is not in the table; BLOCK_XSAVEOCT is in the untested group |
| Diagnostic's block and DMA tests | the "block" tests are fills and host transfers |
| libGLcore | not searched by constant; its copies go through host memory ([gl-commands.md](../opengl/gl-commands.md), `glCopyPixels` via read and draw) |

BLOCK_XYMOVE is a register of the raster engine's register file in the diagnostic's hardware header (offset 0x48, next to BLOCK_XYSTARTI 0x46 and BLOCK_XYENDI 0x47) and nothing more. Whether the board implements a move through it, and what OpenBSD's driver author found unreliable, are **unknown**: the OpenBSD remark names no case and cites no measurement, and IRIX avoids the question. For a driver, treat copy as unavailable in hardware.

## What the X server does for a screen copy

`mgrasCopyRect8`, `mgrasCopyRect12` and `mgrasCopyRect24` (one per pixel size: 8-bit colour index, 12-bit, 24-bit) first remove the software cursor if it overlaps (`nfbUnrealizeCursor` with the box), then call `mgrasCopyBigRect` (0x5e3a1e48). All of that is **software expectation** for the code. `mgrasCopyBigRect`:

1. Computes the row size in bytes (width × bytes per pixel, the pixel size taken from the destination drawable's depth record) and the whole size (row × height).
2. If the whole size exceeds `0x140000` bytes (1.25 MiB) it processes the copy in strips of `0x140000 / row size` rows; otherwise the whole box is one strip. It allocates one host buffer of `width × strip rows × 4 + 256` bytes (the allocator is a global-table call) and fails with a message if the allocation fails. **Software expectation.**
3. For each strip it calls two entries of the screen's function table, first the source read (`lw 20` of the table record), with the strip's source rectangle and the buffer, then the destination write (`lw 8`), with the strip's destination and the same buffer. The table entries are not resolved by symbol; by their roles and the module's other routines they are the frame-buffer read (`mgrasReadFBBlock`) and write (`mgrasWriteFBSubBlock`) routines below. **Inferred.**
4. The strips run in one direction or the other depending on whether the destination is above the source (the code compares the two top edges and starts from the bottom edge, with a step of minus one, when the destination is above in its row numbering). It is the usual overlap rule. **Software expectation** for the comparison and the two directions.

The 6.5.13f and 6.5.30m driver's `mgrasCopyPixels` (cited above) writes the host-address-generator registers and a kick word directly, once with 0xB9 and once with 0xB1. By the DMA control word of [hq4-image-write.md](../kernel/hq4-image-write.md) (run bit 0, pool in bits 2:1, direction bit 3, destination raster engine bit 4, scan-packed bit 5, conditional start bit 7) 0xB9 is a read into host memory on pool 0 and 0xB1 is a write from host memory on pool 0, so that routine is the same read-then-write copy with the transfers programmed inline. The two kicks of the 6.5.0 routines below are 0xBF (read, pool 3) and 0xB7 (write, pool 3). **Inferred** from the bit layout, which is the diagnostic's field comments only.

**Consequence.** A copy moves every pixel across the host bus twice and needs a pinned, aligned host buffer plus the translation-table slot for it (gr4 `ecd1edf`). A driver that has a mirror of the screen in host memory (as the Windows driver design has) should copy within the mirror and push the destination rectangle, which costs one DMA write and no read.

## Host image transfer sequences

The two transfer routines are the readable form of what the diagnostic's host-DMA test sets up. The scan width they program is six times a count taken from the stack (`(n << 2) - n` doubled), which is three 16-bit components a pixel: these two routines carry the 12-bit-per-component RGB form (**inferred** from the factor; the other pixel sizes were not traced through them). Every packet is the form of [text-and-8bit-modes.md](text-and-8bit-modes.md#packet-forms-the-x-server-writes). All values below are **software expectation** as stores in the routine; the board's reading of them is a **software expectation**. A 64-bit store to the port (`sd`) pushes two 32-bit stream words, high word first; the routines also push single words with `sw` at +0x84 (kick and fence), which fit the stream order header, payload.

### Write host memory to the frame buffer (`mgrasWriteFBSubBlock`)

1. SCRMSK1X and SCRMSK1Y from the destination box, WINMODE `0x11` (mask 1 on, keep inside). The destination is clipped by repeating the whole transfer per clip box, as for fills ([clip-and-window-ids.md](clip-and-window-ids.md)).
2. Raster-engine-interface scan width (control command 0xa02) = 6 × the pixel count; PP1FILLMODE; XFRCONTROL = 1.
3. Host address generator: the page list, row and line registers (control commands 0x800 and up, the diagnostic's `IM_PG_LIST1` = `0x80000000` first), then the kick `0x00080b04` with payload `0xb7`, then the fence `0x000e0400`.
4. Register 0x0c = 0 and 0x15f = 0; XFRCOUNTERS = 0; PixCmd = 0; formatter mode (0xc00) = `0xe00`; XFRMASKLOW and XFRMASKHIGH all ones; ColorMaskMSBs = 0; PACKED_COLOR = 0; DRB pointers (the draw buffer, with the second page pointer copied to bits 19:10 for a double-buffered window); BLOCK_XYSTARTI.
5. Formatter mode `0x600`; PixCmd = 3; FILLMODE `0x11400000` (block type 5, bit 28 as for every X server fill); raster-engine-interface DMA type (0xa06) = 0xc; XFRMODE; register 0x0c = 1; IR_ALIAS execute 0x18.
6. WINMODE 0.

The DMA type is 0xc here and 0xa on a read, where the diagnostic writes 4 and 2; both X server values have bit 3 set in addition. What bit 3 does is **unknown**.

### Read the frame buffer into host memory (`mgrasReadFBBlock`)

1. XYWIN = (rows - 1) << 16; scan width (0xa02); PP1FILLMODE; XYWIN = 0; PixCmd = 2; XFRMASKLOW/HIGH all ones; ColorMaskMSBs = 0; DRB pointers (the source buffer); BLOCK_XYSTARTI.
2. Formatter mode `0x200`; host address generator registers (`0x80000000`, the row and size words); kick `0x00080b04` payload `0xbf`.
3. FILLMODE `0x01000000` (block type 4); DMA type (0xa06) = 0xa; XFRCONTROL = 8 (direction read, not started); register 0x0c = 1; IR_ALIAS execute 0x18; XFRCONTROL = 9 (read, DMA started).
4. Register 0x0c = 0; 0x15f = 0; PixCmd = 0; formatter `0xe00`; XFRCONTROL = 0; CONFIG (0x112) = `0xcac`; then a packet, a store to register 0x115 (value not traced) and a final packet before the return.

The formatter mode is `0x600` for a write, `0x200` for a read and `0xe00` at rest: the X server changes it around each transfer and always restores `0xe00`. Which bits of the three differ is not placed (the diagnostic's header names bits 5:4 endian, 6 byte swap, 7 component swizzle, in [byte-order.md](../../devices/hq3/byte-order.md)); bits 11:9 are the ones that differ between `0x600` and `0xe00`, **unknown** meaning.

### Completion

The X server's routines poll the same status the kernel's waits use; their exact masks are in [hq4-host-interface.md](../kernel/hq4-host-interface.md#status-bits-and-waits). Not re-read here.

## Implementer checklist

1. Do not use a board-side copy. Copy in the host mirror and write the dirty rectangle (DMA write if the slot is set up, otherwise the rectangle runs of [text-and-8bit-modes.md](text-and-8bit-modes.md)).
2. If a read-back is needed (a screen read, `CopyBits` from the screen): use the read sequence above, with the formatter at `0x200` for the transfer and `0xe00` after, XFRCONTROL 8 then 9, and wait for the DMA-busy and idle bits before touching the buffer.
3. Strip the transfer to a pinned buffer of at most 1.25 MiB, as the X server does; the translation slot and the 16 KiB first table are covered in [host transfer tables](../kernel/host-transfer-tables.md).
4. After a transfer restore: PixCmd 0, formatter `0xe00`, XFRCONTROL 0, WINMODE 0.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| Whether BLOCK_XYMOVE does a block copy, and what OpenBSD saw fail | The raster-engine description (not held), or a move run on a board or model |
| The two function-table entries `mgrasCopyBigRect` calls | The table's initialiser in `mgrasInit`; or a run of the server |
| What bit 3 of the raster-engine-interface DMA type means (the X server's 0xc and 0xa against the diagnostic's 4 and 2) | The interface's description; or a transfer with and without the bit |
| What `0x600`, `0x200` and `0xe00` select in the formatter | The formatter's description; the host-interface program's formatter handler once decoded |
| The XFRMODE word, the scan-width factor and the DMA path for 8-bit and 24-bit windows | `mgrasWriteFBSubBlock` computes XFRMODE from the alignment in an expression that was not reduced; which routine the 8-bit copy entries call was not resolved. A trace of an 8-bit window transfer, or the table initialiser in `mgrasInit`, would settle it |
| The role of CONFIG (0x112) = `0xcac` after a read | The register's description |
| Whether a board with no host-interface program accepts the DMA kick | gr4 `ecd1edf`: the same open question |
