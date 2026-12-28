# RE4 pixel zoom registers and line endpoint flags

Also searched as: `0x154`, `0x155`, `XFRINITFACTOR`, `XFRFACTOR`, pixel zoom, `glPixelZoom`,
`__glMgrInitHostToRSS`, `__glMgrim_PixelZoom`, `0x159` bits 19 and 20, line endpoint flags, instruction register
flags, antialiased line end handling.

What the OpenGL client writes to the two zoom registers and the two zoom bits of the transfer mode, what the
diagnostic does for antialiased line ends, and what RE4's own use of each is. The register inventory is
[registers.md](registers.md); the transfer-mode register is on [transfer-mode.md](transfer-mode.md).

## Pixel transfer zoom registers

The questions were the encoding of the two zoom registers (0x154, 0x155) and what mode bits 19 and 20 of 0x159 mean. Narrowed: the client's side is settled (below); what RE4 does with each word is not.

**Client arithmetic, established** (6.5.30 IP27GR532 `libGLcore.so`, `__glMgrInitHostToRSS` 0xd9641b0 and the state setter `__glMgrim_PixelZoom` 0xd96cc10, both read in full; the 6.5.0 IP28GR432 build has the same constants and shifts, not re-read in full). The setter keeps, in a state structure of the context, a replication count n at +0x1a0, a factor at +0x1a4 and a mode code in bits 29:28 of the word at +0x1ac: code 1 for a whole-number |x zoom| (n = 1, factor trunc(256 |z|), 0x100 at zoom 1), code 2 for a non-whole |z| above 1 (n one of 2, 3, 4, 6, 12, 24 chosen by the size of |z|, factor trunc(256 n / |z|)) and code 3 for |z| below 1 (n = 1, factor trunc(256 / |z|)). `__glMgrInitHostToRSS` reads them back and sets mode bit 19 of 0x159 only for code 1 with |z| above 1, and mode bit 20 for every other case except |z| = 1 (below 1, and code 2). Its four outcomes:

| Case | 0x155 | 0x154 | 0x159 bit 19 / 20 |
|---|---|---|---|
| transfer kind 5, 6, 7 (span read, span return) | 0x100 | 0x100 | 0 / 0 |
| whole-number \|z\| above 1 | the factor, trunc(256 \|z\|) | the same word | 1 / 0 |
| \|z\| below 1, or non-whole above 1 | step = trunc(256 w n / D) | ((trunc(256 w n / step) - D) << 8) + step | 0 / 1 |
| \|z\| = 1 | not written | not written | 0 / 0 |

w is the source width and D the destination extent the routine computes from the raster position and the zoom (trunc of the position plus the zoomed far edge, minus trunc of the position plus the near edge), so for an aligned draw D = w |z| and step = trunc(256 n / |z|). Two edges the table leaves out, read at 0xd964994-0xd9649e8 and 0xd964a88. A zero extent D computes nothing: the step and start words come from the stale stack words (as at zoom 1) and go to the closing test. After the step and the start are computed, that test adjusts the start word: with E = start + D x step - 256 w n, the start becomes start - (E - step) when E - step is 1 or more, start - E + 1 when E is 0 or less, and stays when E is between. The traced draws have E between 1 and step, so none reaches an adjustment. An emulator run of the 6.5.30 client (16-pixel rows, zooms 0.5, 1.5, 2, 3.25) shows 0x200, 0x155, 0x200 and 0x13b in both words with bit 20, 20, 19, 20; those are the formulas' values (341 = 256 x 2 / 1.5, 315 = 256 x 4 / 3.25) and corroborate the code, but an emulator run is not board behaviour. The 0x159 words 0xd00080 and 0xc80080 that run shows appear in no binary because the routine ORs bits 19 and 20 into a word it keeps in the context; the zoom values do not appear as literals for the same reason.

Three points the code settles. (1) Bit 20 is not only "zoom below 1": the client also sets it for non-whole zooms above 1, where the factor is a source step over the replicated source (n copies of each pixel, step = n / |z| in source pixels). That the geometry engine does the replication is inferred. (2) 0x100 is not the "no zoom" pair of a pixel draw. Only the kind 5, 6, 7 shortcut writes it. A draw at x zoom 1 never stores either frame word before the register writes (no store to either stack slot on that path), so 0x155 and 0x154 carry stale stack words with neither mode bit set: a traced 0x1000f424 with 0 at zoom 1 is that, not an encoding, and so are the pairs 0x101423AC / 0 and 0x3BFC00 / 0x1010090 recorded from 6.5.22 runs (inferred: all three have the look of data addresses in the client's image). The withdrawal of those pairs as register values stands, now with its cause. (3) The decompiled formula in the previous version of this entry (source width over destination width) was right in form but missed the replication count n, which multiplies the source width.

Grades, after a disassembly check of the same routine in the 6.5.0 library: established that the routine writes register 0x155 from one frame word and register 0x154 from another, and that a path stores 0x100 into both words (the no-zoom pair). Established by a read of the 6.5.30 build of the same routine (routine facts, not a decompilation): the 0x100 pair is stored into both frame words when the word at offset 140 of the second argument equals 5, 6 or 7 (three compares at the routine's start, all reaching the same store); every other value goes on to compute the factors, where the same two words take a value from the object at offset 420 or the floating-point formulas. Established for that build. What 5, 6 and 7 stand for, read in the held `libGLcore.so` (`usr/gfx/arch/IP28GR432/libGLcore.so`, sha256 `eca0027567a5ae88...5c2e`; the 6.5.13f and 6.5.30m builds are not held, so their writers are unread). Addresses are in that build. `__glMgrInitHostToRSS` (0xda81b7c) loads the word at offset 0x8c of its second argument at 0xda81bbc and compares it with 5, 6 and 7 (0xda81bc8, 0xda81bd4, 0xda81bdc), the same shortcut the 6.5.30 build has (established for this build). The word is not a pixel-format class. It is a transfer-kind selector that `__glMgrMakePixelDesc` (0xdaf600c) stores from its own second argument (0xdaf619c), and the only other store to that offset in the library's text is `__glMgrSlowCopyPixels` storing 2 (0xda85fbc). The constants its callers pass (resolved by `retools/tools/hostfacts.py`, one per call site):

| Value | Callers | Reading (inferred from the exported routine names) |
|---|---|---|
| 0 | `__glMgrFastDrawPixels` (0xda87748), `__glMgrim_DrawPixels` (0xda87ef4) | draw |
| 1 | `__glMgrim_CopyPixels` (0xda88878) | copy |
| 2 | `__glMgrim_ReadPixels` (0xda87458), `__glMgrFastReadPixels` (0xda8ba10), `__glMgrSlowCopyPixels` (0xda862cc and the direct store) | read |
| 3, 4 | `mgrTM_DoTexLoad` (eight sites, 0xdabf728 to 0xdac041c; 4 at 0xdabf728, 0xdabfdac, 0xdabff8c and 0xdac01d0, 3 or 4 at the other four) | texture load |
| 5 | none | no caller passes it |
| 6 | `__glMgrReturnSpan` (0xda90e58) | span return |
| 7 | `__glMgrReadSpan` (0xda907f4) | span read |
| 8, 9 | `mgrTM_DoCopyTex` (0xdac185c, 0xdac1d24, 0xdac1d70) | copy to texture |

`__glMgrSlowCopyPixels`'s first call (0xda86100) passes the record's own existing word back (the load at 0xda85dc4), so it adds no value. `__glMgrMakePixelDesc` branches straight past part of its work for 3, 4, 8 and 9 (0xdaf6060 to 0xdaf607c). So the no-zoom shortcut covers the two span kinds, 6 and 7, and the value 5 that no site in this build passes; draw, copy, read and the texture kinds go on to the zoom computation. Grades: established for the writers and the constants of this build; the kind names are inferred from the exported routine names; unknown whether another build passes 5.

### The client routines

Read from the IP28GR432 `libGLcore.so` (SHA-256 prefix `eca0027567a5ae88`). Context offsets are that build's.

- `glPixelZoom` (12 bytes) is a stub: it loads the handler at offset 4600 of the thread's dispatch table and jumps to it. The Impact handler starts at 0xda8ac48 (**established**).
- `__glMgrim_PixelZoom` raises error 1282 (invalid operation, the call at 0xda8b028) inside `glBegin` and ignores a non-finite factor. Otherwise it stores the replication count at context offset 32088, the 8.8 factor at 32092, the mode code in bits 29:28 of offset 32100 and both zoom floats at 720 and 724, then sets bit `0x40000` of offset 32096 (**established**).
- `__glMgrInitHostToRSS` turns a pixel descriptor into the raster writes, including the two zoom registers and bits 19 and 20 of `0x159` as tabled above, from the factor and mode code the zoom handler stored at 0xda8ac48 onwards (**established**).
- `__glMgrim_ReadPixels` handles `glReadPixels`: it builds a kind 2 descriptor at context offset 31676 (the call at 0xda87458), raises any error that returns, and otherwise sends `0x9600`, runs the read and sends `0x9700` (**established**).
- `__glMgrFastDrawPixels` truncates the raster position at offsets 344 and 348 to integers and builds a kind 0 descriptor for it in a 1680-byte stack buffer (the call at 0xda87748). It sends no pixels itself (**established**).
- `__glMgrFastReadPixels` is the same wrapper for a read: a kind 2 descriptor built from the caller's rectangle (the call at 0xda8ba10), with no transfer of its own (**established**).
- `__glMgrReadSpan` reads one span for the client's software paths: it swaps in a default pixel-store state of 9 words, runs a kind 7 read (the call at 0xda907f4) as `GL_RGBA` unsigned integers (5125), restores the state and scales each component into a float (**established**).
- `__glMgrReturnSpan` writes a span back: it clamps and packs the colours, saves the pixel-store state, replication count and mode word, forces count 1 and mode word `0x100e8f03` (code 1), draws through a kind 6 descriptor (the call at 0xda90e58) and restores them (**established**).

### The 6.5.30 client's mode codes

**Established** as the client's arithmetic, from a second reading of `__glMgrim_PixelZoom` (`0xd96cc10`). It always
scales by 256.0, so the factor is 8.8 fixed point (256 equals one). The mode code is bits 29:28 of a client word
whose destination is not traced.

| x zoom z | Factor | Mode code |
|---|---|---|
| \|z\| = 1 | 0x100 | 1 (with bit 12) |
| \|z\| below 1 | trunc(256 / \|z\|), the source step per destination pixel | 3 |
| \|z\| above 1, an integer | trunc(256 \|z\|) | 1 |
| \|z\| above 1, not an integer | the geometry engine first replicates each pixel n times (n one of 2, 3, 4, 6, 12, 24 by the size of z); factor trunc(256 n / \|z\|) | 2 |

The client sizes the destination as `(width * factor + 0xff) >> 8` on one path. How RE4 uses the factor under each
mode is **inferred**. The earlier gr4 workspace's sampling rule (see [raster-state.md](raster-state.md#sources-and-grades)), source pixel floor((2j + 1) f / 512) for destination column j, is
**unverified**. Its traced 6.5.22 values (`0x101423ac`, `0x3bfc00`) fit no row and exceed the 17 bits the diagnostic
tests (the diagnostic's register test accepts 17 bits in each); they are stale words, as above. A traced pair of
`0x155` and `0x154` at zooms 0.5, 2, 1.5 and 3.25 on 6.5.30, compared with this table, would settle the formula.

## Line endpoint flags

**Bit 5 of the instruction register is the first-endpoint flag and bit 6 the last** (**established** as the
diagnostic's packing: IRIX 6.5.30 IP30 `ide.CPUBOARD-IP30`, SHA-256 prefix `19d7a194cb417330`, the instruction write
routine at 0xa80000002082e300 packs its four arguments into bits 3:0, 4, 5 and 6; the argument order, opcode, set-up,
first, last, is that of the same routine in IRIX 6.5.7 source). The 6.5.7 line test sets both flags to 1
exactly when line smoothing is enabled, for the sub-pixel GL line opcode (IRIX 6.5.7 diagnostic source). **Inferred:** the flags
mark the ends of an antialiased line for special end handling. **Unknown:** what the board does differently at a
flagged end; a smoothed line drawn with each flag set alone, comparing end-pixel coverage, would settle it.
