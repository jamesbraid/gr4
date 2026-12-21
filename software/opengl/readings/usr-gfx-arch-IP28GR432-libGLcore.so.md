# Readings: `usr/gfx/arch/IP28GR432/libGLcore.so`

One entry per routine, filed here from the reading batches by binary.

### `__glMgrim_RenderMode` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda6e7e4

Grade: inferred.

Role (from name): `__glMgrim_RenderMode` is the hardware side of `glRenderMode`. It reads and updates the context through the global pointer at 0x1010, and it compares the mode argument against 0x1c00, 0x1c01 and 0x1c02, the standard OpenGL render, feedback and select enums. It calls `__glMgrGetFeedbackData` (call 3) and `__glMgrGetSelectData` (call 16) on separate paths, each with a0 = 0x1c00, and which mode reaches each is not decoded. Errors go through `__glSetError` with 0x500 or 0x502, and ioctl requests 0x6d670012 and 0x6d670013 drive the device, with `perror` and `abort` on failure. The enum mapping is inferred from the standard values, and the ioctl meanings are inferred from the call pattern.

Reviewed: 2026-11-12

### `MakeCurrentRead` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda70048

Grade: inferred.

`MakeCurrentRead` binds a draw and read drawable pair to the context. It calls `__glPixmapMakeCurrent` and `__glMakeCurrentBuffers`, sizes the window with `__glFindWindowSize`, and sets the draw and read buffers with `__glMgrasDrawBuffer` and `__glMgrasReadBuffer`. A path through the routine initialises hardware state with `mgrTM_Init` and the `__glMgrInit` family, reads environment variables with `getenv` and `strcmp`, and sends several requests in the 0x6d67 family to the device. Which variables and requests matter in each case is not decoded.

Reviewed: 2026-11-12

### `__glMgrasInitDefaultValues` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda719b8

Grade: inferred.

`__glMgrasInitDefaultValues` fills a context's default state (role from the name and from its call to `__glMgrasInitOpenGLDefaultValues`). It stores words into the context at offsets from 0x94b0 to 0x98a4 (the largest group at 0x96c0 through 0x98a4), and loads defaults from fixed data near 0xdbfb2c8. It sends fields to the device with `__glMgrasWrite`, keyed by token numbers 0x110 to 0x114, 0x116, 0x142 to 0x145, 0x156, 0x157, 0x182, 0x184, 0x185, 0x188, 0x189, 0x18b, 0x192, 0x8c and 0xc000160 to 0xc00016f, and with `__glMgrasSet` for 0x15a, 0x15b and 0x187. It also issues an ioctl with request 0x6d670017. The tokens are the routine's own values, and no register map is cited for them.

Reviewed: 2026-11-12

- `__glMgrSendPixels` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda84274
  **Inferred.** Sends pixels to the board and locks a pool slot first. It reads the byte at offset 0xc0 of its first argument (load at 0xda84334) and keeps slot 3 when that byte is zero and slot 0 otherwise in the stack word at offset 0xf0 (stores at 0xda84340 and 0xda84e0c). It then calls `__glMgr_LockSingleDMAPool` at 0xda84f98 and again at 0xda85048, loading the slot at 0xda84f64 and 0xda85040.

- `__glMgrSlowCopyPixels` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda85d90
  **Inferred.** Copies pixels through the host path. It multiplies record words and stores the result of comparing the product with 0x8000 as a byte at offset 0xc0 (store at 0xda85e68), locks the transfer buffer with `__glMgr_LockSingleDMAPool` at 0xda85ea8 and again at 0xda85f50 with a pool index that is a register zeroed at 0xda85e7c, and calls `__glMgrMakePixelDesc` at 0xda86100 and at 0xda862cc, where it passes 2. It stores 2 at offset 0x8c (0xda85fbc). The name suggests a fallback copy; the code evidence is the locked buffer and the descriptor build.

- `__glMgrDoReadPixels` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda86564
  **Inferred.** Reads pixels back from the board. It reads the byte at context offset 0x7c7c (load at 0xda865d4) and picks pool 3 when it is zero (set at 0xda869f8) and pool 0 otherwise (zeroed at 0xda865e0). It rewrites the transfer-mode shadow word at context offset 0x97e4 (the base plus 0x10000 less 0x681c) from the format enumerant (stores at 0xda8663c and 0xda866a0), and calls `__glMgr_LockSingleDMAPool` at 0xda866d0 and 0xda86768 with that pool index.

### `Global_TM_Interface` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdab6974

Grade: inferred.

`Global_TM_Interface` appears to pass a texture-memory descriptor to the device. It reads the descriptor through the pointer at `a1+20`, compares a float field against zero, and sends one ioctl with request 0x6d670010. It then writes two state tokens, 0x1a0 and 0x18b, through `__glMgrasWrite`, with values from fixed data near 0xdbfb3e8 and 0xdbfb3cc. The descriptor layout is not decoded, and the name is the only hint that the routine serves all contexts.

Reviewed: 2026-11-12

### `mgrTM_SetBasereg` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdab6d80

Grade: inferred.

`mgrTM_SetBasereg` sends a texture base setting to the device. It reads a byte at `a0+0x9200`, a word at `a0+0x91fc`, and a halfword from the texture state at +0x52. It issues ioctl request 0x6d670010 with a stack buffer only when the byte is zero and the halfword is positive (branches at 0xdab6da4 and 0xdab6db0). Failures call `perror` and `abort`. It shares its request number with `Global_TM_Interface`, but which field supplies the base value is not decoded.

Reviewed: 2026-11-12

### `mgrTM_VidTexWait` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabb6d0

Grade: inferred.

`mgrTM_VidTexWait` appears to deal with video-texture state, and which comparison results lead to its ioctl is not decoded. It compares the bytes at +0xb7 and +0xb8 of its a1 argument with the bytes at the same offsets in the record at the global pointer [0xdbfcaf0], and tests the byte at +0xc1 of a1 against zero; several of these tests return early. It sends ioctl request 0x6d670016 with a stack buffer (call 1), and its error paths call `__glSetError` with 0x502. Near the end it calls `sginap(0)`, which suggests a yield in a wait. What the routine caches, and the condition it waits for, are not established.

Reviewed: 2026-11-12

### `RestoreData` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabda38

Grade: inferred.

Role (from name): `RestoreData` writes saved texture-memory data back into the context. It reads fields from the saved record at `a1+24` and its pointer chain, and updates page bookkeeping at `a0+37372` offsets 0x48c and 0x494. A branch at 0xdabda7c compares the word at `a0+37464` with the word at offset 0x4cc of `[a0+37372]`. When they are equal it calls `__glMgrasWrite` with tokens 0x1a1, 0x1a3 and 0x1a2 (the 0x1a3 call sits behind a further comparison at 0xdabdb24), passes 0x74080 in a6 to the last of them, calls `mgrTM_SR_TexLoad` at 0xdabdba4 and returns its result at 0xdabdbc4. When they differ it sends ioctl request 0x6d670029 with the caller's own `a2` and `a3`, and calls `perror` and `abort` on failure. The record layout is not decoded.

Reviewed: 2026-11-12

### `mgrTM_AppendPages` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabe1a4

Grade: inferred.

`mgrTM_AppendPages` adds page records to the texture-memory page list. It copies fields from its descriptor arguments (`a1+16` and `a2`) into the context at `a0+0x921c` through `a0+0x922c`, and updates a halfword counter at `a0+37372+0x4d0`. It sends the records to the device with ioctl request 0x6d67000f, and on another path with 0x6d670029. The word "page" comes from the name and the call pattern.

Reviewed: 2026-11-12

### `mgrTM_LockSaveData` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabe368

Grade: inferred.

Role (from name): `mgrTM_LockSaveData` records a save descriptor and locks it on the device. It reads fields from `a1` and from the record at `a1+24`, then stores four words at `a0+0x9238` through `a0+0x9244`. It sends the block with ioctl request 0x6d67000e (call 1 at 0xdabe3fc). After a negative return the facts show the same request issued again (call 2 at 0xdabe440), followed by `mgrTM_UnlockPages` (call 3) and then `perror` and `abort`; which of those outcomes lead to `abort` is not decoded. What "lock" means on the device side is inferred from the name.

Reviewed: 2026-11-12

### `mgrTM_UnlockSaveData` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabe494

Grade: inferred.

`mgrTM_UnlockSaveData` appears to release the save lock; the name is the only evidence for that. It callocs a temporary array sized by the halfword at `a1+36` with element size 4, and stores words into the context at `a0+0x920c` and `a0+0x9210`. It issues ioctl request 0x6d67001f with a2 = `a0+37380`, and frees the array after the ioctl succeeds. It calls `perror` and `abort` when the allocation or the ioctl fails. `mgrTM_UnlockPages` uses the same ioctl request.

Reviewed: 2026-11-12

### `mgrTM_UnlockPages` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabe608

Grade: inferred.

`mgrTM_UnlockPages` updates page-state halfwords in the context at offsets 0x20, 0x28 and 0x4d0. It sends a page list to the device with ioctl request 0x6d67001f, using a stack buffer at `sp-8304`. A buffer that size suggests a list of records, but the record format is not decoded. Failures call `perror` and `abort`.

Reviewed: 2026-11-12

### `mgrTM_InitDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabed1c

Grade: inferred.

Role (from name): `mgrTM_InitDMAPool` sets up the texture DMA pool. It sends ioctl request 0x6d670024, and when that returns a positive value it queries the page size with `getpagesize`. It clears a 4096-byte block with `bzero` and sends ioctl request 0x6d67000d with a4 = 0x1000. It fills a descriptor for the pool. When the word at offset 0x4d8 of the context record is zero (branch at 0xdabeddc) it calls `acreate` and then `amallopt` with a0 = 5 and a1 = 0x400000. Failure paths call `perror` and `abort`, and the sizes and option numbers are not decoded.

Reviewed: 2026-11-12

### `mgrTM_FreeDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabefa8

Grade: inferred.

Role (from name): `mgrTM_FreeDMAPool` tears down the pool that `mgrTM_InitDMAPool` builds. It deletes the arena with `adelete`, unmaps and frees the buffers with `munmap` and `free`, and sends ioctl request 0x6d67000d again with a4 = 3, where the init routine's call passes a larger a4 and a3 is 1 in both. It also calls `mgrTM_UnlockPages`, `mgrTM_FreeSaveData`, `perror` and `fprintf`, and aborts on the failure paths. The `adelete`, `munmap` and `free` calls are each behind a branch on a context field. Reading the second use of 0x6d67000d as a release rests on the call pattern, not on a documented request.

Reviewed: 2026-11-12

### `mgrTM_DoTexRead` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdac0444

Grade: inferred.

`mgrTM_DoTexRead` appears to read texture image data back from texture memory. It takes the texture record at index `a1` from the table at `a0`, sizes the transfer with `__glElementsPerGroup` and `__glBytesPerElement`, and locks and unlocks a DMA pool around it. It saves and restores render state with `__glMgrSaveRSS` and `__glMgrRestoreRSS`, converts texels with `__glMgr_FormatTexels`, and sends ioctl request 0x6d670015, then waits with `__glMgrWaitForDMARead`. The values 0x4 and 0x8000 that later branches compare against `a7` are not identified.

Reviewed: 2026-11-12

- `mgrTM_DoCopyTex` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdac1544.
  Appears to be the copy-texture worker of the texture path. It reads state from the global at 0x1010, calls mgrTM_VidTexWait, mgrTM_SetLoadBuffer and mgrTM_SendTlMode (0xdac169c, 0xdac16cc, 0xdac16dc), then writes a series of register values through __glMgrasWrite (0xdac1788 to 0xdac18f0). It sends ioctl request 0x6d670016 at 0xdac1970 and calls __glMgrCopyPixels on its copy paths (0xdac1afc, 0xdac1d30, 0xdac1d7c). The error exits raise 0x501 and 0x502 through __glSetError, which suggests argument checks, but the meaning of register numbers 0x1a2 and 0x1a9 to 0x1ac is not established.
  Grade: inferred.
  Reviewed: 2026-11-12

- `mgrTM_SR_TexRead` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdac2458.
  Appears to read a texture back from the hardware, with a save and restore around the read. It takes a1 as a descriptor (fields at +0x0, +0x4, +0x26, +0x2c, +0x44 and +0x46) and locks a DMA pool slot through __glMgr_LockSingleDMAPool (0xdac24d4, 0xdac259c). It saves and restores pixel state through __glMgrSaveRSS (0xdac26fc) and __glMgrRestoreRSS (0xdac2810), sends ioctl request 0x6d670015 at 0xdac27a0, and waits for the DMA read in __glMgrWaitForDMARead (0xdac27b0). The descriptor field meanings are unconfirmed, and the name alone does not show whether this is the only read variant.
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgr_LockSingleDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdade018.
  Appears to lock one DMA pool slot. The slot table entries are 16 bytes apart (the index is shifted left by 4). The routine reads words at +0x7d04, +0x7d08 and +0x7d10 of the selected entry and writes words at +0x7d04, +0x7d08 and +0x7d0c (0xdade0d4 to 0xdade0dc, 0xdade11c, 0xdade120). It sends ioctl request 0x6d67000b at 0xdade0f0, and returns 1 on the exits at 0xdade0a8 and 0xdade10c and 0 at 0xdade128. The facts do not show whether 1 means the slot was taken or the pool was busy.
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgr_UnlockSingleDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdade144.
  Appears to release the slot that __glMgr_LockSingleDMAPool takes. It sends the same ioctl request 0x6d67000b (0xdade1b0). It stores words at +0x7d08 and +0x7d04 (0xdade1d8, 0xdade1e0); the stored values are not in the facts, so these may not be clears, and the facts show no slot index or stride in this routine. On the failure path (the ioctl result is negative) it calls perror (0xdade1ec) and then abort (0xdade1f8), so a failed release stops the process here.
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgr_LockMultiDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdade2bc.
  Role (from name): lock a set of DMA pool slots, the multi-slot counterpart of the single-slot lock. It makes a call to an unresolved callee at 0xdade308 with a1 scaled by 8, and sends ioctl request 0x6d67000d at 0xdade3dc. A second unresolved call at 0xdade404 and the 0 or 1 return at 0xdade420 are not explained by the facts, so the slot selection rule is unknown.
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgr_UnlockMultiDMAPool` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdade434.
  Role (from name): release the set taken by __glMgr_LockMultiDMAPool. It sends ioctl request 0x6d67000d at 0xdade478, the same request the lock uses, and stores words at +0x7d08 and +0x7d04 (0xdade498, 0xdade49c); the stored values are not in the facts, so these may not be clears. Like the single-slot release, its failure path (the ioctl result is negative) calls perror (0xdade4b4) and abort (0xdade4c0).
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgrAllocERAM` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdae455c.
  Role (from name): an allocation in the graphics engine's extended RAM. The facts show no size arithmetic, and the return value at 0xdae4634 is not resolved. The body is mostly ioctl calls: eight pairs, each a request 0x6d670013 followed by a request 0x6d670012, from 0xdae45d8 through 0xdae4b44. The first ioctl of a pair is skipped when a word of the structure behind the global at 0x1010 is zero (for example the beq at 0xdae45ac). The pairs sit in separate blocks reached through branches that compare a1 with constants (for example 0xdae4590, 0xdae4730 and 0xdae4740); which block a given size takes is not worked out here. Its error exits call perror and then abort in a long chain (0xdae4bb4 to 0xdae4de4), and the purpose of the two request codes is unknown.
  Grade: inferred.
  Reviewed: 2026-11-12

- `__glMgrMakePixelDesc` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdaf600c
  **Software expectation.** Fills a pixel-transfer descriptor at its first argument. It stores the second argument, a transfer-kind selector, at offset 0x8c (store at 0xdaf619c) with the other arguments at offsets 0x10, 0x18, 0x20, 0x24, 0x28, 0x2c, 0x30 and 0x34 (stores at 0xdaf6184 to 0xdaf61a4). Selector values 3, 4, 8 and 9 branch past part of the work (beq at 0xdaf6060 to 0xdaf607c). It also marks the descriptor's cached state invalid by storing -1 at offset 0x1a4 (0xdaf617c) when any cached field differs from the new one.

## Begin routines and small command writers (IRIX 6.5.0 IP28 libGLcore)

The ten `__glMgrBegin` routines are one 40-byte routine with three values changed, so one block credits them (the per-member bytes are checked).

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrBegin*
match: 24 03 .. ..  3c 05 00 07  34 a5 40 80  3c 06 00 17  24 c6 .. ..  03 26 08 21  8c 22 .. ..  ac a3 00 00  03 e0 00 08  ac 82 2f 6c
field: token = u16be@2
field: tablebase = u16be@18
field: slot = u16be@26
shape: Ten instructions: load the begin token into a word, form the command port address 0x74080, form a position-independent table address, load one word from that table, store the token to the port, return and store the table word at +0x2f6c of the context in a0.
varies: The token, the begin token (0x1600 for points up to 0x1f00 for polygon, in steps of 0x100 in the order of the OpenGL mode numbers); the tablebase, the low half of the position-independent table base; and the slot, the offset of the loaded word within that table.
role: Software expectation. Starts one primitive: stores the begin token for its mode (0x1600 points, 0x1700 lines, 0x1800 line strip, 0x1900 line loop, 0x1a00 triangles, 0x1b00 triangle strip, 0x1c00 triangle fan, 0x1d00 quads, 0x1e00 quad strip, 0x1f00 polygon) to the command port at 0x74080 and installs the mode's handler word, read from a table at a fixed offset from the library's data, into the context field at +0x2f6c. The tokens are the begin tokens of gl-commands.md; the routines are at 0xda9010c to 0xda90274 in the 6.5.0 IP28 library.
```

- `__glMgrEnableLighting` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda72264
  **Inferred.** Turns lighting on in the board. It tests bit 0x40 of the context word at +0x6a0 (0xda72264 to 0xda7226c) and, only when that bit is set, stores the command word 0xd00 to the command port at 0x74080 (0xda7227c); otherwise it returns having written nothing.

- `__glMgrDisableLighting` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda72288
  **Inferred.** Turns lighting off in the board by storing the command word 0xe00 to the command port at 0x74080 (0xda72294), with no condition and no other effect.

- `__glMgrEnableLightSource` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda9b874
  **Inferred.** Switches one light on: stores the command word 0x7104 and then its second argument a1, the light selector, to the command port at 0x74080 (0xda9b880, 0xda9b888).

- `__glMgrDisableLightSource` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda9d644
  **Inferred.** Switches one light off: stores the command word 0xa004 and then its second argument a1, the light selector, to the command port at 0x74080 (0xda9d650, 0xda9d658).

- `__glMgrSaveTexmode` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabf42c
  **Software expectation.** Pushes a five-word command: the word 0xe910 followed by its four arguments a0 to a3, each stored in turn to the command port at 0x74080 (0xdabf438 to 0xdabf448). It touches no other state.

- `__glMgrRestoreTexmode` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdabf450
  **Inferred.** Stores the single command word 0xea00 to the command port at 0x74080 (0xdabf45c), the counterpart of the save routine at 0xdabf42c that pushes 0xe910 and four arguments.

- `__glMgrRestoreRSS` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdae415c
  **Inferred.** Stores the single command word 0xd300 to the command port at 0x74080 (0xdae4168) and returns; no argument or context field is read.

- `__glMgrLoadRasterPosInfo` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdae439c
  **Inferred.** Stores the single command word 0xd700 to the command port at 0x74080 (0xdae43a8) and returns; no argument or context field is read.

## Immediate-mode attribute writers (IRIX 6.5.0 IP28 libGLcore)

The small `__glMgrim_` routines for colour, normal, texture coordinate, index, raster position and vertex calls send one token and its operands to the command port at 0x74080. Routines with the same instructions apart from the token constant are grouped below, and each group's block is checked byte for byte against every member; each member's token halves are listed in generated/inventory/families.jsonl rather than repeated here. The token meanings are in [the vertex token path](../../../devices/ge11/vertex-token-path.md).

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 0c .. ..  35 8c .. ..  3c 02 00 07  9c 8d 00 00  00 0c 60 3c  68 8e 00 04  6c 8e 00 0b  01 8d 60 25  fc 4c 40 80  03 e0 00 08  fc 4e 40 80
field: tok0 = u16be@2
field: tok1 = u16be@6
shape: 11 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok0, the high half of the token constant (a lui or ori immediate). The tok1, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Reads three 32-bit values through the pointer in a0 and sends four words with two doubleword stores: the token with the first value, then the other two. The operands are three 32-bit values, unconverted. The members are __glMgrim_Color3fv, __glMgrim_Color3iv, __glMgrim_Color3uiv, __glMgrim_Normal3iv, __glMgrim_RasterPos3fv, __glMgrim_RasterPos3iv, __glMgrim_TexCoord3fv, __glMgrim_TexCoord3iv, __glMgrim_Vertex3fv, __glMgrim_Vertex3iv, The first member is at 0xdbda14c in the 6.5.0 IP28 library and each member is 44 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 00 04 20 3c  00 06 30 3c  3c 0c .. ..  35 8c .. ..  3c 02 00 07  00 05 28 3c  00 0c 60 3c  00 04 20 3e  00 06 30 3e  00 8c 60 25  00 a6 28 25  fc 4c 40 80  03 e0 00 08  fc 45 40 80
field: tok2 = u16be@10
field: tok3 = u16be@14
shape: 14 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate). The tok3, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Packs its three 32-bit arguments a0, a1 and a2 into two doublewords, the token with a0 and then a1 with a2, and sends them with two doubleword stores. The operands are three 32-bit register arguments. The members are __glMgrim_Color3i, __glMgrim_Color3ui, __glMgrim_Normal3i, __glMgrim_RasterPos3i, __glMgrim_TexCoord3i, __glMgrim_Vertex3i, The first member is at 0xdbda178 in the 6.5.0 IP28 library and each member is 56 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 30 84 ff ff  30 c6 ff ff  30 a5 ff ff  00 04 64 38  00 06 34 38  01 85 68 25  3c 0c .. ..  35 8c .. ..  3c 02 00 07  00 0d 68 3c  ac 4c 40 80  01 a6 68 25  03 e0 00 08  fc 4d 40 80
field: tok6 = u16be@26
field: tok7 = u16be@30
shape: 14 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok6, the high half of the token constant (a lui or ori immediate). The tok7, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Masks its three arguments to 16 bits, stores the token as one word, then sends a doubleword that holds a0 and a1 as two halfwords followed by a2 in the high half of the second word. The operands are three 16-bit register arguments. The members are __glMgrim_Color3s, __glMgrim_Color3us, __glMgrim_Normal3s, __glMgrim_RasterPos3s, __glMgrim_TexCoord3s, __glMgrim_Vertex3s, The first member is at 0xdbda1dc in the 6.5.0 IP28 library and each member is 56 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 88 8c 00 00  98 8c 00 03  94 8e 00 04  00 0c 60 3c  00 0e 74 38  3c 0d .. ..  35 ad .. ..  01 8e 60 25  3c 02 00 07  ac 4d 40 80  03 e0 00 08  fc 4c 40 80
field: tok5 = u16be@22
field: tok6 = u16be@26
shape: 12 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok5, the high half of the token constant (a lui or ori immediate). The tok6, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Reads two halfwords with an unaligned word load and a third halfword from the array at a0, stores the token as a word and sends the three halfwords in one doubleword store. The operands are three 16-bit values behind a0. The members are __glMgrim_Color3sv, __glMgrim_Color3usv, __glMgrim_Normal3sv, __glMgrim_RasterPos3sv, __glMgrim_TexCoord3sv, __glMgrim_Vertex3sv, The first member is at 0xdbda214 in the 6.5.0 IP28 library and each member is 48 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 0e .. ..  35 ce .. ..  3c 02 00 07  68 8c 00 00  6c 8c 00 07  ac 4e 40 80  03 e0 00 08  fc 4c 40 80
field: tok0 = u16be@2
field: tok1 = u16be@6
shape: 8 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok0, the high half of the token constant (a lui or ori immediate). The tok1, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Stores the token as one word, then loads an unaligned doubleword from the array at a0 and sends it unchanged, so two 32-bit values go out. The operands are two 32-bit values behind a0. The members are __glMgrim_RasterPos2fv, __glMgrim_RasterPos2iv, __glMgrim_TexCoord2fv, __glMgrim_TexCoord2iv, __glMgrim_Vertex2fv, __glMgrim_Vertex2iv, The first member is at 0xdbdaa28 in the 6.5.0 IP28 library and each member is 32 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c .. ..  35 8c .. ..  ac 4c 40 80  f4 4c 40 80  f4 4d 40 80  03 e0 00 08  f4 4e 40 80
field: tok1 = u16be@6
field: tok2 = u16be@10
shape: 8 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok1, the high half of the token constant (a lui or ori immediate). The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Stores the token as one word, then sends its three double-precision arguments from f12, f13 and f14 with three coprocessor doubleword stores to the port. The operands are three doubles in f12 to f14. The members are __glMgrim_Color3d, __glMgrim_Normal3d, __glMgrim_RasterPos3d, __glMgrim_TexCoord3d, __glMgrim_Vertex3d, The first member is at 0xdbda0bc in the 6.5.0 IP28 library and each member is 32 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c .. ..  35 8c .. ..  d4 84 00 00  d4 85 00 08  d4 86 00 10  ac 4c 40 80  f4 44 40 80  f4 45 40 80  03 e0 00 08  f4 46 40 80
field: tok1 = u16be@6
field: tok2 = u16be@10
shape: 11 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok1, the high half of the token constant (a lui or ori immediate). The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads three doubles from the array at a0 (offsets 0, 8 and 16), stores the token as one word and sends the doubles with three coprocessor doubleword stores. The operands are three doubles behind a0. The members are __glMgrim_Color3dv, __glMgrim_Normal3dv, __glMgrim_RasterPos3dv, __glMgrim_TexCoord3dv, __glMgrim_Vertex3dv, The first member is at 0xdbda0dc in the 6.5.0 IP28 library and each member is 44 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 00 05 28 3c  00 07 38 3c  00 04 20 3c  00 06 30 3c  00 05 28 3e  00 07 38 3e  3c 02 00 07  3c 0c .. ..  35 8c .. ..  00 85 20 25  00 c7 30 25  ac 4c 40 80  fc 44 40 80  03 e0 00 08  fc 46 40 80
field: tok7 = u16be@30
field: tok8 = u16be@34
shape: 15 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok7, the high half of the token constant (a lui or ori immediate). The tok8, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Packs its four 32-bit arguments into two doublewords (a0 with a1, a2 with a3), stores the token as one word and sends the pair with two doubleword stores. The operands are four 32-bit register arguments. The members are __glMgrim_Color4i, __glMgrim_Color4ui, __glMgrim_RasterPos4i, __glMgrim_TexCoord4i, __glMgrim_Vertex4i, The first member is at 0xdbda4c0 in the 6.5.0 IP28 library and each member is 60 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 0e .. ..  35 ce .. ..  3c 02 00 07  68 8c 00 00  6c 8c 00 07  68 8d 00 08  6c 8d 00 0f  ac 4e 40 80  fc 4c 40 80  03 e0 00 08  fc 4d 40 80
field: tok0 = u16be@2
field: tok1 = u16be@6
shape: 11 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok0, the high half of the token constant (a lui or ori immediate). The tok1, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads two unaligned doublewords from a0 and a0+8, stores the token as one word and sends both unchanged, so four 32-bit values go out. The operands are four 32-bit values behind a0. The members are __glMgrim_Color4iv, __glMgrim_Color4uiv, __glMgrim_RasterPos4iv, __glMgrim_TexCoord4iv, __glMgrim_Vertex4iv, The first member is at 0xdbda4fc in the 6.5.0 IP28 library and each member is 44 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 30 84 ff ff  30 c6 ff ff  30 a5 ff ff  30 e7 ff ff  00 04 64 38  00 06 6c 38  3c 18 .. ..  37 18 .. ..  01 85 70 25  01 a7 78 25  00 0e 68 3c  3c 02 00 07  01 af 60 25  ac 58 40 80  03 e0 00 08  fc 4c 40 80
field: tok6 = u16be@26
field: tok7 = u16be@30
shape: 16 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok6, the high half of the token constant (a lui or ori immediate). The tok7, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Masks four arguments to 16 bits, joins them in pairs into two words, stores the token as one word and sends the pair as a single doubleword. The operands are four 16-bit register arguments. The members are __glMgrim_Color4s, __glMgrim_Color4us, __glMgrim_RasterPos4s, __glMgrim_TexCoord4s, __glMgrim_Vertex4s, The first member is at 0xdbda528 in the 6.5.0 IP28 library and each member is 64 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 0d .. ..  35 ad .. ..  3c 02 00 07  68 8c 00 00  6c 8c 00 07  ac 4d 40 80  03 e0 00 08  fc 4c 40 80
field: tok0 = u16be@2
field: tok1 = u16be@6
shape: 8 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok0, the high half of the token constant (a lui or ori immediate). The tok1, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads one unaligned doubleword from a0, stores the token as one word and sends the doubleword unchanged, so four halfwords go out. The operands are four 16-bit values behind a0. The members are __glMgrim_Color4sv, __glMgrim_Color4usv, __glMgrim_RasterPos4sv, __glMgrim_TexCoord4sv, __glMgrim_Vertex4sv, The first member is at 0xdbda568 in the 6.5.0 IP28 library and each member is 32 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c 12 00  35 8c .. ..  ac 4c 40 80  f4 4c 40 80  f4 4d 40 80  f4 4e 40 80  03 e0 00 08  f4 4f 40 80
field: tok2 = u16be@10
shape: 9 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Stores the token as one word, then sends its four double-precision arguments from f12 to f15 with four coprocessor doubleword stores. The operands are four doubles in f12 to f15. The members are __glMgrim_Color4d, __glMgrim_RasterPos4d, __glMgrim_TexCoord4d, __glMgrim_Vertex4d, The first member is at 0xdbda3f8 in the 6.5.0 IP28 library and each member is 36 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c 12 00  35 8c .. ..  d4 84 00 00  d4 85 00 08  d4 86 00 10  d4 87 00 18  ac 4c 40 80  f4 44 40 80  f4 45 40 80  f4 46 40 80  03 e0 00 08  f4 47 40 80
field: tok2 = u16be@10
shape: 13 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads four doubles from the array at a0 (offsets 0 to 24), stores the token as one word and sends them with four coprocessor doubleword stores. The operands are four doubles behind a0. The members are __glMgrim_Color4dv, __glMgrim_RasterPos4dv, __glMgrim_TexCoord4dv, __glMgrim_Vertex4dv, The first member is at 0xdbda41c in the 6.5.0 IP28 library and each member is 52 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 30 84 00 ff  30 a5 00 ff  30 c6 00 ff  00 04 66 38  00 05 6c 38  00 06 c2 38  01 8d 70 25  01 d8 78 25  3c 0c .. ..  35 8c .. ..  3c 02 00 07  00 0c 60 3c  01 ec 70 25  03 e0 00 08  fc 4e 40 80
field: tok8 = u16be@34
field: tok9 = u16be@38
shape: 15 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok8, the high half of the token constant (a lui or ori immediate). The tok9, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Masks three byte arguments, shifts them into bits 31 to 8 of a word, places the token above them and sends the pair as one doubleword; no separate token word is stored. The operands are three 8-bit register arguments. The members are __glMgrim_Color3b, __glMgrim_Color3ub, __glMgrim_Normal3b, The first member is at 0xdbda044 in the 6.5.0 IP28 library and each member is 60 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 90 8d 00 00  90 8e 00 01  00 0d 6e 38  90 8f 00 02  00 0e 74 38  01 ae c0 25  00 0f 7a 38  3c 0c .. ..  35 8c .. ..  03 0f c0 25  00 0c 60 3c  01 98 60 25  3c 02 00 07  03 e0 00 08  fc 4c 40 80
field: tok7 = u16be@30
field: tok8 = u16be@34
shape: 15 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok7, the high half of the token constant (a lui or ori immediate). The tok8, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads three bytes from the array at a0, shifts them into bits 31 to 8 of a word, places the token above them and sends the pair as one doubleword. The operands are three 8-bit values behind a0. The members are __glMgrim_Color3bv, __glMgrim_Color3ubv, __glMgrim_Normal3bv, The first member is at 0xdbda080 in the 6.5.0 IP28 library and each member is 60 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 9c 8c 00 00  3c 0d .. ..  35 ad .. ..  00 0d 68 3c  3c 02 00 07  01 8d 60 25  03 e0 00 08  fc 4c 40 80
field: tok1 = u16be@6
field: tok2 = u16be@10
shape: 8 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok1, the high half of the token constant (a lui or ori immediate). The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads one 32-bit value from a0, places the token above it and sends the pair as one doubleword; the token and the value share the single store. The operands are one 32-bit value behind a0. The members are __glMgrim_Indexiv, __glMgrim_TexCoord1fv, __glMgrim_TexCoord1iv, The first member is at 0xdbda758 in the 6.5.0 IP28 library and each member is 32 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c 52 00  35 8c .. ..  ac 4c 40 80  f4 4c 40 80  03 e0 00 08  f4 4d 40 80
field: tok2 = u16be@10
shape: 7 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Stores the token as one word, then sends the doubles in f12 and f13 with two coprocessor doubleword stores. The operands are two doubles in f12 and f13. The members are __glMgrim_RasterPos2d, __glMgrim_TexCoord2d, __glMgrim_Vertex2d, The first member is at 0xdbda9b8 in the 6.5.0 IP28 library and each member is 28 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 3c 02 00 07  3c 0c 52 00  35 8c .. ..  d4 84 00 00  d4 85 00 08  ac 4c 40 80  f4 44 40 80  03 e0 00 08  f4 45 40 80
field: tok2 = u16be@10
shape: 9 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads two doubles from a0 and a0+8, stores the token as one word and sends them with two coprocessor doubleword stores. The operands are two doubles behind a0. The members are __glMgrim_RasterPos2dv, __glMgrim_TexCoord2dv, __glMgrim_Vertex2dv, The first member is at 0xdbda9d4 in the 6.5.0 IP28 library and each member is 36 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 44 0d 60 00  44 0e 68 00  00 0d 68 3c  00 0e 70 3c  3c 0c 40 00  35 8c .. ..  00 0e 70 3e  3c 02 00 07  01 ae 68 25  ac 4c 40 80  03 e0 00 08  fc 4d 40 80
field: tok5 = u16be@22
shape: 12 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok5, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Moves the single-precision arguments f12 and f13 to integer registers, joins them into one doubleword, stores the token as a separate word and sends the doubleword. The operands are two floats in f12 and f13. The members are __glMgrim_RasterPos2f, __glMgrim_TexCoord2f, __glMgrim_Vertex2f, The first member is at 0xdbda9f8 in the 6.5.0 IP28 library and each member is 48 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 00 05 28 3c  3c 0c 58 00  35 8c .. ..  3c 02 00 07  00 05 28 3e  00 04 20 3c  ac 4c 40 80  00 85 20 25  03 e0 00 08  fc 44 40 80
field: tok2 = u16be@10
shape: 10 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok2, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Joins its two 32-bit arguments a0 and a1 into one doubleword, stores the token as a separate word and sends the doubleword. The operands are two 32-bit register arguments. The members are __glMgrim_RasterPos2i, __glMgrim_TexCoord2i, __glMgrim_Vertex2i, The first member is at 0xdbdaa48 in the 6.5.0 IP28 library and each member is 40 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 30 84 ff ff  30 a5 ff ff  3c 0e 59 00  35 ce .. ..  00 04 7c 38  01 e5 c0 25  3c 02 00 07  00 0e 68 3c  01 b8 60 25  03 e0 00 08  fc 4c 40 80
field: tok3 = u16be@14
shape: 11 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok3, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Masks its two arguments to 16 bits, joins them as two halfwords, places the token above them and sends the pair as one doubleword. The operands are two 16-bit register arguments. The members are __glMgrim_RasterPos2s, __glMgrim_TexCoord2s, __glMgrim_Vertex2s, The first member is at 0xdbdaa90 in the 6.5.0 IP28 library and each member is 44 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: __glMgrim_*
match: 88 8c 00 00  98 8c 00 03  3c 0d 59 00  35 ad .. ..  3c 02 00 07  00 0c 60 3c  00 0d 68 3c  00 0c 60 3e  01 8d 60 25  03 e0 00 08  fc 4c 40 80
field: tok3 = u16be@14
shape: 11 instructions that form the command port address 0x74080, build the token from a lui and an ori and send it with its operands.
varies: The tok3, the high half of the token constant (a lui or ori immediate).
role: Software expectation. Loads two halfwords with an unaligned word load from a0, places the token above them and sends the pair as one doubleword. The operands are two 16-bit values behind a0. The members are __glMgrim_RasterPos2sv, __glMgrim_TexCoord2sv, __glMgrim_Vertex2sv, The first member is at 0xdbdaabc in the 6.5.0 IP28 library and each member is 44 bytes long; each member's token halves are listed in generated/inventory/families.jsonl.
```
