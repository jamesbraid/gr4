# gr4 ioctl request statements

Each entry gives one ioctl request number from the graphics device driver, as the code sends it. The
senders are read from the rendered call sites of the named binary, in impactpc.so (the X driver) or
libGLcore.so (the GL library), with the addresses written as virtual addresses in that binary. The
meaning of a request is taken from the kernel-side command map where the repository has one (see the
software expectation entries), and otherwise is inferred from the sender's argument pattern and the calls around
the send. Where the sender does not settle a sub-fact, the entry marks it unknown.

## The generic graphics-device queries that find an IMPACT board

Separate from the `0x6d67xxxx` requests below: the kernel's generic graphics device (`/dev/graphics`) answers a small
numbered set of requests that any graphics board registers into. Software expectation from the installed `sys/gfx.h` header (request
numbers as plain integers, not encoded words): `GFX_GETNUM_BOARDS` is 101 and `GFX_GETBOARDINFO` is 102 (the others are attach 103,
detach 104, is-managed 105, initialize 106, start 107, download 108, blank screen 109, map all 110, label 111, re-attach 112 and
set-diagnostic-flag 113; board-private commands start at 10000). `GFX_GETBOARDINFO` takes `{board, buf, len}`: a board number
(contiguous from zero), a user buffer and its length, and on return the length is the size of the reply. The reply is the
board's information record, whose first member is the generic `gfx_info`: a 16-byte unique graphics **name**, a 16-byte
manager label, `xpmax` and `ypmax` (screen size in pixels) and `length` (size of the whole record for this board). An IMPACT
board's name comes from `GFX_NAME_MGRAS`, which the board's information gatherer copies in; its literal is not in any header
read, and the one exact-match lowercase `mgras` string in the 6.5.30 board object is **inferred** to be it. After the generic
header the IMPACT record carries, by the field names the gatherer fills: host-interface revision, board revision, geometry
engine count, product ID, TRAM counts (total and per raster engine), raster engine count, raster-back-end presence and
revision, monitor type, colour-map and RA revisions, video-board presence, pixel-processor, raster-engine and geometry-engine
revisions, the option-connector board's revision and presence, panel type, bitplane count, the monitor timing, and an
abnormal-exit flag. The client therefore recognises IMPACT by the name, then reads the product ID and counts from the record.
The record's layout offsets and the literal name were not extracted from a shipped file: **Unknown: the exact byte layout and
name literal, would be settled by disassembling the board's information gatherer in the 6.5.30 board object or capturing the
reply**.

- `0x6d670001`: **Inferred.** The reserved display mode and device ID request. `vc3Init` sends it at
  0x5e367374, 0x5e3673f0 and 0x5e3674c4 in impactpc.so, and `mgrasValidateReservedMode` sends it at
  0x5e4a47e8. Each of the three `vc3Init` sends is followed by a call to rrmSetReservedDID (0x5e367394,
  0x5e367410 and 0x5e3674e4), and `mgrasValidateReservedMode` returns the result of its own
  rrmSetReservedDID call (0x5e4a4808). The request is inferred to register the reserved mode with the
  driver, because the sends sit beside the reservation calls; the driver side is not read here.

- `0x6d670002`: **Inferred.** The cursor state and cursor image request. `mgrasDisplayCursor` in
  impactpc.so sends it at 0x5e3642d4 with a flags word taken from the per-screen structure at +68 and
  OR-ed with 0x4, and reports a failed call through ErrorF at 0x5e3642f8. `mgrasInstallCursor` in the same
  binary sends it at 0x5e3647b0 and, in the same routine, copies the image with memmove (0x5e3647e4) and
  loads it into SRAM through vc3LoadSRAM (0x5e364970). The request is inferred to carry the cursor state
  and, in the install path, the cursor image. The flags layout is unknown.

- `0x6d670003`: **Inferred.** The per-screen table request, used for gamma ramps and colormap records.
  `mgrasStrGamma8` in impactpc.so sends it at 0x5e3d99fc with a per-screen table entry, and
  `mgrasStrGamma16` sends it at 0x5e3d9d30 with the same argument shape. `mgrasInstall24Map` sends it at
  0x5e49a590 in the same routine that allocates its record with Xalloc (0x5e49a5d4), and `mgrasAttachXvc`
  sends it on the video-channel attach path. The request is inferred to carry table data to the driver,
  because each sender passes a per-screen table or record as its argument. The direction and the
  record layout are unknown.

- `0x6d670007`: **Inferred.** The acquire request for the diagnostic's hardware pipe. `hw_acquire_pipe` in
  `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` at 0x4091b0 sends it on the graphics device descriptor, and only when
  the `simTest` flag is set. Its failure path calls `hw_release_pipe`, `ge11_diag_end` and exit, and a
  successful return stores the handle to `hw_pipe`. The pairing with `hw_release_pipe` is the fact the
  entry rests on; what the driver does with the request is outside this entry.

- `0x6d670008`: **Inferred.** The release request that pairs with `0x6d670007`. `hw_release_pipe` in
  `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` at 0x409114 sends it on the graphics device descriptor unless the
  `simTest` flag is set. On a negative return it prints a message, calls `ge11_diag_end` and exits, and on
  success it stores to `hw_pipe`. The send is conditional on `simTest`, as the acquire request is.

- `0x6d670009`: **Software expectation.** The geometry-engine configuration request, named `MGRAS_GE11_CONFIG` in the loader's own error text. The loader gfxinit (its routine mgras_init at 0x10009b00 in the 6.5.0 build) sends it once per board after the host-interface and geometry-engine downloads, with twelve 32-bit words built from the host-interface listing and printed as config_args: context base, size and maximum, the get-data token (162), and eight register-shadow offsets. The words and their values are in [microcode-download.md](microcode-download.md#what-the-loader-tells-the-kernel-afterwards-software-expectation). What the kernel does with them is not read.

- `0x6d67000a`: **Inferred.** A request with no argument buffer. `mgrasKernInit` in impactpc.so sends it
  at 0x5e3d5bac with a null third argument, after the single-slot request 0x6d67000b at 0x5e3d5b2c and
  before the 0x4000-byte allocation at 0x5e3d5bec. `MakeCurrentRead` in libGLcore.so sends it at
  0xda70bd4 with the same null argument, on a path whose guard is unknown. Being sent once at screen init
  and again on the context-bind path is the fact the inferred reading rests on.

- `0x6d67000b`: **Software expectation.** The single-slot table request. Its first argument word is a flag set
  (bit 2 says a list is given, bit 3 a flush, bits 0 and 1 a release) and its second is the slot number.
  Per the dispatcher reading recorded in questions/README.md section 20, for the 6.5.13f and 6.5.30m
  builds named there, the kernel-side senders are `mgrasKernInit`, which installs slot 0 with flags 0xC
  and a 16 KiB region at screen start, and `mgrasCloseScreen`, which releases slot 0 with flags 3. The GL
  library senders `__glMgr_LockSingleDMAPool` and `__glMgr_UnlockSingleDMAPool` use the same request with
  a pool index as the slot, flags 0xD to lock and flags 3 to unlock. In impactpc.so, `mgrasCloseScreen`
  sends it at 0x5e3d5958 and `mgrasKernInit` at 0x5e3d5b2c, with a3 = 0xc and a4 = 0x4000 at the second.

- `0x6d67000c`: **Inferred.** A request with a stack record, sent once at screen init. `mgrasKernInit` in
  impactpc.so allocates a 0x9f8-byte block with memalign (0x5e3d5cf8), zeroes it with memset (0x5e3d5d18)
  and pins it with mpin (0x5e3d5d30), then sends the request at 0x5e3d5d50 with a stack buffer at sp-136.
  A failed call reports through ErrorF (0x5e3d5d8c). The block and the record layout are unknown, so the
  entry says only that the request is sent with the pinned block in place.

- `0x6d67000d`: **Software expectation.** The multi-slot table request, the counterpart of `0x6d67000b` named in the
  same dispatcher reading (questions/README.md section 20). The GL library senders are
  `__glMgr_LockMultiDMAPool`, which sends it at 0xdade3dc after an indirect call at 0xdade308, and
  `__glMgr_UnlockMultiDMAPool`, which sends the same request at 0xdade478 and then clears words at the
  selected slot's +0x7d08 and +0x7d04. The texture pool setup `mgrTM_InitDMAPool` sends it to ask the
  device for pool space. `mgrTM_FreeDMAPool` sends it again with a3 = 1 and a4 = 3, which is inferred as
  the release call from the argument pattern.

- `0x6d67000e`: **Software expectation.** The replace table request, named in the dispatcher reading of
  questions/README.md section 20 as the request that replaces a table's contents. Its texture-side
  sender is `mgrTM_LockSaveData` in libGLcore.so, which sends the four-word save descriptor at
  0xdabe368 on one of two paths. Which of the two paths is taken is unknown.

- `0x6d67000f`: **Software expectation.** The append table request, named in the dispatcher reading of
  questions/README.md section 20. Its texture-side sender is `mgrTM_AppendPages` in libGLcore.so at
  0xdabe1a4, which sends the page records it has built, and on another path sends `0x6d670029` instead.

- `0x6d670010`: **Inferred.** The texture base setting request. `Global_TM_Interface` in libGLcore.so at
  0xdab6974 sends it once, with a texture-memory descriptor read through the pointer at a1+20, after a
  float compare of one descriptor field against zero. `mgrTM_SetBasereg` in the same binary, at 0xdab6d80,
  sends it with a stack buffer built from the byte at a0+0x9200, the word at a0+0x91fc and the halfword at
  +0x52 of the texture state. Both routines share the request. Which field supplies the base value is
  unknown.

- `0x6d670011`: **Inferred.** The timing table request. `mgrasLoadTimingTable` in impactpc.so at 0x5e3d7ee4
  reads 19 scalar values and three arrays from the symbol database (SDBgetSymbolValueScalar at 0x5e3d7fb4
  to 0x5e3d8258, SDBgetSymbolValueArray at 0x5e3d80e8, 0x5e3d82bc and 0x5e3d832c), and then sends the
  request at 0x5e3d8360 with a stack record at sp-352. A negative return branches at 0x5e3d8368 to an
  ErrorF report at 0x5e3d89e4. The request is inferred to pass the timing parameters to the driver,
  because the parameters are read immediately before the send. The record layout is unknown.

- `0x6d670012`: **Inferred.** One of a pair of requests that alternate. `__glMgrAllocERAM` in libGLcore.so
  sends `0x6d670012` and `0x6d670013` alternately, eight of each in pairs, from 0xdae45d8 through 0xdae4b44,
  and `__glMgrim_RenderMode` at 0xda6e7e4 sends both as well. Failed calls go to perror and abort. Which
  request of the pair opens a transfer and which closes it is unknown; the facts show only the alternation.

- `0x6d670013`: **Inferred.** The other half of the request pair with `0x6d670012`. It is sent by the same
  two routines, in the same alternating pattern (`__glMgrAllocERAM` at 0xdae45d8 through 0xdae4b44), so
  the pairing is the fact this entry rests on. Its order within the pair is unknown.

- `0x6d670014`: **Software expectation.** The set-genlock request. The X server's error text names it `MGRAS_SET_GENLOCK`
  (`mgrasSetScrnGlock`); the kernel copies in eight bytes and calls `MgrasSetGenlock`, which sets or clears bits 5 and 6
  of VC3 register `0x1e` from the two words and then writes the board configuration word at `0x072408`. The first word is
  the sync-output side, the second the genlock-slave side, which the X server takes from a per-screen value that must be 0 or 1.
  See [video and sync hooks](../../devices/mgras/video-sync.md).

- `0x6d670015`: **Inferred.** The texture read-back start request. `mgrTM_DoTexRead` in libGLcore.so at
  0xdac0444 sends it to start the transfer. The same routine locks and unlocks a DMA pool around the
  transfer, saves and restores render state with __glMgrSaveRSS and __glMgrRestoreRSS, and waits with
  __glMgrWaitForDMARead. `mgrTM_SR_TexRead` sends the same request. The flags passed in a7 (0x4 and 0x8000)
  are unknown.

- `0x6d670016`: **Software expectation** as the kernel's video-texture transfer request, **inferred** as to the library's use.
  The kernel's switch copies in 0x28 bytes, calls `MgrasVidTextureXfer` and copies the record back. A zero word at +4 of the
  record calls the Digital Video driver's `srvVidTextureXfer` directly; a nonzero word first checks the window's fault state
  (`RRM_CheckValidFault`), takes a per-board semaphore and sleeps in one-tick timeouts while a board flag is zero, then calls it. `mgrTM_VidTexWait` in libGLcore.so sends it only
  when the cached video-texture bytes change, and `mgrTM_DoCopyTex` sends it on its copy path. See
  [video and sync hooks](../../devices/mgras/video-sync.md).

- `0x6d670017`: **Inferred.** A default-state request. `__glMgrasInitDefaultValues` in libGLcore.so at
  0xda719b8 stores the default state into the context at offsets 0x96c0 through 0x9890, sends selected
  fields with __glMgrasWrite, and sends this request in the same routine. The order of the send relative
  to the field writes is unknown; the send is inferred to be part of the default-state setup.

- `0x6d67001a`: **Inferred.** A request with the constant 1 as its third argument. `MakeCurrentRead` in
  libGLcore.so sends it at 0xda71198, after a printf call at 0xda71180, and reports a failed call through
  perror and abort at 0xda711ac and 0xda711b8. The constant is the only argument fact shown.

- `0x6d67001b`: **Software expectation** for the send site and the kernel path, **software expectation** for the
  request's role. `MGRAS_LOAD_VIDEO_FORMAT_COMBINATION`, which hands one video-format combination for the
  multi-channel option to the driver. The role rests on the sender's message, not on a statement from the
  kernel. The name is the failure message in impactpc.so: the routine whose frame opens at 0x5e3dc490 sends
  the request at 0x5e3dd350 (`ori 0x1b` in the delay slot) and, when the call returns a negative value,
  prints a message that starts `mgrasReadAndLoadICO:` and names the request (string at 0x5e4f38c8, loaded
  at 0x5e3dd388). The routine has no symbol of its own, and the inventory's "sender" at 0x5e3dc1c0 is an
  earlier routine of the same stripped stretch. In the
  6.5.0 base-set kernel, `MgrasPrivate` (mgras.o, 0x56a8) takes the request at 0x6098: it allocates a
  0xf728-byte block with `kern_malloc`, copies the caller's record in with `copyin_xlate` (0x63b8), runs
  `mgras_copyin_vc2_tables` on the tables at +0xf6e8 (0x67d4), checks the fault state with
  `RRM_CheckValidFault` (0x67e8), then takes a mutex and calls `mgras_mco_download` (0x683c). The kernel also
  carries `irix5_to_mgras_load_video_format_combination_args_xlate` (0x8e44).

- `0x6d67001c`: **Inferred.** The video-channel request, sent on the Xvc attach path. `mgrasAttachXvc` in
  impactpc.so at 0x5e3e0f44 sends it in the same routine that calls `mgrasLoadTimingTable` (0x5e3d7ee4)
  and `mgrasLoadAndInitICO` (0x5e3dfb90) and sends the `0x6d670003` request. `mgrasLdComb` at 0x5e3de8e8
  and the unnamed routine at 0x5e3d9530 send it too; the 8-bit and 16-bit gamma loaders call that unnamed
  routine at 0x5e3d9a3c and 0x5e3d9d70.

- `0x6d67001e`: **Software expectation.** The texture share request, named as such in the dispatcher reading of
  questions/README.md section 20. Its sender is `MakeCurrentRead` in libGLcore.so at 0xda70fc8, with a
  stack buffer at sp-168 as the third argument. The same routine sends `0x6d670027` at 0xda70f54.

- `0x6d67001f`: **Software expectation.** The release request for table entries, named as the release request in the
  dispatcher reading of questions/README.md section 20. Its texture-side senders are
  `mgrTM_UnlockSaveData`, which sends at 0xdabe494 a temporary array sized by the halfword at a1+36 and
  frees it afterward, and `mgrTM_UnlockPages`, which sends at 0xdabe608 a page list from a stack buffer at
  sp-8304 and calls perror and abort on failure.

- `0x6d670024`: **Inferred.** The first request of the texture DMA pool setup. `mgrTM_InitDMAPool` in
  libGLcore.so at 0xdabed1c sends it, then queries the page size with getpagesize, clears a 4096-byte block
  and sends `0x6d67000d` to ask the device for pool space. The request is inferred to open the pool setup
  because it is the first device request in that routine.

- `0x6d670027`: **Software expectation.** Registers one user-memory region with the driver, once per board.
  In the 6.5.0 base-set kernel `MgrasPrivate` (mgras.o, 0x56a8) copies in a 16-byte record at 0x5d00 and
  calls `MgrasSetTgvRgn` (mgras.o, 0x2e88) at 0x6680. That routine returns 14 when the board's private
  data already holds a region (the word at +0x450 is nonzero, tested at 0x2e94). Otherwise it checks the
  range with `useracc` and flags 0x111 (0x2ec0), keeps the user address at +0x440, maps it into kernel
  space with `maputokv` (0x2ef8), stores the result at +0x448 and +0x450 and the length at +0x458. The
  sender is `MakeCurrentRead` in libGLcore.so (6.5.0 IP28 build, 0xda70048), which calls it at 0xda70f54
  the first time a context is made current, with a record of two words: a pointer read from the per-board
  data (0xda70f44) and the length 4 (0xda70f48). What the kernel keeps in the four bytes is not read.

- `0x6d670029`: **Inferred.** The page-data request on both the restore path and the append path.
  `RestoreData` in libGLcore.so at 0xdabda38 sends it on one path with the caller's own a2 and a3, and
  aborts on failure. `mgrTM_AppendPages` in the same binary sends it on another path. Because both senders
  hand page data to the device, the request is inferred to load page records. The record format is unknown.
