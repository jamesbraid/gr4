# Host transfer tables: the HQ4 address generator, its table slots and what survives a context switch

How the host interface chip (HQ3 on the Indigo2, HQ4 on the Octane and the Origin 2000; the part the diagnostics call the
host address generator, "HAG") finds host memory for DMA: five page-table slots, the registers behind them
(control-command addresses `0x820` to `0x84f`, read back through the HAG context RAM at board `+0x50300`), what
IRIX writes to them, and whether a context switch saves or restores them. It also covers the HQ4 DMA slots 1 and 2
that the texture save and restore path uses, and the raster-engine-interface registers (`0xa00` and up) that sit
beside them. Searched as: HAG, HAG_CTX, REIF_CTX, host DMA pool page tables, DMA map slot, `IM_TABLE_BASE_ADDR`,
page-table base registers, HQ context save and restore.

Related pages: [HQ3.h](../../devices/hq3/HQ3.h) (the same register map with traced notes), [HQ4 host interface](hq4-host-interface.md) (context-switch transaction, interrupts),
[GL command stream](../opengl/gl-commands.md) (the DMA descriptor words and kick bytes the client sends),
[screen copy and image transfer](../xsgi/screen-copy-and-image-transfer.md) (the X server's use of slot 0), and
[HQ3 register notes](../../devices/hq3/registers.md).

## Answers in short

| Question | Answer | Grade |
| --- | --- | --- |
| Is `0x820` to `0x84f` part of the state the HQ context switch saves and restores? | No, not on the path IRIX takes. The kernel never writes these registers at a switch (except slot 2, its own table), the 63-word context image carries no table word, and the microcode entry the kernel starts (`0x4fc`) has no host-address-generator index. The microcode does contain a complete list of these registers on a path nothing in IRIX starts. | software expectation for the kernel and the image; inferred for the microcode |
| Does a client that reprograms slot 0 overwrite the X server's table? | Yes. The registers are one set per board, programmed only by a client request, and nothing puts the server's table back. | software expectation (code), inferred (board) |
| Are the pool table base registers and the raster-interface state preserved by the HQ context save or by the kernel's graphics context switch on 6.5.13f? | The table bases, counts and offsets: no. The raster-interface registers (`0xa00` and up): the kernel never writes them at a switch either, and the image has no word for them; the board's own handling is unknown. | software expectation for the kernel; unknown for the board |
| What does a table entry hold? | A four-byte physical page number in 4 KiB units (physical address shifted right by 12), one per 4 KiB page. Not a byte address and not a 16 KiB page number. | software expectation |
| Which slots exist? | Five: slot 0 to 2 are the three image pools, slot 3 the GL pool, slot 4 the display-list pool. Slot 2 is the kernel's own. | software expectation |

## Register map

Names are the diagnostics' own (a register test in the production diagnostic writes each register as a control
command at `0x800 + index` and reads it back from the HAG context RAM at board `+0x50300 + 4 * index`; IRIX 6.5.7
source). The kernel's register numbers `0x820 + 2s`, `0x82B + s`, `0x830 + s` are these indices plus `0x800`. All
software expectation as names, indices and readable widths; what the board does with a register beyond its name is inferred.

| Index (command `0x800 +`) | Name | Width and readable bits | Role |
| --- | --- | --- | --- |
| `0x00` to `0x03` | `IM_PG_LIST1` to `IM_PG_LIST4` | 32 | page-list words of the current image transfer; the diagnostics write `0x80000000` to the first |
| `0x04` | `IM_PG_WIDTH` | 20 bits | page width: the diagnostic sets it to the row's byte count, [HQ3.h](../../devices/hq3/HQ3.h) reads it as pixels (unresolved) |
| `0x05` | `IM_ROW_OFFSET` | 20 bits | row-to-row offset |
| `0x06` | `IM_ROW_START_ADDR` | 28 bits | starting byte offset in the pool |
| `0x07` | `IM_LINE_CNT` | 16 bits | rows in the transfer |
| `0x08`, `0x09` | `IM_FIRST_SP_WIDTH`, `IM_LAST_SP_WIDTH` | 20 bits | first and last span widths in bytes |
| `0x0a` | `IM_Y_DEC_FACTOR` | 17 bits | decimation step in y |
| `0x0b` | `IM_DMA_CNTL_STAT` | write: kick byte | DMA control and start; see the kick byte below |
| `0x0c`, `0x0e` | `DL_JUMP_NO_WAIT`, `DL_JUMP_WAIT` | 64 (double word) | display-list jumps; not readable |
| `0x10` to `0x1f` | `STACK_RAM_WD0_SAVE`, `STACK_RAM_WD1_SAVE` banks | | display-list return stack save; not readable |
| `0x20`, `0x22`, `0x24` | `IM_TABLE_BASE_ADDR1` to `3` | 64: bits 39:32 in the first word (8 bits), 31:0 in the second | physical base of the page table of slots 0 to 2 |
| `0x26`, `0x28` | `GL_TABLE_BASE_ADDR`, `DL_TABLE_BASE_ADDR` | same | physical base of slots 3 and 4 |
| `0x2a` | `DMA_PG_SIZE` | 3 bits | page size; 0 for 4 KiB in every writer |
| `0x2b` to `0x2f` | `DMA_PG_NO_RANGE_IM1`, `_IM2`, `_IM3`, `_GL`, `_DL` | 4 bits | per-slot page count range (the kernel writes the request's count, the diagnostic 2) |
| `0x30` to `0x34` | `MAX_IM1_TBL_PTR_OFFSET` to `MAX_DL_TBL_PTR_OFFSET` | 25 bits | largest table entry offset per slot (the diagnostic writes 505 for the GL pool) |
| `0x35`, `0x36` | `HAG_STATE_FLAGS`, `HAG_STATE_REMAINDER` | 32; 18 bits | DMA engine progress state |
| `0x37`, `0x39` | `DL_PUSH`, `DL_RETURN` | | display-list call and return; not readable |
| `0x40`, `0x41` and up | `RESTORE_CFIFO`, `GIO_RESTORE_ADDRS` | | marked not read-write; `0x4b + s` is the word the kernel writes with `0x180000` when it releases slot `s` (what it does is unknown) |

Slot `s` selects table base `0x20 + 2s`, range `0x2b + s`, offset `0x30 + s`; the pool numbers in the diagnostics
(`IM1` 0, `IM2` 1, `IM3` 2, `GL` 3, `DL` 4) are the slot numbers. The diagnostic builds a GL-pool table of 505
entries, each `(physical address of 4 KiB page) >> 12`, programs its base through `0x26`, and reads the high bits
of page numbers above 22 bits through two extra HQ4 mode registers (graphics DMA mode A and B and the graphics TLB
mode word); that is the same entry format the kernel's fill routine produces (below). Software expectation from the source.

### What guest captures show in the slot registers

Seen in emulator guest runs of IRIX 6.5.30 (X server, Octane and Origin builds). They show what software writes, not what a board does, so every item is a software expectation or weaker.

- **Range word.** On Octane IRIX 6.5.30 writes `0x2b + s` with a number that follows the base-2 logarithm of the page count it maps in `0x30 + s`: count 4 with 2, 6 with 3, 11 with 4, 21 with 5 and 41 with 6, the smallest width that indexes every page. The IP27 traces write 0 for one-page and empty lists. Software expectation. The register files above name `0x2b + s` a page-count range and `0x30 + s` the largest pointer offset (HQ3.h); the captures read as a bit width and a count. Whether the board bounds an index by the width is **unknown**, and the diagnostic's 2 with 505 does not follow the same rule; a run that writes a count above `2^width` and reads the list back would settle both.
- **Slot-0 list address on IP27.** The base pair names a node-qualified list: the low byte of the high word is bits 39:32 of the list address (the guest node) and the low word is a byte address. Observed low words end in `0x18` or `0x19`, 24 bytes into a page, behind three zero header words, so the base already points at entry 0. Each entry is a big-endian 64-bit page frame number, and every entry seen was below `2^20` (nodes 0 and 3, frame numbers below `0x4000`). How many entry bits the board decodes is unknown. The Octane layout (32-bit entries, base low word ending in `0xc`) is under [Octane page list](hq4-host-interface.md#octane-page-list). Software expectation.
- **Descriptor offset.** The client's descriptor sets a pitch, a source offset in two registers (a low-3-bit part and an aligned part), a row count, bytes per row and a destination box. Reading the host byte of row `r` as the sum of the two offset parts plus `r * pitch` plus the byte index within the row, and the table index as that offset shifted right by 12, is consistent with the captured transfers. Inferred from the driver's use, not from a board.

### The kick byte (`IM_DMA_CNTL_STAT`)

The diagnostics build the DMA start word from named bits: bit 0 run; bits 3:1 pool (the slot); bit 3 also marks a
transfer in the read direction (the diagnostic ORs it in for reads); bit 4 destination (0 means the command processor,
1 the raster engine); bit 5 scan-packed; bit 6 decimate; bit 7 start unconditionally. The kernel's and client's kick
bytes decode with it: `(slot << 1) | 0xa1` is a write that runs, packed, started unconditionally, with bit 4 clear
(destination the command processor, which is how texture and geometry-engine transfers use it); `(slot << 1) | 0xb1`
sets bit 4 (destination the raster engine, the X server's pixel writes); `(slot << 1) | 0xb9` adds the read direction.
Names and bit positions software expectation from the diagnostic; that the kernel's and client's bytes follow the same layout
is inferred from the bit-for-bit match.

The bytes seen in use, by that layout (a software expectation: what IRIX software writes, not a board read). A write to
the raster engine is `0xb1` for slot 0 and `0xb7` for slot 3; a read of the frame buffer is `0xb9` for slot 0 and `0xbf`
for slot 3. The OpenGL client's pixel and texture transfers use the bit-4-clear form, `0xa7` for slot 3, and the kernel's
geometry-engine-memory transfers at a context switch use `0xa5` (write) and `0xbd` (read), both slot 2. IRIX 6.5.30
mgras kernel objects, the X server module `impactpc.so` and the client library `libGLcore.so`; the slot-to-byte mapping
is arithmetic on the layout, not a separate observation.

### The context-command windows

The register file of the address generator is the HAG context RAM, written by control commands whose command field
is `0x800 + index`. The same framing reaches two neighbours: the raster-engine interface registers at `0xa00 + index`
(`REIF_CTX`, context RAM at board `+0x50200`) and the raster subsystem registers at `0x1000` and up. The
raster-engine interface registers (software expectation names and readable widths from the same register test):

| Index (command `0xa00 +`) | Name | Readable bits |
| --- | --- | --- |
| `0x00`, `0x01` | `GE_RD_WD0`, `GE_RD_WD1` | |
| `0x02` | `SCAN_WIDTH` | 20 bits |
| `0x03` | `LINE_COUNT` | bits 31:16 |
| `0x04` | `RE_DMA_MODES` | bits 16:14 and 10:8 (mask `0x1c700`) |
| `0x05` | `RE_DMA_CNTRL` | not tested |
| `0x06` | `RE_DMA_TYPE` | 4 bits |
| `0x07` to `0x0c` | `REBUS_SYNC`, `REIF_FLAGS`, `REBUS_OUT1`, `REBUS_OUT2`, `DIAG_RD_WD1`, `DIAG_RD_WD0` | |

The scan-width and DMA-type words the X server and the PROM send in a screen copy are these registers
([screen copy page](../xsgi/screen-copy-and-image-transfer.md)). Nothing in the kernel's context switch writes
them (see the switch section below); the raster registers the 63-word image carries (words 18 to 39) are the
raster subsystem's, not these.

The client's DMA descriptor words in [the GL command stream](../opengl/gl-commands.md#host-to-board-dma) are writes to
these registers: the header `0x0008nn04` is a control command at `0x800 + nn`. So `0x00080004` writes
`IM_PG_LIST1`, `0x00080404` `IM_PG_WIDTH` (the descriptor pitch), `0x00080504` `IM_ROW_OFFSET`, `0x00080604`
`IM_ROW_START_ADDR` (the destination offset), `0x00080704` `IM_LINE_CNT` (the row count), `0x00080804`
`IM_FIRST_SP_WIDTH` (bytes a row), `0x00080904` `IM_LAST_SP_WIDTH` and `0x00080b04` the kick, `IM_DMA_CNTL_STAT`.
Software expectation for the register each header addresses; the quantity each carries is the client's use of it.

## Table entries and request lists

Question: whether a table entry for slot 0 is a byte address or a 16 KiB page address, what picks the entry format per slot, and whether the kernel writes an entry per 16 KiB page. Builds: kernel graphics modules of 6.5.13f and 6.5.30m (`mgras_dma.o`, sha256 `98a9fa327434b730754b24825c265b3a038c3dfc809320cb8463dd53119b7799` and `ff13b61214353a469a0b820a8b84f0dba2cb87cc9b30f4f6c5ec6fc6fd27de82`).

Software expectation from the machine words (read, not executed):

- Five table slots exist. The routine that installs a table (`MgrasInstallTxTbl_Kern`, text offset 0x1a4 in 6.5.13f) refuses a slot number of 5 or more and writes, for slot s, the host-address-generator registers 0x820 + 2s (table base, physical address from the kernel's own address translation), 0x82B + s (entry count) and 0x830 + s (largest pointer offset), and register 0x84B + s. In `HQ3.h` names these are image table 1 to 3 (slots 0 to 2), the GL table (slot 3) and the display list table (slot 4). The register constants are identical in both builds (the routine differs by one branch offset); the table-fill and request-check code is structured the same in both with different register allocation, and was compared by its constants and call structure, not instruction by instruction.
- A table is a kernel allocation of at most 0x800 four-byte entries (`mgrasGetTxTbl`, text offset 0x960, 0x800 entries by default, zeroed). The base register is programmed with the table's physical address plus 12 (`daddiu 0xc` in the delay slot of the translation call at text offset 0x12d4, in the request routine `mgrasDmaUtil`, 0xdfc), so the first entry sits 12 bytes into the allocation. the X server's slot-0 list address ending in 0x00C fits that; whether that list is this table or the request list below is not settled.
- Entries are four bytes, one per 4 KiB page, not per 16 KiB page. The fill routine (`mgrasFillTxTbl`, text offset 0xc14) takes a start address and a length, asks the kernel for the physical page number of each 16 KiB page the range touches (`curproc_vtopv`), and writes that number and then three successors one apiece (loop at 0xc80 to 0xcd8: `+1` per entry), starting at the sub-page `(address >> 12) & 3` for the first page; after the last page it pads the rest of the table with the last entry (0xcf4 to 0xd30). So a page number a table entry holds is in 4 KiB units, four per 16 KiB page, consistent with 4 KiB page numbers like 0x56c20 in slot 3's GL lists; it is neither a byte address nor a 16 KiB page number.
- Nothing selects an entry format per slot. The slot only picks the register triple above. Slots 0 to 2 and 3 to 4 differ in the request check: the request routine, on the path taken when the flag argument has bit 2 set, rejects a request whose list holds any address with low 12 bits set (the OR of all addresses is tested against 0xFFF, text offset 0xf94, error 22), and for slots 3 and 4 it applies an extra bound, a request length above 0x0FFFFFFF is refused (compare at 0x106c to 0x107c). The request list is an array of 8-byte user virtual addresses, 4 KiB aligned; the routine builds a per-entry length array of its own in which every entry holds the request's one common length rounded down to 4 KiB (store at 0x1178), and each address and length pair goes to the fill routine (loop at 0x1148 to 0x1204). The object imports an ABI-translating copy-in, so a 32-bit caller's 4-byte entries are probably widened on the way in (inferred; the copy was not read).
- That puts the X server's slot-0 value 0x49e5e000 in the request list: a 4 KiB-aligned user virtual address (not 16 KiB aligned: 0x49e5e000 & 0x3FFF = 0x2000; it sits in the same 0x49e5xxxx region as the list). The zero entries behind it are unused list slots (inferred: the count is an argument, and a zero address would be translated like any other). The 4 KiB page numbers in slot 3 are the kernel's output form. This reading, not a per-slot format difference, is the proposed answer; it assumes the memory read was of the request list before the call. Settling test: read the same list after the install call and see entry 0 replaced by a page number, or read the kernel's table through the board's base register value minus 12.

## Context switches, requests and exit

Question: whether the kernel saves, restores or rewrites the table registers of the previous section (host-address-generator registers 0x820 to 0x84F) when the pipe changes owner, on each request, or when a client goes away; and whether slots are owned per process. Builds: kernel graphics modules of 6.5.13f and 6.5.30m (`mgras.o` sha256 `7dac2718...` and `af04a6ba...`, `mgras_dma.o` `98a9fa32...` and `ff13b612...`). Text offsets are 6.5.13f first, 6.5.30m in brackets. Read from the machine words, not executed.

Software expectation:

- Only `mgras_dma.o` writes the slot registers. A scan of every constant 0x820 to 0x84F in all sixteen graphics modules, `rrm.o` and `gfx.o` finds them only in `MgrasInitDMA` (0x0, once at board start-up, after which it polls and issues sync words), `MgrasInstallTxTbl_Kern` (0x1a4 [0x1a8]), `MgrasResetTxTbl_Kern` (0x28c [0x290]), `mgrasTeardown` (0x7b4 [0x7ac]), `mgrasDmaUtil` (0xdfc [0xdf4]) and the `MgrasDmaEdit*` routines. Nothing in the context switch routine `MgrasCtxsw` (0x7930 [0x7ac0]), the pipe-owner switch `MgrasPcxSwap` (0x3e60 [0x3e30]), `MgrasExit` (0x2690 [0x2630]) or the client teardown `MgrasDestroyDDRN` (0x2c7c [0x2c18]) writes them.
- The kernel's own saved state on a switch is the one in `HQ3.h` (configuration, bus configuration and enables to a kernel record, then the board's save routine by microcode address, then the 63-word image written through the user FIFO). Those 63 words carry no table base, count or offset: words 0 to 39 are the slot address, flags, window state, bank pair and the X server's raster registers, and 40 to 62 are zero in every traced image. So the kernel does not save or restore the table registers.
- The one switch-time touch is slot 2, the kernel's own table. `MgrasPcxSwap` calls `MgrasResetTxTbl_Kern` with slot 2 (call at 0x4854 [0x4778]; argument `addiu a1, 2` at 0x4850) on the path where the owner changes and the incoming context needs it, and `MgrasEramRead`/`MgrasEramWrite` (0xf54, 0x1224 [0xf18, 0x11f0]) and the overlap save and restore routines in `mgras_texsr.o` install slot 2 around each use (`MgrasInstallTxTbl_Kern` calls at 0xf90, 0x1260, and 0x2a4, 0x62c, 0x670 in `mgras_texsr.o` [0xf5c, 0x122c, 0x29c, 0x630, 0x674]). The reset writes the slot's base register 0x820+2s with 9, zeroes the count register 0x82B+s and the offset register 0x830+s, writes 0x84B+s, and follows with five sync words (0xE0100).
- Every client request rewrites its slot. `mgrasDmaUtil` first calls `mgrasTeardown` for the slot (call at 0xea8 [same]), which, when the slot holds a mapping, writes register 0x84B+s with the 0x180000 flag and five sync words (0x7f8 to 0x864), and clears the slot's software state. On success it writes the base (0x820+2s, physical address of the kernel table plus 12), the count (0x82B+s) and the offset (0x830+s) registers (0x12a8 to 0x1348). The slot registers are programmed only by a request, never by an event. A user kick that uses a slot without a new request does not touch them.
- Ownership. The software slot record is per open of the device: `mgrasDmaUtil` takes its record at the client's private structure (pointer at +0x70) plus 0x288 plus 80 bytes per slot, so two clients each have their own record for slot 0, but the table registers are one set per board. The last request to program a slot wins and nothing orders a later kick against it. Slot 1 is different: its record is a shared, counted pool (pointer at client private +0x470 plus 0x10), released only when its count falls below 2 (`MgrasDestroyDMA` 0x754 to 0x768). Slot 2 is refused for client requests: both request entry points compare the slot argument with 2 and return error 22 (`MgrasDmaUtil_Single` at 0x1450 [0x1434]; `MgrasDmaUtil_Multi` at 0x1668 and 0x16b0 in 6.5.13f; the 6.5.30m routine reads the slot at 0x1628, 0x166c and 0x1694, the compare itself was not re-read). Slots 0, 1, 3 and 4 are not restricted by client type: nothing in the ioctl dispatcher (`MgrasPrivate`, 0x5554 [0x55d0]; the calls at 0x64d0, 0x6518, 0x658c [0x6570, 0x65b8, 0x662c]) tests who is asking, so a GL client may take slot 0 (the library does for reads). A 32-bit caller's 4-byte list entries are widened by `copyin_xlate` (`MgrasDmaUtil_Multi` 0x15dc), which settles the inference in entry 16.
- Exit and close. `MgrasExit` (calls to `MgrasDestroyDMA` at 0x27c0 and 0x289c [0x2760, 0x2838]) and `MgrasDestroyDDRN` (0x2d50 [0x2cec]) run `MgrasDestroyDMA` (0x6f0 [0x6ec]), which for slots 4 down to 0 calls `mgrasReleasePoolMemory`, which unlocks the client's pinned user pages and frees the three per-slot arrays (`mgrasReleasePoolUserMemory`) and then the kernel table (`mgrasReleasePoolTxMemory`, kmem free of the table pointer). None of these routines, nor `mgrasTeardown`, is called here and none writes a slot register: after a client exits, the board's base, count and offset registers still hold the freed table's address (software expectation from the code). Whether the stale registers matter depends on whether the board keeps those registers per context; see below.

Microcode read. Builds: the host interface microcode image `hq3_revB_HQ4.bin` of 6.5.13f and 6.5.30m (identical, sha256 `5305381f...`; the listings are `deed63f3...` and `a696e977...`, same code, different assembly dates), and the older image in the gr4 root (listing `2d35e2ec...`, banner 1998), whose save routine has the same layout at the same address. The kernel starts the save at 0x4FC in 6.5.13f as well: `MgrasCtxsw`'s store of the immediate 0x4FC is at `mgras.o` text offset 0xa530. Instructions are 24 bits, one per image word; the listing carries a 512-entry token dispatch table and a source-line table, so every address below maps to a source line of the context-switch module (names not recorded here). The jump, immediate and register-move forms are inferred from the data (the tool marks them with a question mark); nothing states the instruction set, so a reading below that depends on a form says so.

Software expectation (machine words):

- Nothing jumps to 0x4FC: it is started only from the host, as the kernel does. It is the tail of a longer routine, whose entry is vector 8 (word 8 of the image, jump to 0x40C): from 0x4FB the code runs straight through 0x4FC to 0x530, where it jumps to address 0 and the sequencer restarts. 0x4FC to 0x530 (source lines 879 to 987) is 53 instructions, straight-line, no loop. It sends 26 register values to the geometry engine (moves whose destination field is 5, from 21 distinct source registers numbered 0xC1 to 0xDB, with the 0xCB register read four times running and three sends from 0xD6 to 0xD8 whose low operand byte is 8 rather than 1), plus one pointer-register immediate (0x509, register 6 set to 0x0C8C), a call to the shared header routine at 0x406 (0x501) and a wait loop (0x523). It contains no immediate that names a host-address-generator register index.
- The only host-address-generator-indexed code in the microcode is a list at 0x452 to 0x4F3 (source lines 595 to 857, pointer register 14 loaded with the register index in the high byte and the byte width in the low byte, then a call to the shared word-move routine at 0x3FD). It covers the host-address-generator register indices of `HQ3.h` in order with the right widths: 0x41 to 0x4F (15 words), 0x00 to 0x03 (one 16-byte move), 0x04 to 0x0B, 0x0C and 0x0E (8 bytes each: the two display list jumps), 0x10 to 0x1F (the two stack save banks), 0x20, 0x22, 0x24, 0x26, 0x28 (8 bytes each: the five table bases), 0x2A (page size), 0x2B to 0x2F (the five counts), 0x30 to 0x34 (the five offsets), 0x35, 0x36, and then 0x00 to 0x0A again under a different block value (0x0A instead of 0x48). So the table base, count and offset registers of the table slots are in it. This is where the match to the register file is exact: 8-byte registers get 8-byte moves, the rest 4. The moves write from the data-path source register (0xDB) to the context RAM through pointer registers 12 and 8 (the shared routine's moves are `0xDB -> destination 12` and `0xDB -> destination 8`): by the form read, they are writes into the RAM, not reads out of it. That reading of direction rests on the register-move form and is inferred.
- That list is not on the path the kernel starts. The vector 8 entry tests four flags (0x40C to 0x413); when any is set it takes the long path (0x42C, through the list, then the tail at 0x4FB); when none is set it jumps from 0x42A straight to 0x4FB. Starting at 0x4FC skips both.
- The same register-index pattern shows two shorter writes in the vector 4 entry (the load phase, 0x36B): index 0x40 at 0x3E6 and a block write at 0x3F1 (pointer register 14 = 0x0050). The 0x0050 is a mode, not a count: one word is moved after it.

Graded answer to the question (are the table base, count and offset registers saved and restored per context by the microcode):

- Not saved by the routine the kernel starts (0x4FC to 0x530): software expectation that it holds no host-address-generator register index and no loop over a context RAM. The 26 register values it sends are sourced from registers the instruction set does not yet name, so a host-address-generator value among them cannot be excluded by index; the shapes do not fit the slot registers (the slot state would be 20 words: five 8-byte bases, five counts, five offsets, in three groups, and nothing sends them in those groups). Grade: not saved by the kernel-started path, high confidence, not proven for the unnamed sources.
- Restored (written back) from the data stream on the long path of vector 8, including the table bases, counts and offsets: inferred from the move direction above. What starts that path, and where its data comes from, is not decoded; the kernel does not trace it (its 63-word image has no slot words and the load phase at vector 4 does not write them). Reading the four flag tests as DMA-in-progress conditions makes the long path a DMA-in-flight switch handler, with an ordinary switch (HQ idle) taking the short path. Grade: inferred, medium; settled by decoding what sets the four flags.
- Net for the table registers: the kernel-started switch neither saves nor rewrites them (software expectation); the microcode has a restore of them for an in-flight DMA (inferred); so for a plain switch they behave as board-global registers and two clients that program the same slot do overwrite each other.

Settling test run: decode of the save entry and every immediate store in the context-switch module for host-address-generator register indices, the test named above. Outcome: no index in the save entry; one complete index list on the vector 8 long path; no code path from the kernel's 0x4FC to it. Not run: execution of the microcode, or a board read of `HQ3_HAG_CTX` across a switch. What would settle the remainder: identify the register numbers 0xC0 to 0xDF in the instruction set (which are context RAM read ports), or read `HQ3_HAG_CTX` after a switch between two clients that program slot 0 differently.

Second reading, with a disassembler over the kernel objects. The question was whether the table bases (registers 0x20 to 0x28, slot 0 is 0x20 and 0x21), counts and offsets, or the raster-interface state, ride in the per-context state of a switch, so that a switch back to the X server would restore its own slot 0. Text offsets are 6.5.13f first, 6.5.30m in brackets. `mgras.o` is the 6.5.13f object `7dac2718...` from the `mgras.a` of that release, and `af04a6ba...`; the microcode is the 6.5.13f listing `deed63f3...`.

Software expectation:

- One start of the save, and it is the short entry. In all sixteen members of the 6.5.13f `mgras.a`, the only store of a microcode start address to the board's start register (board base plus 0x130500) is in `MgrasCtxsw`: `addiu t0, 0x4fc` at 0x7a94 [0x7c3c], `sw` at 0x7a9c [0x7c40]. (File offset 0xa530 is the same store; `.text` starts at file offset 0x2a9c.) Nothing in the kernel starts vector 8 (0x40C) or any other entry.
- Table registers are written only by the kernel, through the privileged command window (board base plus 0x130400), as command words of the form register number shifted left 8 or'd with a width word (`MgrasInstallTxTbl_Kern` 0x1f0 to 0x288, `MgrasResetTxTbl_Kern` 0x2dc to 0x320 in `mgras_dma.o`). The `0x820($s0)` and `0x830($s0)` operands in `MgrasPcxSwap` (0x417c to 0x4df8) are fields of a software record, not register writes. A user FIFO cannot program them: the command-FIFO privilege violation interrupt (`MgrasGeneralInterrupt`, bit 14) exists for that.
- The switch-time hardware touch is slot 2 only (`MgrasPcxSwap` calls `MgrasResetTxTbl_Kern` with slot 2 at 0x4854 [0x4778]). Slot 0 is not rewritten, saved or restored by any kernel routine on a switch, a request, a release or a close (see above).
- The load phase cannot restore them. Every call of the shared register-move routine (0x3FD) in the image is inside 0x455 to 0x4F2, the long path of the save entry. The load (vector 4, 0x36B to 0x3FC) writes only register index 0x40 (0x3E5 to 0x3E7) and a block under mode 0x50 (0x3F1 to 0x3F2). The 63-word image the kernel feeds it carries no table word (above). So whatever the long list does, the incoming context is not given a table base by the load.
- The register set the short save sends to the geometry engine (0x4FC to 0x522, sources r1 to r24, three of them 64-bit sends from r22 to r24 at 0x51C to 0x51E) is the mirror of the set the load fills from the stream (0x3AC to 0x3CD). That pair is the host-interface working state that goes into the context's geometry-engine memory slot (0x17C7 words apart); a slot record has no room shown for twenty table words, and three 64-bit sends are fewer than the five bases.
- The load (0x375 to 0x37B) carries the same four-flag test as the save (0x40C to 0x413), each leading to a variant path. So the flags are a common condition tested by both phases, which fits an in-flight host transfer (inferred, not decoded).

Graded answer for IRIX 6.5.13f and 6.5.30m on an Octane with IMPACT graphics:

- Are the table bases, counts and offsets (and so the server's slot 0) part of what a switch saves and restores: no. Software expectation for the kernel (single start at 0x4FC, no kernel writer on a switch, no table word in the image) and for the load (no register-index writes). Inferred, high confidence, for the save: the short entry sends only the working-register set that mirrors the load, and the one full list of table registers is on a path nothing starts. Unknown: the semantics of the register-move forms (no instruction-set document), and whether the context RAMs at 0x50200 and 0x50300 keep a copy by hardware outside the microcode (the header names them; no kernel routine was found that reads them by name, a search by address window only, not exhaustive).
- Is the raster-interface state per context: the raster registers are not saved by the board (`HQ3.h`, context management; image words 18 to 39 are the X server's screen-wide registers re-sent from its shadow, none from a read-back). The context RAM named for the raster interface (0x50200) has no reader found in the 6.5.13f `mgras.a` (address-window search, not exhaustive) and no index writes in the load. The claim that the host-address-generator and raster-interface context RAMs hold these registers in each context's slot record has no support in the kernel, the image or the microcode entries the kernel uses.
- Net: after a GL client programs slot 0 and releases it, the next server copy through slot 0 uses the freed table, on 6.5.13f and 6.5.30m. A switch back to the server does not restore it. This agrees with the microcode reading above and with the display-server section below; the first answer (board-global, the server installs slot 0 once, neither kernel switch nor save touches them) stands with one correction: the kernel does touch slot 2 at a switch, and "the save does not touch them" is software expectation for the entry the kernel starts, not for the microcode as a whole.

What would settle the remainder on hardware: read registers 0x20 to 0x28 and `HQ3_HAG_CTX` before and after a switch between two clients that program slot 0 differently, then run one server copy after the second client exits. That needs an Octane with IMPACT graphics online and the owner's agreement under the physical-test rule; no proposal has been made. Without hardware: name the register numbers 0xC0 to 0xDF and the move destinations in the instruction set (the vendor's instruction exerciser in the diagnostics is the likeliest published source), then re-decode 0x452 to 0x4F3 and 0x4FC to 0x522.

## Who programs the display server's slot, and whether it restores it

Question: after a GL client has reprogrammed a table slot the display server also uses (previous two sections), how does the server get its mapping back. Builds: the X driver `impactsr.so` of 6.5.13f (`ed8a8191...`) and 6.5.30m (`ff37f8cf...`), and `libGLcore.so` of both (`b1fef785...`, `7030d7b1...`). The server program `Xsgi` itself holds no table request: neither build's `Xsgi` contains the request's command constant. Addresses are 6.5.13f first, 6.5.30m in brackets. Read from the machine words, not executed.

Command map, from the kernel's ioctl dispatcher in `mgras.o` (a small interpreter over the compare tree, checked against the handler blocks): table requests are 0x6d67000b (single), 0x6d67000d (multi), 0x6d67000e (replace), 0x6d67000f (append) and 0x6d67001f (release); 0x6d67001e is the texture share call. 0x6d670063, used by the copy and draw routines, reaches a branch that only logs a kernel message and changes no table. A request's first word is a flag set (bit 2 list given, bit 3 flush, bits 0 and 1 release), the second the slot.

Software expectation. The server issues the single request (0x0b) from these places and no others in either build:

- `mgrasKernInit` (0x5e50f850 [0x15b80e0]): once, at screen start, flags 0xC, slot 0, one 16 KiB region of its own (word 0x4000). It is reached only from `mgrasInit` (call at 0x5e510a18 [0x15b8650]), the screen initialiser. This is the slot-0 install the trace shows (count 4 is 16 KiB in 4 KiB pages).
- `mgrasCloseScreen` (0x5e506364 [0x15b7660], request at 0x5e506478 [0x15b777c]): flags 3, slot 0, then frees the 16 KiB region. This is the only release of slot 0.
- Host pixel transfers install their own slot per call and release it after: `mgrasDrawPixels` (0x5e526bbc [0x1697a20], requests at 0x5e5272b0, 0x5e527aec, 0x5e527ba8, 0x5e527c18 [0x1698090, 0x169888c, 0x1698934, 0x1698990]), `mgrasReadFBBlock` (0x5e5166c4 [0x166a2e0]) and `mgrasWriteFBSubBlock` (0x5e515bfc [0x1669810], 0x5e51603c [0x1669c50]) with slot 3 and flags 0xC then 3 where the slot field was decoded (DrawPixels, ReadFBBlock); `mgrasReadPixels` (0x5e523390 [0x16aa680], 0x5e524644 and 0x5e524718) builds the same request from a global copy and its slot field was not decoded. None of these touches slot 0.
- Screen-to-screen copies and weaves make no table request. `mgrasCopyPixels` (0x5e4fe310 [0x16af3c0]) writes the host-address-generator registers and the start word itself through the command window, on two paths: start word 0xB9 (0x5e4fe8cc to 0x5e4fe8d4, the value read from a constant table at 0x5e546980) and 0xB1 (0x5e4fedc8 to 0x5e4fedd4, built as 0x2C400381 shifted left ten). [0x16af970 and 0x16afe64.] Its only ioctl is the 0x63 log call. So the copy path runs on whatever mapping slot 0 holds when it kicks. It has no flag recording that slot 0 is the server's and no callback that reinstalls it: no other site in either build writes slot 0, and no expose, restore or context-regain handler leads to `mgrasKernInit`.

So the answer is none of the three candidates. The server programs slot 0 once at screen start and releases it at screen close, and assumes it stays.

The GL library side. `__glMgr_LockSingleDMAPool` (0x0dab29e0 [0x0d9c2560]) and `__glMgr_UnlockSingleDMAPool` (0x0dab2b10 [0x0d9c26a0]) issue the same request with a pool index as the slot: lock with flags 0xD, unlock with flags 3. The library keeps its own cache of the locked range per pool at context offset 0x7D00 plus 16 per pool and skips the request when the new buffer lies inside the range already locked (0x0dab2a0c to 0x0dab2a5c), so repeated reads reuse one install. It has no knowledge of the server's use of the slot.

What the kernel does with that (previous section): the lock rewrites the board's base, count and offset registers; the unlock frees the kernel's table and the pinned pages and writes only the invalidate register and sync words, leaving base and count pointing at the freed table.

Whether a server copy can then run against the freed table: yes, in the code. After a GL client has installed and released slot 0, the next `mgrasCopyPixels` kick in the server uses the registers as the client left them, with no reinstall and no check, on both builds. With the registers board-global (the previous section and the microcode reading), real hardware would perform that copy's transfers through whatever the freed table's memory holds, stale or reused. The picture the server draws after the client exits is therefore not guaranteed by any code in the server; a wrong or empty screen in that case follows from the code. This depends on the copy's start word selecting slot 0, which the trace states and these routines do not show (the 0xB9 and 0xB1 words' table select bits were not decoded), and on the GL client using slot 0, which the call-site reading below settles for the held library build.

The pool index at the library's call sites, read in the held `libGLcore.so` (`usr/gfx/arch/IP28GR432/libGLcore.so`, sha256 `eca0027567a5ae88...5c2e`, the build the file checklist takes from the 6.5.0 distribution; not the 6.5.13f and 6.5.30m builds above, which this root does not hold, so their call sites are unread). Addresses are in that build. `__glMgr_LockSingleDMAPool` (0xdade018) stores its sixth argument (a5) as the request's second word (0xdade0bc) next to the flags 0xD (0xdade0b8) and sends request 0x6d67000b (0xdade0f0), so the pool index is the slot (software expectation; the same function indexes its cache at context offset 0x7D00 plus 16 per pool, 0xdade054). Sixteen call sites, found by every load of the function's global-offset-table slot in the text:

- Slot 3 always: `mgrTM_DoTexLoad` (0xdabfc7c, 0xdabfd14), `mgrTM_DoTexRead` (0xdac08fc, 0xdac099c, 0xdac1318, 0xdac13b4), `__glMgrim_GetHistogramEXT` (0xdacb514) and `__glMgrim_GetMinmaxEXT` (0xdacd314). The register resolves to 3 at every one of these sites; the plain sets are `addiu` at 0xdabfc60, 0xdac08e4, 0xdacb500 and 0xdacd300.
- Slot 0 always: `mgrTM_SR_TexRead` (0xdac24d4, 0xdac259c; the register is zeroed at 0xdac24a8) and `__glMgrSlowCopyPixels` (0xda85ea8, 0xda85f50; its pool register is zeroed at 0xda85e7c and written nowhere else in the routine).
- Either, by a flag byte: `__glMgrDoReadPixels` (0xda866d0, 0xda86768) uses slot 3 when the byte at context offset 0x7c7c (read at 0xda865d4) is zero and slot 0 otherwise (the register is zeroed at 0xda865e0 and set to 3 at 0xda869f8). The only other access to that displacement anywhere in the library's text is a clear in `__glMgrInitPixels` (0xdaf2ab4), so no store that names the offset sets it; a store through a computed base would not show in that search (unknown). `__glMgrSendPixels` (0xda84f98, 0xda85048) keeps its slot at stack offset 0xf0: slot 3 when the byte at its argument record's offset 0xc0 (read at 0xda84334) is zero, slot 0 otherwise (0xda84340 and 0xda84e0c). That byte is set by `__glMgrSlowCopyPixels` at 0xda85e68 to the result of a size product against 0x8000, and `__glMgr_UseDMAForRead` and `__glMgr_UseDMAForWrite` return 1 at once when it is nonzero (0xdaddf80 and 0xdadddf4), so it reads as a use-DMA flag (inferred).

So in this build the GL library does use slot 0, the slot the display server installs once and assumes: always for the slow copy path and the `mgrTM_SR_TexRead` texture read, and for a pixel send or read whose flag byte selects it. A client's lock and unlock of slot 0 therefore rewrites and then frees the table the server's later screen-to-screen copies run against, which is the case this section reasoned about from the code above (software expectation for this build; whether real hardware keeps one table for both is the board-global register question of the two previous sections, which this reading does not touch).

Still open: which table each start word (0xB9, 0xB1) selects. Settling test: decode the start word's select bits in the host-address-generator microcode. The 6.5.13f and 6.5.30m call sites are unread; the same eight-routine search on those builds would confirm the slot choices carry over.

## Texture memory and slots 1 and 2

Which table each texture transfer uses, and what a context switch does about texture memory. Read from the 6.5.30
kernel members for texture and from the client library; the words are in
[the texture transfer list](../opengl/gl-commands.md#texture-transfers).

- **Slot 2 is the kernel's own table.** The kernel's block save (read 16 KiB of texture memory to host memory) and
  block restore (write it back) use the DMA kick bytes `0xbd` and `0xa5`, which are slot 2 (`(slot << 1) | 0xb9` and
  `(slot << 1) | 0xa1`; see the kick byte above). The overlap save and restore routines install slot 2 around each use (as do the geometry-engine memory read
  and write routines), and the overlap save resets slot 2 on its failure path. Both client request entry points
  refuse slot 2 with error 22. Software expectation from the code.
- **A save or restore is not a per-switch event.** The kernel saves a texture space's blocks when a new texture space
  is added that overlaps it in texture memory (`MgrasAddTexSpace` calls the overlap save) and restores them when the
  owning context needs them back (`MgrasRestoreOverlap`, which also runs the context switch routine itself). A plain
  switch between two contexts that do not overlap in texture memory moves no texture data and sends no texture
  words. Inferred from the call structure; the texture manager's state block (0xd28 bytes) is per board.
- **The per-context base.** Each texture space has a base in the texture memory, chosen by the texture manager
  (`MgrasPlaceBaseAddr`, an index compared against 0x100 blocks of 16 KiB) and written to the board with the
  texture-base token (`0x0000eb04`, low half the base), once with base 0 and then with the new base, again on every
  restore. The kernel's texture record holds each space's base and sends it again when the space is restored. Software expectation for the writer; whether the board keeps a per-context
  copy of the base is unknown.
- **Slot 1** is the client's: the geometry-engine DMA set-up the client sends before a pixel or texture restore
  (header `0x00009d10` and four words) is followed by descriptor words and kick `0xa3`, which is slot 1 under the kick
  byte layout. In the kernel slot 1 is the shared, counted pool (released only when its count falls below 2).
  Software expectation for the byte and the pool; which texture operation the client sends it for is in the texture transfer
  list.
- **Client texture loads and reads** do not use slot 1 or 2: `mgrTM_DoTexLoad`, `mgrTM_DoTexRead` and the histogram
  and minmax reads lock slot 3, and the slow texture read `mgrTM_SR_TexRead` locks slot 0.
- **What the board saves for texture at a switch.** The 63-word image has no texture word, and the microcode entry
  the kernel starts has no texture-memory move (see above). Unknown whether the texture engine's own registers
  (TL_MODE, TL_WBUFFER, TEXMODE1 and TEXMODE2, sent again on each restore) are held per context on the board; the
  restore path re-sends them, which is how the software expects them lost.


## Unknown

- **Unknown: whether the board keeps the table base, count and offset registers per context.** The kernel never saves
  or restores them and the entry it starts does not touch them; the long microcode path that moves them is started
  by nothing in IRIX. It would be settled by reading registers `0x20` to `0x28` and the HAG context RAM
  (`+0x50300`) on a board before and after a switch between two clients that program slot 0 differently.
- **Unknown: the instruction set of the host-interface program.** The register numbers `0xc0` to `0xdf` (the
  context RAM read ports) and the move destinations are not named, so a table register among the 26 values the short
  save sends cannot be excluded by index. It would be settled by the host-interface instruction set (the
  diagnostic's instruction exerciser is the likeliest published description) or a program-counter trace.
- **Unknown: what the four flags at the head of the save and load entries mean.** Read as in-flight-DMA conditions
  by inference only. Settled by decoding what sets them.
- **Unknown: which table each X server copy start word (`0xb9`, `0xb1`) selects.** The kick-byte layout above says
  bits 3:1 are the pool; the server's copy routine builds those words from a constant and a shifted value, and which
  slot they hold in that field was not decoded. Settled by decoding the field in the copy routine.
- **Unknown: the role of register `0x4b + s`.** Written with `0x180000` when a slot is released.
- **Unknown: whether the 6.5.13f and 6.5.30m call sites of the pool lock use the same slots as the 6.5.0 build.**
  Settled by the same call-site search on those builds.
