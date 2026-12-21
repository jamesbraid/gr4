# MGRAS two-engine boards

How the two-raster-engine boards (SSI and MXI) split the screen between their
engines, how software picks one pixel processor or one engine, and how the two
geometry engines are loaded and checked. The register addresses and fields are
in [devices/mgras/registers.toml](registers.toml); this page holds the reasoning and the
open questions.

## Sources and grades

- The OCTANE Graphics Architecture technical report, stored unmodified as
  [octane-technical-report.pdf](../../references/documents/octane-technical-report.pdf) (SHA-256
  `248e73ee94f53c7e49e548503180b4f361d3ed19c4183cfcaa42edddc812aff0`). Cited by
  its section number and printed page.
- The IRIX 6.5.30 IP27 kernel graphics archive `mgras.a` (SHA-256
  `c3b1faac9a98280b117cd9f054c4c737d1f9844d697b8ed17bfd7e70b8e7134f`, checked
  against the copy in the 6.5.30 tree), its initialisation, retrace and
  colour-control members, read as disassembly.
- Members of that archive, hashed as extracted (checked for this page): `mgras.o`
  `6a65e70d3cdcb9822b1cf5a840431b5d971e39957a350ab52b87cf620ffb6620`, `mgras_init.o`
  `4444ffdb6ee5e4be82291fdbb09a9d4b51953a5ebd95695f8bd0fa9ccab68b2c`, `mgras_retrace.o`
  `f3801fad6c194e5135caf05b101b4248c9ed19d3a39d795545fabbc0c7bbfb22`, `mgras_tport.o`
  `49284014503219f6d346dcdf46c5be9a4bb888d388aed4abdf689eb5a492af49`, `mgras_ccv.o`
  `9517757c2e8b44595ba0c4436582e6e90d0b000423e8418ca8c26211429c6c81`, `mgras_tex.o`
  `d56da5287699e64c69ac527e2ffe60ade2a635119e25eb7fa3ade219166327e9`, `mgras_tex_io.o`
  `5cd14335ff5191f498f48cc08f550bdb2b7f457dfa3d9993dac333fbf19a29bd` and `mgras_texsr.o`
  `27cbc97456201f25f7f941969f46f116a9418d12df3236fafb669a54ee205883`.
- The `IP27GR532` client library `libGLcore.so` (SHA-256
  `626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`).
- The public register names `PP1SELECT`, `XMAP_INDEX`, `XMAP_CONFIG` and `XMAP_RE_RAC` come from OpenBSD `impact(4)`
  (`impactreg.h`, below) and from GXemul's IMPACTSR header.
- The graphics module of the IRIX 6.5.30 X server, `impactsr.so` (SHA-256
  `726dc1e25b711df84ff67ee9139dc4269551ec41bfe5191e34e2626882602d29`), read as
  disassembly, for which registers it writes. Not in this checkout, so the
  statements that rest on it were not re-read.
- The Octane IDE graphics diagnostic, `ide.IP30` 6.5.30 (SHA-256
  `19d7a194cb417330475df9a187379404d413c72433cfc97fc9e238f0fe170d69`), read as
  disassembly (in the 6.5.30 install media as `ide.CPUBOARD-IP30`; it has no
  symbols). Statements marked "re-read" were checked against that file; the other
  diagnostic statements below were not.
- Register names from the public OpenBSD `impact(4)` driver, checked against
  `sys/arch/sgi/dev/impactreg.h` at revision `2df91d80c104` of
  `the-machine-hall/openbsd-sgi` (see [the 2D transactions page](../re4/2d-transactions.md)).

Grades used here:

- **Established**: the report states it.
- **Software expectation**: a shipped binary's code writes or reads the value. That is
  a fact about what the software does, not a measurement of the silicon.
- **Inferred**: what the hardware does with a value, and what the diagnostic
  expects of the hardware. A diagnostic's checks are a software expectation.
- **Unknown**: nothing held settles it. The last section says what would.
- **Software expectation** and **observed** are used as the repository's other pages use them: what shipped software
  writes, reads or checks, and what a model run of that software did. Neither is a read of a board.

## Counts

SSI and MXI carry two geometry engines (GE11), two raster engines (RE4), four
pixel processors (PP1) and 24 MB of pixel memory. The SI board, with one of
each engine, has two pixel processors. Table 4.1 of the report. **Established.**

Table 4.2 of the report (printed p. 4-21 [PDF 88]) gives the 36-bit buffers a visual can use at each screen resolution:
High OCTANE 3, 2, 1 and 1 and Maximum OCTANE 6, 4, 2 and 2 at 1024 by 768, 1280 by 1024, 1600 by 1200 and 1920 by 1035
HDTV, each with one 9-bit buffer. Reading High OCTANE as the one-engine boards and Maximum OCTANE as the two-engine boards
is **inferred**; it matches the 12 MB and 24 MB of pixel memory Table 4.1 gives them. **Established** for the table.

## Which engine draws which rows

- The report says that on SSI one raster engine processes even horizontal
  lines and the other odd ones. On SI one engine does both. Section 4.3,
  Figure 4.7 text, p. 4-12. **Established** as the report's statement.
- The report also says the second raster engine handles alternate spans of the
  frame buffer, and that each engine walks its spans in the negative Y
  direction. Section 4.2.3, pp. 4-7 and 4-8. **Established** as the report's
  statement.
- The IDE diagnostic places each pixel with these rules, where `n` is the
  raster engine count and `r` is the row divided by `n`. It draws through the
  normal pixel path and then reads back the word the rules name, so a board
  that split pixels another way would fail its own tests. **Inferred**: a
  diagnostic's expectation, not a measurement.
  - Raster engine: row modulo `n`, so engine 0 takes row 0.
  - Span: one full row of the diagnostic's framebuffer, 1344 by 1024 by default
    (the globals at `0x20931c08` and `0x20931c04` hold `0x540` and `0x400`). The
    tiles across are 192 pixels wide and number 7 for width 1344, 11 for width
    2112 and `ceil(width / 192)` for any other width (re-read at `0x20831314` to
    `0x20831344`).
  - Pixel processor within the engine: the low bit of `x`.
  - RDRAM device within the pixel processor: `((x >> 2) mod 3 + r mod 3) mod 3`.
  - RDRAM word: the pixel processor number in the top bits, then the device
    plus 4, then the tile, then `r mod 16`, then the column, where the column is
    `2 * ((x mod 192) / 12) + ((x >> 1) & 1)`. The diagnostic also reads the
    word after each pixel's address. What one address unit holds is unknown.
  - The routine that applies these rules is at `0x208312a8` (re-read). It prints
    `X: %d, Y: %d ==> RSS-%d, PP-%d, RD-%d (RDRAM Addr: 0x%x)`, where the RSS is the
    raster engine (`RA BOARD` for 0, `RB BOARD` for 1). Its fourth argument is an
    operation code. **0** prints that line and calls a failure recorder (the
    routine at `0x2081e988`, called from `0x20831534`); it reads nothing. **1** writes the address to `0x02c570`
    (`RDRAM_ADDR_PORT_ADDR`) and reads `0x02c574` (`RDRAM_DATA_PORT_ADDR`), compares the
    word with one expected-value argument, then writes the address plus 2, reads
    the port again and compares that with the other. **2** does both
    reads and prints them (`Read:`) but compares nothing. The callers are `0x2082a144`, `0x2082a1ec`,
    `0x208311c8` and `0x2085a098` (0), `0x208321b0` (1) and `0x208327e0` (2). Only
    op 1 compares; the callers of ops 1 and 2 then pass the words to a routine at
    `0x20830f78` that prints them as fields (not decoded here). The second
    access sets bit 1 of an address whose formula leaves bits 1:0 clear, so the
    address is not a plain byte address of 32-bit words; what bit 1 selects is
    unknown.

## Selecting a pixel processor

The register at `PP1_SELECT_ADDR` (`0x071c08`) picks which pixel processor the XMAP registers
reach. The public driver calls it PP1SELECT. XMAP registers are reached through
the index byte at `XMAP_INDEX_ADDR` and the data registers it selects.

| Value | Meaning | Grade |
| --- | --- | --- |
| 0, 2, 4, 6 | One pixel processor. Bit 2 is the raster engine number, bit 1 the pixel processor within it: 0 is engine 0's first, 2 engine 0's second, 4 engine 1's first, 6 engine 1's second. | Software expectation as the encoding the kernel and the diagnostic compute. How the selected chip responds is inferred. |
| 1 | Every pixel processor. | Software expectation that the kernel writes 1 before writes every pixel processor must take, and leaves 1 when it finishes. That the hardware then broadcasts is inferred. |
| Bits 7:3 | Not seen in use. | Unknown. The kernel, the diagnostic and the OpenBSD driver never set them. |

- The X server's register list never writes this register (software expectation as
  what the software does). Its XMAP writes therefore reach whatever the
  kernel left selected, which is 1 after every kernel path: a software
  expectation, since no source shows how the board routes them.
- Per pixel processor, as software sees it: the XMAP index byte and every
  register it reaches. The kernel reads the last of those back under each
  single-chip selection and waits until that chip's bits 3:0 equal its bits 11:8
  (the full condition, a signature of 1, is in the bullet after the `PP1_CONFIG` writers below).
  **Inferred** as a software expectation.
- Shared, as software sees it: the host interface registers, the command FIFO,
  the video controller, the colour maps, the DACs and the display control bus
  are one register set each. How many physical chips sit behind each is unknown.
- In the XMAP register reached with index 0, bits 21:20 carry the raster engine
  count less one. The kernel writes this to every pixel processor when it
  initialises the board. That the pixel processor uses the field to learn it
  shares the screen is inferred. See `PP1_CONFIG` in defs.
- **Software expectation**, from the 6.5.30 IP27 `mgras_init.o` and `mgras_retrace.o`: with
  XMAP index 0 selected at `0x071c88`, the kernel stores
  `((count - 1) & 3) << 20 | 0x0008073f` to `0x071d00`, where `count` is board
  byte `+0x2c`. That is `0x0018073f` for two engines. The writers are
  `MgrasSyncREPP` (twice), `mgrasConfigureXMAP`, `MgrasSetXMAPTiming`, the end of
  `MgrasInitXMAP`, `mgras_update_pp1ccv` and `MgrasCcvUpdate`. `MgrasInitXMAP`
  first stores `0x0048073f | (count - 1) << 20` (`0x0058073f` for two engines) and
  finishes with the `0x0008073f` form, so bit 22 is set only inside that routine.
  What bit 22 does is unknown.
- The same per-pixel-processor pass ends by reading the XMAP raster-link register at `0x071f80` and requires a signature
  of 1, formed from bits 3:0 and 11:8 (bits 19:16 if those differ); it retries with a shifted link timing until it gets it
  ([PROM hand-off](prom-handoff.md#what-the-code-does-in-order)). Software expectation for the 6.5.7 PROM library source. A model's link register
  must therefore read with those nibbles equal to 1, and the PROM's version of the loop has no bound. What a board returns is unknown.

## Scanout and window select bits

What the kernel and the X server do, as software:

- The kernel's display-mode routine takes a window ID below 40 and a mode word.
  IDs 0 to 31 write the word, with bit 30 cleared, to the main mode file at
  `WINDOW_MODE_MAIN_ADDR`. IDs 32 to 39 write to the overlay file at
  `WINDOW_MODE_OVERLAY_ADDR` (board offsets `0x071e00` and `0x071e80`). Both use the index byte `(ID & 0x1f) << 2`.
  **Software expectation.**
- Bit 30 is not stored in the mode file. It sets or clears the window's bit in a
  software mask, and the swap task writes that mask to `WINDOW_SELECT_ADDR`
  after a retrace wait. Overlay IDs use index 4. **Software expectation.**
- A buffer swap in the X server sets or clears bit 30 and sends the word. The
  GL client never swaps; it names colour buffers only. **Software expectation.**
- Neither the kernel's display-mode path nor the X server's swap path names a
  pixel bank or a colour slot. **Software expectation.**

What a select bit shows is **unknown** for every visual. The report's visual
tables give the buffer counts, and [visual-buffers.md](visual-buffers.md)
covers them. Settling the slot mapping needs a real board, with a known pattern
written to each slot and the displayed image read back.

## Raster engine select and RDRAM access

Software reaches one raster engine through the raster register at
`RSS_RE_SELECT_REG` (0x112). The diagnostic writes it through the programmed I/O
window at `RSS_RE_SELECT_PIO_ADDR`, and does not use the pixel processor select
or an address bit to choose an engine.

- The diagnostic selects engine `k` by writing `k`, then reads the RDRAM through
  `RDRAM_ADDR_PORT_ADDR` (address), `RDRAM_DATA_PORT_ADDR` (data) and
  `RDRAM_BUFFER_PORT_ADDR` (buffer pointer). The pixel processor is address bit
  28. **Inferred** from the diagnostic.
- The addresses behind those names, as board offsets: select `+0x02c448`, RDRAM address `+0x02c570`, RDRAM data `+0x02c574`,
  buffer pointer `+0x02c5b4` and RE4 status `+0x02c578`. The buffer pointer's role is only **inferred** from the diagnostic's use
  ([registers.toml](registers.toml)); the other roles are as stated above.
- After selecting engine `k` it requires the status word `RE4_STATUS` to show
  `k` in bits 3:2 and the engine count less one in bits 1:0. **Inferred.** The
  check is at `0x2082a960` to `0x2082aa38` (re-read): it writes `k` to the select
  register, reads `0x02c578` with mask `0xfff`, and fails with `RE4 ID is wrong`
  if bits 3:2 differ from `k`, with `RE4's version is wrong` if bits 7:4 are
  neither 0 nor 2, and with `The RE4 count is wrong` if bits 1:0 plus one differ
  from the engine count the diagnostic holds (the global at `0x209f2e64`). The
  diagnostic also writes 4 to the select register on several paths. Bit 2 is
  inferred to select every engine: the library's raster-state init writes the register's
  destination-engine field as "all engines" (its constant is not numbered in the held source),
  and the kernel's value after its per-engine loops is 4. A read-back on a board would settle it.
- At initialisation the kernel selects engine 0 and then engine 1 through the
  select register, in two loops over the engine count. Under each it reads the
  RDRAM data port and tests bit 0 and bits 31:16. It leaves 4 selected afterwards.
  **Software expectation** as the kernel's code. What each engine returns is unknown.
- The client and the X server never select an engine. Their pixel read-back
  comes back as one image, assembled from both engines' rows. How the board
  assembles it is unknown. Row interleaving is the natural reading.
  **Inferred.**

## Texture memory on two-engine boards

This section is about MXI and the other two-engine boards with texture. The
texture words themselves are in [GL command stream](../../software/opengl/gl-commands.md#texture-transfers).
Sources: the Octane report, sections 4.2.4 and 4.2.5 (PDF page 76) and Table 4.1;
the IRIX 6.5.30 IP27 kernel members `mgras_tex.o`, `mgras_tex_io.o`,
`mgras_texsr.o` and `mgras_init.o` from `mgras.a`, read as disassembly; the client
`libGLcore.so` for `IP27GR532`; and the Octane IDE diagnostic `ide.IP30` 6.5.30.
Kernel offsets are member file offsets. Client and diagnostic addresses are
virtual addresses.

- **Established** (report). Each texture engine (TE1) has one TRAM ASIC with 4 MB
  of texture memory, and Table 4.1 gives MXI 8 MB. Section 4.2.5 says a textured
  SSI needs one texture daughterboard for each raster engine. That sentence is
  about the SSI option. Taking it to MXI is **inferred** from Table 4.1.
- **Software expectation** (negative, from the routines named). The kernel's texture base
  write, the client's texture download and the kernel's texture save and restore
  never read the raster engine count and never write `RSS_RE_SELECT_REG` (0x112).
  A texture load therefore carries no engine number. **Inferred** from that: one
  command stream fills both TRAM copies, and a base write applies to both.
  Re-read for the save path: `mgrasReadDMAPageSetup` steps one 16 KiB page at a time and every transfer-setup store goes
  through the one board window at `0x120400`; no store names a path or engine. The block count is a record byte times 256 on
  one path and times 64 on another, not a fixed 256. The software register ids the save and restore pass to `__glMgrasSet`
  (273, 339, 342, 344, 385, 387, 395, 396, 400, 401 and 416 to 428) were not decoded, so a path selector behind one of them is not excluded.
- **Inferred**: each path holds the whole texture. The reasons are that a textured
  primitive samples any texel on every row while each engine draws only its own
  rows; that the kernel's save and restore work on one set of blocks and name no
  path; that the client never addresses a path; and that Table 4.1's 8 MB does not
  say texture capacity doubles. The kernel never reads the second per-path TRAM
  count it stores (**software expectation** negative, from all sixteen `mgras.a` members).
  That count is software's record, not a board register, so it is not a
  hardware fact here.
- **Inferred**: software sees 4 MiB of texture per context set, not 8, because
  the two paths hold copies. The kernel sizes the texture store as 256 blocks of
  16 KiB for four TRAMs (**software expectation** arithmetic). That matches the 16 KB page
  for four TRAMs in [tram-corruption-analysis.md](../../software/opengl/tram-corruption-analysis.md),
  which is itself inferred.
- **Software expectation**: the kernel saves and restores texture one 16 KiB block per call,
  64 words by 64 rows, through host DMA slot 2. Neither routine names an engine.
- **Software expectation**: the client reads texture back in passes of at most a row limit
  from a four-word table indexed by the engine count. The table gives 0x2000 rows
  for one engine and 0x1000 for two. Each pass reads the smaller of the remaining
  rows and the limit. Why two engines halve the pass is **unknown**. Candidates
  are a read-back that assembles rows from both paths and a per-pass size bound.
- **Software expectation**: the client restores texture by a geometry-engine DMA set-up
  (`TOKEN_CLIENT_GE_DMA_SETUP`), four payload words, and a page-list. The DMA kick
  byte is `0xa3`. That kick is slot 1 and a write to the geometry engine is
  **inferred** from the byte.
- **Software expectation** (client code): with pixel texture active, `__glMgrim_DrawPixels`
  loops the pass number from 0 to the engine count less one. Each pass is stored
  in the pixel descriptor's pass word, at `+0x194` of the descriptor, which sits
  at context `+0x7bb4`. Pass `k` sends source rows `k`, `k + n`, and so on, where
  `n` is the engine count. Without pixel texture the loop runs once. The client
  takes the pixel-texture path only with pixel texgen enabled and a bound texture
  whose class byte is 4 or 6. That those are the 3-D and 4-D classes is
  **inferred**.
- **Inferred** (client code, not a board measurement): with pixel texture on, the
  client crops the input in Y from the second query answer, whose halves are signed.
  For positive unit zoom, a negative adjustment is `min(low - exclusive image end + 1, 0)`,
  and a positive lower-edge adjustment is `max(high - image start, 0)`. The listing
  is `libGLcore.so` from the IRIX 6.5.30 build named in
  [the GL command sources](../../software/opengl/gl-commands.md#sources-and-grades), at
  `0xd969d84` to `0xd969ec4` and from `0xd96a4d8`. The X calculations begin at
  `0xd969ee8`. Their effect on the transmitted width is not settled.
- **Inferred**: the geometry engine places row `i` of pass `k` on destination row
  `k + n·i`, so the passes together draw each row once. The pass number is the
  only word that tells the passes apart, and the row split is whole alternate rows.
- **Software expectation** (diagnostic): the TRAM test with an RSS number and an engine
  count of 2 or more writes 0x112 with that number, bit 2 clear, then writes 4.
  **Inferred**: `k` with bit 2 clear addresses path `k`'s TRAM, and 4 reaches both
  paths. That reading is what makes the per-RSS test mean anything. Which
  direction of the transfer honours the selection is unknown.
- **Software expectation** (diagnostic): the diagnostic accepts an engine count of 1 to 4.
  Without an RSS, a read writes `((last row) mod engine count) | 4` to the select
  register. [The row split](#which-engine-draws-which-rows) gives the same modulus.

## Geometry engines

- The kernel loads engine 0 through `GE0_UPLOAD_PORT_A` and `GE0_UPLOAD_PORT_B`,
  and engine 1 through `GE1_UPLOAD_PORT_A` and `GE1_UPLOAD_PORT_B`. It sets the
  geometry engine select field of `HQ_GE_SELECT` to 2 for engine 0 and 3 for
  engine 1, and restores the old word afterwards. A one-engine board uses the
  first pair alone. **Software expectation.** The ports are `0x058040`/`0x058044` and `0x058048`/`0x05804c` ([microcode download](../../software/kernel/microcode-download.md)); the select field is bits 5:4 of `0x011000`.
- It verifies each engine through the shared read-back ports
  `GE_READBACK_PORT_A` and `GE_READBACK_PORT_B`, after rewinding that engine's
  control port. A failed check makes the kernel record geometry engine revision
  0xff. **Software expectation** as the kernel's code.
- After the download, host software reaches both engines through one command
  FIFO and one DMA path. No kernel, X server or GL client code addresses one
  engine separately. **Software expectation** as the software view.
- The report says the host interface balances load across the geometry engines
  by how full each engine's command FIFO is. Section 4.2.1, p. 4-7.
  **Established** as the report's statement. The balancing rule, the ordering
  and the completion behaviour are unknown.
- Which engine answers the revision read at the GE revision words in
  [devices/mgras/registers.toml](registers.toml) is unknown.

## Every write of the raster engine select register

The kernel keeps its raster register writes as 64-bit values whose high word is `0x00180004 | reg << 8` and whose low word is
the value, so `(0x00191204, 4)` writes 4 to register `0x112`. **Software expectation** as the kernel's form; that `0x00191204` names
the register the diagnostic reaches at PIO offset `0x02c448` is **inferred** from `0x02c000 + 4 * 0x112`. The writers found
in the 6.5.30 IP27 kernel members, the X server module and the client library (all **software expectation** as what software
writes):

| Writer | Value | Where |
| --- | --- | --- |
| `MgrasSyncREPP`, `MgrasSyncPPRDRAMs` | 4 | the literal pool of `mgras_init.o`, loaded at six places in those routines and stored to the command FIFO |
| `MgrasSyncPPRDRAMs` | the engine index, 0 up to the engine count less one | a loop over the board record's engine count (`+0x2c`); the RDRAM data-port reads sit inside the loop |
| `MgrasInitCCR` | the engine index, then 4 | a loop over the engine count, calling the colour-control read, init and write routines for each engine; one write of 4 after the loop |
| `MgrasInitRSS` | a shadow with bits 2:0 = 4 and bits 12:3 cleared | built once and sent twice |
| X server module | `0xcac` | three `(0x00191204, 0xcac)` data pairs in the module's read-only data; that the server sends them is inferred, since their readers were not traced |
| OpenGL client | the context shadow (context `+0x9910`) with bits 2:0 set to 4, bits 11:3 cleared and higher bits kept | `__glMgrasInitDefaultValues` builds it and queues it once; every one of the 119 raster-write and 94 raster-shadow call sites passes a constant register number and only this one passes `0x112` |

So the kernel selects each engine in turn in two initialisation loops and leaves 4 selected; the client and the server's own
writes never select one. Only `mgras_init.o` and `mgras_ccv.o` hold the header word. Bits 11:3 carry something else (the
server sets `0xcac`): bit 3 is the row direction (set, top-down; [PROM hand-off](prom-handoff.md)), bit 4 a line-rounding
option and the rest an iterator bias and fields not placed, so the meaning of bits 5, 7, 10 and 11 is **unknown**. The kernel reads the RDRAM data register `0x02c574` with each engine
selected (`MgrasSyncPPRDRAMs` inside its loop and `MgrasInitCCR` through its read routines), testing bit 0 and bits 31:16.
What each engine returns is **unknown**. A per-engine RDRAM model must keep each answer acceptable to these two loops.
Each per-pixel-processor pass writes XMAP index 1 then `0x071d08` = 8, index 0 then `0x071d00` = `0x0018073f`, `0x071f80`
= `0x50214` under index 0 and `0x653` under index `0x1c`, then reads `0x071f80` back (**observed** from a two-engine boot trace of
the model: what software writes, not a board read).

### Addresses of the select-register writers

Offsets inside the members of the 6.5.30 IP27 `mgras.a` kernel archive and the shipped X server and client objects
(**software expectation** as code locations and as a statement about the board):

- `MgrasSyncREPP` and `MgrasSyncPPRDRAMs` load the value 4 from the literal pool of `mgras_init.o` (`.lit8+0x40`) at `0x51e4`,
  `0x58b0`, `0x6f5c`, `0x6f9c`, `0x70ac` and `0x70ec`.
- `MgrasSyncPPRDRAMs` runs a loop whose counter (at `0x18($sp)`) starts at 0 (`0x6990`) and ends at the board record's engine count
  (`+0x2c`, compared at `0x6f24` to `0x6f34`); at `0x69e8` to `0x6a00` it loads `.lit8+0x100` (`(0x00191204, 0)`), ORs the counter
  into the low word and stores it to the command FIFO. The RDRAM data reads at `0x6d10` and `0x6d6c` sit inside the same loop, and
  one more at `0x7288`.
- `MgrasInitCCR` counts `$s7` from 0 (`0xf24`) to the engine count (`0x10e8` to `0x10f8`); `0xf84` to `0xf98` loads `.lit8+0x18`
  (`(0x00191204, 0)`), ORs in `$s7` and stores it, then calls `readData`, `CCInit` and `writeData` for that engine; after the loop
  `0x1174` sends `.lit8+0x20` (4). In `mgras_ccv.o` the readers are `readCC` (`0x8a0`) and `readData` (`0xa48`).
- `MgrasInitRSS` builds its shadow (bits 2:0 = 4, bits 12:3 cleared) at `0x7328` to `0x7350` and sends it twice with the
  `.lit8+0x100` header: at `0x73a8` to `0x73c0` and at `0x9798` to `0x97a8` (the header still in `$t8`).
- The X server module `impactsr.so` holds the three `(0x00191204, 0xcac)` pairs in `.rodata` at `0x2988`, `0x2af8` and `0x2ea8`.
- The client's `__glMgrasInitDefaultValues` builds its shadow at `0xd953bd4` to `0xd953c20` and queues it with `__glMgrasWrite(ctx,
  0x112, ...)` at `0xd953e6c`.
- Client counts (the client keeps the board record at context `+0x9ec0`, stored at `0xd94ea48`): `func_d952298` (`0xd952df0`) sends
  `0x00008c04` and the engine count shifted right once; `__glMgrDoReadPixels` (`0xd96890c`) calls `__glMgrim_Finish` (resolved through
  the `.got` word at file offset `0x1d5348`) with two or more raster engines; `__glMgrGetSelectData` (`0xd9ae804`) and
  `__glMgrGetFeedbackData` (`0xd9af3dc`) send `0x00006100` at `0xd9ae88c` and `0xd9af460` on a two-geometry-engine board;
  `__glMgrSendPixels` (`0xd9669ec`) and `__glMgrFastCopyPixels` (`0xd967ffc`) mark the imaging tables for reload with two geometry
  engines; `__glMgrim_DrawPixels` (`0xd96a17c`) calls `__glMgrSendPixels` once per raster engine for pixel texture, storing the pass
  number at context `+0x7d48`; `__glMgrInitPixelTexture` (`0xd964ab8`), `__glMgrFastSendPixels` (`0xd9664b0`, `0xd966590`) and
  `__glMgrSendPixels` (`0xd9666bc`) send `ceil((rows - start) / n)` rows each `n` source rows apart (**software expectation** as
  arithmetic; pixel texture needs texture memory, so it concerns MXI and EMXI, not SSI). `mgrTM_SR_TexRead` is at `0xd9a4a30`;
  `__glMgrInitPixels` (`0xd9d7afc`, `0xd9d7b10`), `__glMgrInitPixelStateCRAM` and `ERAM`, `__glMgrMakeTiles`,
  `__glMgrim_GetHistogramEXT`, `__glMgrim_GetMinmaxEXT` and `func_d9aa530` read an engine count that was not traced (**unknown**).
  The read-back routines `__glMgrRE4DMARd` (`0xd9c8500`) and `__glMgrRE4PIORd` (`0xd9c8780`) never write register `0x112`.
- Swap: the server's buffer-swap routine toggles bit 30 of the window ID's cached mode word at `0x486c60` and `0x4873c4` and calls
  ioctl `0x3fc` at `0x48762c`; the server's reserved mode table (records of `(ID, aux, main mode word)`) is at `.sdata` `0x5c4694` (file
  offset `0x1c4694`).
- The kernel verifies each GE through the shared read-back ports `0x05822c` and `0x058230` after rewinding that GE's control port; on the SSI run (a model run, so what software did, not a board result) both ports took 356,568 data words and 713,094 reads each and the verification passed (`hinv` printed `SSI`; a failure makes the kernel record GE revision `0xff`, which prints `ESSI`).
- On the SSI run, GE 0's control port was preceded by `0x011000 = 0x10ad` and GE 1's by `0x10bd`.

## What the client and the server change with two engines

The OpenGL client keeps the kernel's board record in its context at `+0x9ec0` and reads the geometry-engine count at `+0x9eeb`
and the raster-engine count at `+0x9eec` (the record's `+0x2b` and `+0x2c`; **inferred** from the matching offsets). Every
read of either byte in the listing (client virtual addresses):

| Routine | Count | What changes with two | Label |
| --- | --- | --- | --- |
| context setup (`0xd952df0`) | RE | sends `0x00008c04` with the engine count shifted right once: 1 on two engines, 0 on one | software expectation |
| `__glMgrDoReadPixels` | RE | with two or more, calls `__glMgrim_Finish` before the read set-up; otherwise the same path | software expectation |
| `__glMgrGetSelectData`, `__glMgrGetFeedbackData` | GE | with one, reads one result set; with two, reads a count and that many words, sends `0x00006100`, reads a second count and set. Selection then merges the two hit lists in order; how feedback combines its two sets was not read | software expectation; that the two sets are one engine's each is inferred |
| `__glMgrSendPixels`, `__glMgrFastCopyPixels` | GE | with two, marks the imaging-pipeline tables for reloading even when the descriptor matches | software expectation as the branch; the reason (each engine holds its own copy) is inferred |
| `__glMgrim_DrawPixels` | RE | with pixel texture, calls `__glMgrSendPixels` once per engine, storing the pass number | software expectation |
| `__glMgrInitPixelTexture`, `__glMgrFastSendPixels`, `__glMgrSendPixels` | RE | for pixel texture, sends `ceil((rows - start) / n)` rows, each `n` source rows apart | software expectation as arithmetic |
| texture read-back, histogram and min-max readers, tile and pixel-state set-up | RE or GE | read, not traced | unknown |

The client sends no write that names one engine. Pixel read-back (`__glMgrRE4DMARd`, `__glMgrRE4PIORd`) writes raster
registers `0xc`, `0x15f`, `0x153`, `0x158`, `0x159`, `0x46` and `0x47` and the host-interface tokens `0xda00`, `0xdb04` and
`0x8f08`, never `0x112`; the board returns one image assembled from both engines' rows, by a rule that is **unknown**
(row interleaving is the natural reading, **inferred**). Completion is the same finish poll as SI (host-interface status
`0x020000` bit 1), with one extra finish before a read.

For a command-level model the differences from SI are these: the X server offers 8/8/8/8 and 12/12/12 double-buffered and
stereo visuals that SI's does not, and the client draws a deep visual's back buffer with draw-buffer word 0 equal to 4
([variants](../../software/opengl/gl-command-details.md#draw-buffer-words)); `0x8c04` carries the engine count the client
believes and is a cross-check, not a draw; a selection or feedback read returns two result sets split by `0x6100`, so
answering the same set twice would duplicate every hit; and rows alternate between engines in RDRAM, which software sees
only through the kernel's per-engine status reads at initialisation and the diagnostic's RDRAM tests.

## Timing tables differ by engine count

The X server module reads the engine counts from the board record (`mgrasInit`, bytes `0x2c` and `0x2b`) and chooses its
timing-table set from the raster-engine count: one engine takes the `vof/` tables, two take `vof/2RSS/`. **Software expectation** from
the disassembly and from the server's own error on a two-engine boot with only the one-engine tables installed:
`mgrasDefaultTTExists: default timimg table file '/usr/gfx/ucode/MGRAS/vof/2RSS/1280x1024_60.sdb' not found`. The IRIX 6.5
base graphics subsystem ships that file for the MGRAS board tag, as it does the one-engine default, but the netinstalled
disk carried only the four two-engine tables of the 6.5.30 overlay. Why the base two-engine tables were missing is
**unknown**; a reinstall compared against the base release's installation list would settle it.

## Which colour buffer scanout shows

Question: deep double-buffered (8/8/8/8, 12/12/12) and stereo visuals draw into colour-buffer slots named by draw-buffer bits
0 to 3. Which slot does scanout show, and what does a swap change? Sources: the 6.5.30 kernel members `mgras_retrace.o` and
`mgras.o`, the X server module and the client library, read as disassembly and data.

**Software expectation (as what software does):**

- One select bit per window ID and nothing per slot: the display-mode routine (`MgrasSetDisplayMode`, `0x1f60` in
  `mgras_retrace.o`) clears bit 30 of the mode word before storing it and sets or clears the ID's bit in a software mask
  (`+0x14` for IDs 0 to 31, `+0x18` for 32 to 39); the swap task (`MgrasSchedSwapTask`, `0x15b8`) writes that mask to
  `0x071d80` under index 0 or 4 after a retrace wait.
- A swap is that bit flipping. The server's swap routine (`mgrasInitiateBufferSwap`, `0x486b30`) sets or clears bit 30 of the
  cached mode word and sends it with the ID in ioctl `0x3fc`; the colour-map change routine (`mgrasChangeDIDCmap`, `0x54d3c0`)
  sends the same word with ioctl `0x3f9`, where, with state-flag bit 1 set, bit 30 follows state-flag bit 2. The `0x4000` then
  `0` writes to `0x071d80` for display ID 14 are this bit.
- The server's reserved mode table (`.sdata` at `0x5c4694`, three-word records `(ID, aux, main mode word)`): IDs 0 to 7
  `0x601 + 0x20 * ID`; 8 `0x403`; 9 `0x7a4`; `0xa` `0x7a5`; `0xb` `0x7a7`; `0xc` `0x17a8`; `0xd` `0x7a4`; and three words the
  desktop traces never load, `0xe` `0xc13`, `0xf` `0xfb5`, `0x10` `0xfb7`. Overlay IDs `0x20` to `0x25` carry `0xc1`, `0xc9`,
  `0xd1`, `0xd9`, `0x1f1`, `0x1f9` with aux `0x3c00`. The aux column is 0, 1 or 3 for main IDs; its meaning is unknown.
- The GL client has no swap routine for this board; its draw-buffer routine (`__glMgrasDrawBuffer`, `0xd95f810`) and
  read-buffer routine (`__glMgrasReadBuffer`, `0xd95f3c0`) send fixed masks per enumerant, so it names slots and never says
  which is displayed.
- Captured swaps of a deep window (a 100 by 100 window at screen (32, 32), display ID 17, about forty swaps, **observed** in
  a model trace of the IRIX client and server): the client sends `0x490c` once as `(4, 1, 0)` and never again; every swap
  writes select word `0x20000` (the ID's bit) then `0`, strictly alternating, followed by a write of 0 under index 4; the
  bank token `0x9808` is sent just before each swap and alternates, `0` before the swap that sets the bit and `1` before the
  swap that clears it. The window's mode word is written once, at creation (`0x1419` under index `0x44`). A single-buffered
  window gets the same `0x1419`, so the mode word does not mark a window deep.

**Inferred (consistent with every captured swap, not read out of a board):** the deep pair is bank 0 and slot 2; the
bank token names the member the next frame is drawn into (token 1, slot 2; token 0, bank 0), mirroring the shallow rule
that a swap shows the member drawn since the previous one; and select bit set shows slot 2, clear shows bank 0. Other
physical mappings are not excluded.

**Not established:** the slot a select bit shows (for shallow visuals bit clear shows bank 0 and bit set bank 1, inferred
from three captured swaps; for stereo nothing says whether the bit selects between slots 0 and 2, 1 and 3, or something
else, and nothing was traced); the mode words of deep and stereo windows (the server wrote `0x405` once for the Icon Catalog's 12-bit TrueColor pane, display ID 14, and `0x1408` for display ID 14 over a
128 by 128 GL window on the 12-bit visual `0x30`, whose bits 9:5 are zero so an indexed pixel resolves through colour map 0; no data section holds either word and no immediate forms them, so
code not decoded computes them; whether `0xc13`, `0xfb5`, `0xfb7` are the deep or stereo modes is unknown); words 1 and 2 of
the draw-buffer triple (word 1 is the pair's other member for a single front or back enumerant, `FRONT` `(1,4,0)` against
`BACK` `(4,1,0)` on deep, `(1,2,0)` and `(2,1,0)` on shallow, `FRONT` `(5,0xa,1)` against `BACK` `(0xa,5,1)` on stereo, and
equals word 0 for combined enumerants; word 2 is 0 for one slot, 1 for two and 3 for four, except `(0x43,0x43,1)` for three;
**inferred** from the listing's triples only).

What the select bit shows, by visual:

| Visual | Select 0 shows | Select 1 shows | Grade |
| --- | --- | --- | --- |
| shallow double-buffered | slot 0 (bank 0) | slot 1 (bank 1) | inferred from three captured swaps |
| deep double-buffered | slot 0, `FRONT`'s bit | slot 2, `BACK`'s bit | inferred: the pair the client draws `FRONT` and `BACK` into is the pair the bit selects |
| stereo | front pair, slot 2 (left eye) and slot 0 (right) | back pair, slot 3 and slot 1 | the bit choosing the pair is inferred, the eye shown per field is unknown |

Which row applies to a window ID is not in its mode word. A board that marks deep windows by a field not yet found is the
settling question. **Settled by:** a trace of a stereo visual on a two-engine board (the `0x071e00` word written after
`0x071c88` = `ID << 2`, the `0x071d80` writes at each swap and the `0x490c` triples) read against the frame displayed after
each swap, which only a board or the engine's own buffer-select logic can supply.

### The captured deep read and its tuples

An IRIX probe selected a two-engine board's 1280 by 1024 monoscopic 12/12/12 double-buffered visual, cleared the front red
and the back green and read both. The client sent `0x440c` read-buffer tuples `(0, 2, 0x404)` for front and `(2, 0, 0x405)`
for back (**observed** words). The single-buffered visual of the same board used the ordinary route. A focused trace shows the
shallow and deep requests use the same slot-3 read kick `0xbf`, mapped-memory offset `0xcd0` and one DMA page, write
`XFRSIZE` and `XFRCOUNTERS` `0x00010001` for 1 x 1 or `0x00020002` for 2 x 2 with transfer format `0x00400080`, and register
descriptors 4, 7 and 8 of `4, 1, 4` for 1 x 1 and `16, 1, 16` for 2 x 2: one coalesced row of four bytes per pixel, byte
components in R, G, B, A order. The read-buffer tuple is the difference between the working and failing model routes. In
the model's read direction, descriptor register 6 is the byte offset where DMA writes into mapped guest memory (it was `0xcd0`
in one run and `0xcc0` in another, depending on the probe's hold time) and does not choose a colour plane. **Inferred:** the
bank token picks the source (`(0, 2, 0x404)` front left reads bank 0 when the token is 1 and slot 2 when 0; `(2, 0, 0x405)`
back left reads slot 2 when the token is 1 and bank 0 when 0). MXI and EMXI clients send the same two tuples on most
textured programs; the client picks the pair from the visual (`__glMgrasReadBuffer` reading context `+0xd36`, `+0xd5c`,
`+0xd37`, `+0xd84`), not the board name, and whether those visual fields derive from the engine count is unread. That ESSI,
MXI and EMXI hold the deep visual's other bank where SSI does is **inferred** from the identical client path. **Settled by:**
the probe on a real two-engine board or a register trace of one.

## Texture path counts, save, restore and passes on MXI and EMXI

MXI (Octane "Maximum Impact") and EMXI are the two-engine boards with texture: two geometry engines, two raster engines, two
texture engines with 4 MB of texture memory each, four pixel processors and 24 MB of RDRAM (**established**: Table 4.1 and
sections 4.1.4, 4.2.4 and 4.2.5 of the report; one texture engine serves each raster engine and each has its own
daughterboard). EMXI has the same counts with later ASICs (**inferred**: the E-series reading). The diagnostic's sample output
shows `Testing 4 TRAMS` for each of `RSS-0` and `RSS-1` on a GM20 board, and a one-TRAM case also exists
(**established** as published sample output). The identity words of MXI and EMXI are in [board identity](board-identity.md);
this section adds no new identity fact.

**What the kernel does with the path counts** (**software expectation**, by searching all sixteen `mgras.a` members for loads at
`+0x2c` to `+0x2f` of the board record). With product 2 or 3 the engine count equals the geometry-engine count and each
path's texture-unit count is 4 unless that path's two bits of the `0x072408` top byte are 3; a mismatch between paths logs `TRAM mismatch detected, check TRAM
numbers and seating` (re-read in `MgrasGatherInfo`, `mgras_init.o` `0x1160` and `0x11b8`, severity 4, message codes 2738 and
2737). The check is not keyed on the engine count alone. Product 0 compares `1 << (bits 25:24)` with `1 << (bits 27:26)` of the
`0x072408` top byte and logs code 2737 on a difference, except when its bits 30:28 are 3 or 7. Products 2 and 3 with two
geometry engines compare the two paths' "is path field 3" results and log code 2738. Product 1, and products 2 and 3 with one
geometry engine, run no check. Byte `+0x2d` (units, path 0) sizes texture memory:
`mgras_tex_io.o` computes the save buffer as `units << 20` bytes, a 256-entry tracking array scaled by `units` and a block
size of `units << 12`, that is 256 blocks of 16 KiB, 4 MiB, for 4 units. Byte `+0x2e` is compared with 4 in two places
(`MgrasInitBoardGfx` sets bit 6 of a word it sends to the command FIFO; `mgras_tex_io.o` `0x1ec0` stores 2 or 0 in a field of
the board structure); that the first word is the texture-mode register whose bits 6:5 are the TRAM code is **inferred** from
the bit position. Byte `+0x2f` (path 1) is never read by any member after it is stored: the kernel never sizes, saves,
restores or tests path 1 separately (**software expectation**, negative). `gfxinfo` prints path 0 only.

**What the client does with them.** The client's copy of the board record gives `+0x2b` to `+0x2f` at context `+0x9eeb` to
`+0x9eef` (**inferred** from matching offsets). Readers: byte `+0x2d` at about forty-five sites in the enable, disable,
attribute push and pop, context creation, render-mode, get, soft-path, bitmap and display-list routines test zero or nonzero
(texture present), and `__glMgrim_RenderMode` (`0xd952c9c`) also compares with 4 and with 1 (**software expectation** as the
branches; the 4-or-1 meaning is **inferred** to be the TRAM population class); byte `+0x2e` is read by `mgrTM_Init`
(`0xd999350`), which tests for 1 (the small-TRAM path), and SI+T and MXI both report 4; byte `+0x2f` has no reader;
`+0x2c` (engine count) is read by the sites in the [client-count table](#what-the-client-and-the-server-change-with-two-engines)
and by `mgrTM_SR_TexRead`; `+0x2b` (geometry-engine count) is read by those sites and by `image1D_to_texturecolortable`
(`0xd9aa558`), which passes it to an indirect callee not traced (**unknown**). So the client sees "texture or not" and the
path-0 class; it has no per-path state and cannot name path 1.

**Texture loads reach both paths** (as software does). The kernel's only texture-base write is `_MgrasWriteTexBase`
(`mgras_tex.o` `0x958`): one word, token `0x0000eb04` with the base in its low half, at command-FIFO offset
`0x120400 + argument`, called twice by `MgrasAddTexSpace` (base 0, then the new base). Neither `mgras_tex*.o` nor the
client's load and save-restore routines read the engine count or write register `0x112`, and every `mgrTM_DoTexLoad` path
stores 0 in the pixel-pass word at context `+0x7d48` (six stores): a texture load is one pass with no row decimation
(**software expectation** as what the software does). The reasoning that follows is **inferred**, not read from a hardware source: each engine rasterizes only its own rows but a textured primitive samples texels from anywhere, and a TE1
reads only its own TRAM, so each path would hold the whole texture and a load would reach both. Texture capacity of 4 MiB per context set rather than 8 is **inferred** the same way.

**Kernel save and restore, one block per call** (`mgras_tex_io.o` and `mgras_texsr.o` offsets; **software expectation** as the
words). `MgrasSaveOverlap` (`mgras_texsr.o` `0x7f4`) walks the new context's run of blocks and calls `MgrasSaveTexData`
(`0x1b1c`) with each block another context owns; `MgrasSaveTexData` puts that block in TXMIPMAP entry 0 and
`MgrasRestoreTexData` (`0x15f0`) puts its block argument in TL_MIPMAP. The save programs TXSIZE `0xd6d6`, TXLOD 0,
TXCLAMPSIZE `0x80000`, TL_MODE, TEXMODE1, TEXMODE2 and TXADDR 0 as `0x7f08` register pairs, sends `0xd214` with
`-1, 0x1001000, 0x1fc0ff, 0, 0`, then `0xe50c` with the block's row count from the save record (`+0xc`), a format word
`0x400000 | table[byte +0x23] << 4 | (byte +0x24 & 0xf)` and `0x400d`, and kicks a read of those rows through DMA-map slot
2 (the kick byte is `(slot << 1) | 0xb9`, here `0xbd`). It ends with `0xa0704` 0, `0x000c0004` `0xe00`, `0xda00` and
`0xd300`. `0x400d` is `0xe50c`'s third payload word, not a separate token: the header's low byte gives 12 bytes and both
senders write exactly three words after it. The restore programs TL_MODE, TL_WBUFFER, TEXRBUFFER, TEXMODE2, TEXMODE1, TL_ADDR
0, TL_MIPMAP = block and TL_SPEC `0xd60`, then `0xd214` with `-1, 0x1400000, 0, 0, 3`, TL_S_SIZE 64, TL_T_SIZE = the
record's rows, TL_S_LEFT 0, TL_T_BOTTOM 0, XFRMODE, and XFRSIZE and XFRCOUNTERS both `rows << 16 | 64`; it then sends `0xe300`,
`0xd80c` with the transfer's word count `(record +8) / 4 x rows` in three 9-bit parts, clears host-interface flag 16, kicks slot 2
with `(slot << 1) | 0xa1` (`0xa5`), writes the `0x000e0400` fence, polls `0x020010` bit 16, then sends XFRMASKLOW `-1` and
`0xd300`. A block is 64 words wide and 64 rows tall at 4 bytes a word, 16 KiB (the traced kernel save has rows `0x40` and one
16 KiB DMA. The `0x200` seen beside the client's read
is the host-interface pixel-format word sent with `0xc0004`). The immediates `0xd80c` and `0xe300` occur only in
`mgras_tex_io.o` among the sixteen members and in neither the client nor the X server module as aligned words. No routine
branches on an engine count of 4, and the diagnostic accepts 1 to 4 (`RE4Count is %d, allowed values are 1-%d`). Which path a
read-back comes from and whether the restore reaches both are **unknown**; the restore must reach both for both engines'
rows to texture correctly after a context switch (**inferred**).

**What the diagnostic does per path** (`mg_dma_tram` at `0xa80000002081fe10` and its transfer routine at
`0xa800000020820214`, `0xa800000020820320` and `0xa800000020820f50`; **software expectation** as the diagnostic's expectation). With an
RSS number given by `-n` and an engine count of 2 or more, the transfer prints `Setting config to %d` and writes RSS register
`0x112` (PIO `+0x02c448`, mask `0xfff`) with the RSS number, bit 2 clear, and afterwards writes 4; without an RSS a read writes
`((last row) % engine count) | 4`. That `0x112 = k` with bit 2 clear addresses one path's TRAM and that 4, which the kernel and
client always leave, reaches both is **inferred**; which direction of the transfer honours the selection was not traced.

**Client save in passes.** `mgrTM_SaveData` calls `mgrTM_SR_TexRead` (`0xd99fda4`) to read a texture back and
`mgrTM_SR_TexLoad` (`0xd99ff80`) to put it back. Each read pass writes TXADDR 0, a `0xec10` TXMIPMAP entry holding the pass's
first block, `0xd214` with `-1, 0x1001000, 0x1fc0ff, 0, 0`, a geometry-engine parameter word `0x18d` and a context word,
calls `__glMgrim_Finish`, then asks the kernel through `ioctl(fd, 0x6d670015, ...)` to send four words (`0xe50c`, the pass's
rows, a format word and `0x400d`) and to start a read of the rows at 64 locations; afterwards it sends `0xa0704` 0 and
`0x000c0004` `0xe00`, polls host-interface status bit 1 and sends `0xda00` and `0xd300` (`0xd9a4bfc` to `0xd9a4c48` and `0xd9a4aa0` in the IP27 client; both lie inside the routine that holds `mgrTM_SR_TexRead`'s body per a linear disassembly). The kernel's side,
`MgrasUserSaveTexData` (`0x1044`), copies the request's words to the FIFO and calls the same read set-up as the save with
slot word 0, so the kick is `0xb9`. The pass limit is a four-word table at `0xdad1a40` indexed by the engine count:
`{0, 0x2000, 0x1000, 0x1000}`. Each pass reads `min(remaining, limit)` rows and the next pass's first block is the last one's
plus `limit / (image +0x46 << record byte +0xb7)` (**software expectation** as arithmetic; the routine sends no TXSIZE). With 64-row
blocks a one-engine save is one 8,192-row pass over 128 blocks and a two-engine save is two 4,096-row passes of 64 blocks, the
second naming block 64 (**inferred**: the divisor was not read with a value). Why two engines halve the pass is **unknown**;
the candidates are a read-back that carries both paths' data alternately and a per-pass bound by the engine-owned rows.

The client restore, `mgrTM_SR_TexLoad` (`0xd9a4390`), sends no `0xd80c`: it sends the client's GE DMA set-up `0x9d10` with four
words (`__glMgr_WriteDMAGESetup`, whose only other caller is `__glMgrFastSendPixels`), the page-list words `0x00080010` (four
words), `0x00080504`, `0x00080804`, `0x00080904`, `0x00080704` and `0x00080b04`, then hands kick `0xa3` with the fence
`0x000e0400` and flag `0x10000` to `__glMgrim_pipe` (**software expectation** as the words; slot 1 and a write to the geometry engine
are **inferred** from the kick byte). Traced words from a model run of the stock client: the read uses format `0x400080` for 4
bytes a location and `0x400070` (RGB) for 3, passes up to `0x1040` rows, kick `0xb9` (a block is 64 rows, so a pass is 65 blocks; the row count was not found as an
immediate in the client's save and restore routines, so it comes from the traced words); the restore is a texture load under
TL_SPEC `0xd60`, with the rectangle at `0xe34` at x 0, the first row, 64 wide and the pass's rows high, and `0x9d10` naming the
geometry-engine texture-load routine `0x511a` with the word count in three 9-bit parts; the word count matches the page-list
bytes in every traced chunk (32,640 bytes = `0x1000` + 6 x `0x1000` + `0xf80`; 28,800 = `0x80` + 6 x `0x1000` + `0x1000`).
`0x9d10` alone does not separate the restore from the fast pixel path; routine `0x511a` with TL_SPEC `0xd60` does
(**inferred** from the traced restore; the fast path was never traced).

**Pixel-texture passes.** The pass word is the pixel descriptor's `+0x194`; `__glMgrim_DrawPixels` builds the descriptor at
context `+0x7bb4`, so its store at `+0x7d48` is that field (**software expectation**). `__glMgrInitPixelTexture` counts the pass's rows as
`trunc((rows + n - pass - 1) / n)` into descriptor `+0x198`; `__glMgrFastSendPixels` starts the source at `pass x` the row stride
and steps `n x` the row stride for `+0x198` rows, so pass `k` sends source rows `k`, `k + n`, ... (**software expectation**).
`__glMgrInitPixelTexture` appends to the geometry-engine parameter list the destination corners, a size word with the pass's
row count in its high half and a width product in its low half, 1, an x and a y direction word of plus or minus 1, and the pass
number itself. The corners for the unzoomed branch (descriptor `+0x8c` of 5, 6 or 7): x0 is the descriptor's x (`+0x18`) plus an
offset, y0 its y (`+0x1c`) plus an offset, x1 = x0 + width - 1, y1 = y0 + rows x n + c with c zero when rows x n is a multiple of
n, so every pass of a draw gets the same box spanning rows x n rows above y0 (**software expectation**; the zoomed branch was not read to
the end). The client takes the path only with pixel texgen enabled (context `+0x7d40`) and a bound texture whose class byte
(image record `+0xb3`) is 4 or 6, which also sets 3 or 4 coordinates (context `+0x7d44`) and `GL_RGB` or `GL_RGBA`; other classes
draw the pixels unchanged (that 4 and 6 are the 3-D and 4-D texture classes is **inferred**). The words a 2 x 2 RGBA draw with a
3-D texture sends: on SI+T one pass, box (0,0) to (1,2), size `0x00020002`, then 1, 1, 1, pass 0; on MXI two passes, both (0,0)
to (1,2) with size `0x00010002`, numbered 0 and 1; `0x18a` holds `0x3c040045` around each (**observed** words from model runs of
the stock client). That the geometry engine places row `i` of pass `k` on destination row `k + n x i` is **inferred**; how it
rounds a fractional zoom of a pixel-texture pass is **unknown**; **settled by** a trace of a real board or the geometry-engine
program read. A 2 x 2 x 1 3-D texture is loaded slice by slice into a 4 x 2 slice-pair level at TXMIPMAP `0x100` and drawn with
TXSIZE `0x1112` and mode `0x3c040045` (**observed** words).

### Instruction addresses for the texture path (MXI and EMXI)

Code locations in the stock IRIX 6.5.30 IP27 kernel members (`mgras_tex_io.o`, `mgras_texsr.o`, `mgras_init.o`), the client
`libGLcore.so` for `IP27GR532` and the Octane IDE `ide.IP30`, where the facts above were read (**software expectation** as locations;
software expectations of the board):

- Board record bytes: `+0x2d` (texture units, client context `+0x9eed`) is read at about forty-five sites in the enable, disable,
  soft-enable, soft-disable, push and pop attribute, context creation, render-mode, get, soft-path, bitmap-proc, display-list
  state and raster-position routines; render mode (`0xd952c9c`) also compares it with 4 and with 1. `+0x2e` (`+0x9eee`) is read
  only by `mgrTM_Init` (`0xd999350`), which takes a small-TRAM path when it equals 1 (SI with texture and MXI both report 4);
  `+0x2f` (`+0x9eef`) is read by nothing (**software expectation, negative**). The client's reads were found by displacement `-0x6115` to
  `-0x6111` and by `ori` of `0x9eeb` to `0x9eef`.
- Sizing: `mgras_tex_io.o` computes the save buffer as `units << 20` bytes (`0x11c8` to `0x11e8`), a 256-entry tracking array
  scaled by `units` (`0x1210`) and a block size `units << 12` (`0x1e1c` to `0x1e2c`): 16 KiB blocks, 256 of them, 4 MiB, for 4 units.
  `+0x2e` is compared with 4 in two places, one of them `MgrasInitBoardGfx` (`mgras_init.o` `0x7e4c`), which sets bit 6 of a word
  it writes to the command FIFO. A texture load stores 0 in the pixel-pass word at context `+0x7d48` (six stores, `0xd9a1d30` to
  `0xd9a2720`), so a texture load is one pass with no row decimation.
- Kernel save and restore (`mgras_texsr.o`): `MgrasSaveOverlap` (`0x7f4`) walks the new context's block run and calls
  `MgrasSaveTexData` (`0x1b1c`) for each block another context owns (`0x88c` to `0x8d0`); the save puts the block in TXMIPMAP
  entry 0 (`0x1c50` to `0x1c60`), programs TXSIZE `0xd6d6`, TXLOD 0, TXCLAMPSIZE `0x80000`, TL_MODE, TEXMODE1, TEXMODE2 and TXADDR 0
  as `0x7f08` pairs (`0x1b70` to `0x1c48`), sends `0xd214` with `-1, 0x1001000, 0x1fc0ff, 0, 0` (`0x1c68` to `0x1c88`), then `0xe50c`
  with the block's row count from the save record (`+0xc`), a format word `0x400000 | table[byte +0x23] << 4 | (byte +0x24 & 0xf)` and
  `0x400d` (`0x1d00` to `0x1d18`), and kicks a read through DMA-map slot 2 (`0x1d3c` to `0x1d48`; kick byte `(slot << 1) | 0xb9`,
  `0xbd`, formed at `0xf6c` to `0xf88` and written after the page-list words at `0xfb0`); afterwards it sends `0xa0704` 0,
  `0x000c0004` `0xe00`, `0xda00` and `0xd300` (`0x1d84` onward). `0x400d` is `0xe50c`'s third payload word, not a separate token:
  the header's low byte gives 12 bytes and both senders write exactly three words after it.
- Restore (`MgrasRestoreTexData` `0x15f0`): programs TL_MODE, TL_WBUFFER, TEXRBUFFER, TEXMODE2, TEXMODE1, TL_ADDR 0, TL_MIPMAP = the
  block (`0x1788` to `0x17a0`) and TL_SPEC `0xd60` (`0x16c0` to `0x17b4`), sends `0xd214` with `-1, 0x1400000, 0, 0, 3`, TL_S_SIZE 64,
  TL_T_SIZE = the record's rows, TL_S_LEFT 0, TL_T_BOTTOM 0, XFRMODE, and XFRSIZE and XFRCOUNTERS both `rows << 16 | 64` (`0x17bc`
  to `0x18f4`); then `0xe300` (`0x191c`), `0xd80c` with the word count `(record +8) / 4 x rows` in three 9-bit parts (`0xdc4` to
  `0xe00`), clears HQ flag 16, kicks slot 2 with `(slot << 1) | 0xa1`, `0xa5` (`0xc98` to `0xca4`, `0xd68`), writes the `0x000e0400`
  fence and polls `0x020010` bit 16 (`0xc34` to `0xc40`), then XFRMASKLOW `-1` and `0xd300`. A block is 64 words wide and 64 rows
  tall at 4 bytes a word, so 16 KiB (the traced kernel save: rows `0x40`, one 16 KiB DMA; the `0x200` seen beside the client's read is the HQ pixel-format word sent with `0xc0004`, not a row size).
- Diagnostic `mg_dma_tram` (`ide.IP30`): `-n` stores an RSS number (`0xa800000020820a74` to `0xa98`), printed as `RSS-%d, `
  (`0xa800000020820144` to `0x14c`); with two or more engines and an RSS given the transfer routine prints `Setting config to %d`
  and writes raster register `0x112` (PIO `+0x02c448`, mask `0xfff`) with the RSS number, bit 2 clear (`0xa8000000208216b4` to
  `0x16e0`), then writes 4 (`0xa800000020821430` to `0x143c`); without an RSS a read writes `((last row) % engine count) | 4`
  (`0xa800000020821328` to `0x1348`, sent at `0xa80000002082186c` to `0x187c`); with its engine-count variable at zero
  `mg_dma_tram` prints `RE4Count is %d, allowed values are 1-%d` with 4 (`0xa800000020820254` to `0x25c`); the diagnostic accepts 1 to 4
  and no routine read in the kernel, server module or client branches on a count of 4.
- Client save in passes (`mgrTM_SR_TexRead`, `0xd9a4a30`): each pass writes TXADDR 0 (`0xd9a4ad4` to `0xd9a4af4`), a `0xec10`
  TXMIPMAP entry holding the pass's first block (`0xd9a4afc` to `0xd9a4b40`), `0xd214` with `-1, 0x1001000, 0x1fc0ff, 0, 0`, a GE
  parameter word `0x18d` and a context word, calls `__glMgrim_Finish`, then asks the kernel through `ioctl(fd, 0x6d670015, ...)`
  (`0xd9a4bc4` to `0xd9a4be0`) to send `0xe50c`, the pass's rows, a format word and `0x400d` and start a read of the rows at 64
  locations (`0xd9a4b70` to `0xd9a4bd0`); afterwards it sends `0xa0704` 0 and `0x000c0004` `0xe00`, polls HQ status bit 1 and sends
  `0xda00`. The kernel side `MgrasUserSaveTexData` (`0x1044`) copies the request's words to the FIFO (`0x1084` to `0x10d4`) and calls
  the same read set-up as the save (`0x10d8` to `0x1108`); the slot word the client passes is 0, so the kick is `0xb9`. The pass
  limit is `table[engine count]` rows (`0x2000` for one, `0x1000` for two); each pass reads `min(remaining, limit)` rows
  (`0xd9a4ae0` to `0xd9a4af8`) and the next pass's first block is the last one's plus `limit / (image +0x46 << record byte +0xb7)`
  (`0xd9a4a50` to `0xd9a4a7c`, `0xd9a4ac0`; `0xd9a4a28` to `0xd9a4af8` for the block step). With 64-row blocks that makes a one-engine
  save one 8,192-row pass over 128 blocks and a two-engine save two 4,096-row passes of 64 blocks, the second naming block 64
  (**inferred**: the divisor at image `+0x46` was not read with a value). Why two engines halve the pass is **unknown**.
- Client restore (`mgrTM_SR_TexLoad`, `0xd9a4390`) sends no `0xd80c`: it sends the GE DMA set-up `0x9d10` and four words
  (`__glMgr_WriteDMAGESetup`, called at `0xd9a46e4` to `0xd9a46f0`), the page-list words `0x00080010` (four words), `0x00080504`,
  `0x00080804`, `0x00080904` and `0x00080704` (`0xd9a471c` to `0xd9a476c`) and `0x00080b04`, then hands kick `0xa3` with the fence
  `0x000e0400` and flag `0x10000` to `__glMgrim_pipe` (`0xd9a4770` to `0xd9a47a8`); slot 1 and a write to the GE are **inferred** from
  the kick byte. `__glMgrFastSendPixels` also sends `0x9d10` before a kick (`0xd9662c0` to `0xd9662e0`); `__glMgr_WriteDMAGESetup` has
  no other caller.
- Pixel-texture passes: the pass word is the pixel descriptor's `+0x194`; `__glMgrim_DrawPixels` builds the descriptor at context
  `+0x7bb4` (`0xd969f2c`) and stores the pass at `+0x7d48` (`0xd96a1b4`), looping when the pixel-texture flag at `0x488` of a global
  record (`0xd96a154`) is set (`0xd96a1a0` to `0xd96a1bc`). `__glMgrInitPixelTexture` counts the pass's rows as
  `trunc((rows + n - pass - 1) / n)` stored at descriptor `+0x198` (`0xd964abc` to `0xd964b1c`); `__glMgrFastSendPixels` starts the
  source at `pass x` the row stride (`0xd9662a4` to `0xd9662e4`) and steps `n x` the stride for `+0x198` rows (`0xd9664b0` to
  `0xd9664c8`), so pass `k` sends source rows `k`, `k + n`, ...; `__glMgrInitPixelTexture` appends the destination corners, a size
  word (pass rows high, width product low; `0xd9651a8` to `0xd9651c4`), 1, x and y direction words of plus or minus 1 and then the pass
  number (`0xd96512c` to `0xd96521c`); the corners are x0 = descriptor x (`+0x18`) plus an offset, y0 = descriptor y (`+0x1c`) plus an
  offset (the corner words are built at `0xd96512c` to `0xd965194`), x1 = x0 + width - 1, y1 = y0 + rows x n + c with c 0 whenever rows x n is a multiple of n (`0xd964bc0` to `0xd964c38`,
  `0xd964f14`), so every pass of a draw gets the same box (software expectation for the unzoomed branch, descriptor `+0x8c` of 5, 6 or 7).
  `__glMgrSendPixels` reads the pass at `0xd966ed8`, `0xd9670ec` and `0xd967170` (not traced). The client takes the pixel-texture
  path only with pixel texgen enabled (context `+0x7d40`) and a bound texture whose class byte (image record `+0xb3`) is 4 or 6,
  which also sets 3 or 4 coordinates (context `+0x7d44`) and `GL_RGB` or `GL_RGBA` (`0xd969f6c` to `0xd969fb8`, `0xd96a454` to
  `0xd96a478`); that 4 and 6 are the 3-D and 4-D texture classes is **inferred**. With another class it draws the pixels unchanged
  and sends no `0x18a` bit 0. A 2 x 2 RGBA draw with a 3-D texture sends, on one engine, one pass with box 0,0 to 1,2, size
  `0x00020002` then 1, 1, 1 and pass 0, and on two engines two passes (both boxes 0,0 to 1,2, size `0x00010002`, numbered 0 and 1),
  with `0x18a` holding `0x3c040045` (bit 0 set) around each (**observed** words in two model runs of a probe: what the client sent).

## Unknowns

| Question | What would settle it |
| --- | --- |
| Which pixel processor answers an XMAP read while every pixel processor is selected | A read from a real two-engine board after writing 1, or a diagnostic routine that does so, read from its disassembly |
| What selecting a pixel processor the board lacks does (on a one-engine board) | The same test on a one-engine board |
| The reset value of the pixel processor select register | A read before any write on real hardware |
| Bits 7:3 of the pixel processor select register | Hardware, or a diagnostic routine that sets them |
| Which raster registers are per engine, other than the RDRAM data port | A bus trace of a real two-engine board. The RDRAM data port is per engine as IRIX uses it |
| What each engine returns from the RDRAM data port | The diagnostic's read with an engine selected, or a bus trace |
| Whether bit 2 of the raster select register is "all engines", and bits 5, 7, 10 and 11 of the value the X server writes there (0xcac) | A write of 4 and of 0xcac followed by a draw and read-back on a two-engine board |
| Which colour slot a select bit shows, for each visual | A real board's scanout of known contents in each slot |
| How the two engines' rows are assembled on read-back | A read-back from a real board |
| The load-balancing rule and completion order of the two geometry engines | A bus trace of a real board |
| Which geometry engine answers the revision read | A real board |
| Whether the command FIFO is at the address the kernel's packet writes use (0x120400) or at the normal FIFO address of the public driver (0x020400, in [devices/mgras/registers.toml](registers.toml)) | Which address the kernel's command writes reach on a board, checked against the driver's packet layout |
| Whether a texture read returns one path's copy or both, and which path the kernel's block save reads | A trace of a real MXI texture load, or the diagnostic's TRAM transfer branches read to the end |
| Whether the two TRAM copies are filled by the hardware from one stream or by a loop in the board | The same trace. The texture download path reads no engine count, so a loop is not in the software |
| Whether the kernel's restore reaches both copies | The same trace |
| Why the client halves its read-back pass with two engines | A trace of a real board |
| How the geometry engine turns pixel-texture pass `k` into destination rows | A read of the geometry-engine program for pixel texture, or a trace of a real board |
| Whether a fast pixel draw sends a different geometry-engine DMA set-up from the restore | A read of the fast pixel path, which is not yet traced |
| Whether texture colour-table loads go to each engine | Disassemble the indirect callee of `image1D_to_texturecolortable` in `libGLcore.so` |
| The reset state of texture memory per path | A physical write, reset and read-back. Last resort |

## Not on this page

- Board identity words and product codes:
  [board-identity.md](board-identity.md).
- Visual buffer tables and stereo modes:
  [visual-buffers.md](visual-buffers.md).
- The timing table set for two-engine boards: [questions/README.md](../../questions/README.md).
