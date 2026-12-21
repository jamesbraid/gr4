# HQ token routing: what the host-interface program does with each of the tokens 0x00 to 0x100

For each host token from `0x00` to `0x100`: whether the host-interface program (HQ) consumes it, forwards it to the geometry engine (GE11) and with which engine routine and how many words, or leaves it to the raster engine. The table is [token-routing.tsv](token-routing.tsv), regenerated from the shipped images by `tools/impact-routing.py`. The vertex, colour, normal and texture-coordinate tokens (`0x00`, `0x02`, `0x07`, `0x08`) are on [the vertex-path page](../ge11/vertex-token-path.md); what the engine does with the words it is sent is on [the GE-to-RE stream page](../ge11/ge-to-re-stream.md). The word framing is in [the command stream page](../../software/opengl/gl-commands.md#word-framing) and the dispatch rule in [the geometry-token page](../ge11/geometry-tokens.md#how-the-host-interface-program-dispatches-a-token).

Also searched as: HQ token table, `token-routing.tsv`, `hq3_revB_HQ4.u`, host-interface program dispatch, FIFO class, `0x124400`, `0x120400`, `0x020400`.

## Sources and grades

- The six host-interface images and listings of the 6.5.0 base set (`hq3`, `hq3_DB`, `hq3_revB`, `hq3_revB_DB`, `hq3_revB_HQ4`, `hq3_revB_HQ4_DB`; hashes in [the microcode files page](../../software/ucode/microcode-files.md#loaded-files-base-set-hashes)) and the six geometry-engine programs that go with them. The Octane and Origin image `hq3_revB_HQ4` is the one the table quotes; the other five are compared.
- Kernel graphics objects (`mgras.a` members) of 6.5.22 and 6.5.30 for Octane (IP30) and Origin (IP27), of 6.5.0 and 6.5.22 for Indigo2 (IP28), read as disassembly, for the window addresses and FIFO levels.
- The OCTANE Graphics Architecture technical report ([board-facts.md](../mgras/board-facts.md), facts 25 to 26), for what the published text says the HQ4 does.
- No IRIX source was opened.

Grades. A word read from a shipped image or object is a **software expectation**: what the program does, not what the board does. A reasoned step is **inferred**. **Unknown** names the routes tried. The host-interface instruction set is not documented, so every statement about what an instruction does is inferred from where it sits. Nothing here is a measurement of a board.

## How the table is made

For token `t` the generator reads slot `t` (program words `2t` and `2t+1`), follows its jump, and walks the handler: through unconditional jumps, past conditional ones, one delay word after each jump (inferred from the slot layout), and stops at the first engine address, the first `op20`, `op6c` or `op6d` word, or a return. It counts the `mov rN -> d5.0 low=01` words on that path (words handed to the engine input), notes block moves (`low=08`), notes other moves into unit `d5` (tagged transfers), takes the first `op5a`, `op59` or `op5f` operand of 0x30 or more as the engine routine address, and names the module of that address from the engine program's own line table. Conditional jumps are counted, and the engine addresses behind them are listed apart (`alt_ge_addrs`).

Checks, all from the committed table:

| Check | Result | Grade |
|---|---|---|
| Tokens whose handler forwards a fixed number of words (no loop or block move) and whose payload size [HQ3.h](HQ3.h) gives | 109 of 111 forward exactly the payload in words. The two that do not are `0x08` and `0x38`, which send their words as tagged records ([vertex page](../ge11/vertex-token-path.md#tags)) | software expectation |
| Agreement of the six images on handler module, forwarded word count and engine module | all 257 tokens agree | software expectation |
| Engine address operands (`op5a`, `op59`, `op5f`) point inside the engine program | 207 tokens name an engine routine (197 distinct addresses); each address holds a program word and falls in a named module | software expectation |

## What each class means

| Class | Tokens | What the program does | Grade |
|---|---|---|---|
| halt | `0x5e`, `0x70`, `0xce` to `0xd1`, `0xe2`, `0xf5` to `0xf7` | Both slot words jump to themselves. No shipped client or kernel routine sends them. Same ten in all six images. | software expectation |
| vector | `0x00`, `0x02` | The slot is not what runs: the word is taken by a handler address the primitive and colour-mode handlers load. See the [vertex page](../ge11/vertex-token-path.md). | inferred |
| return | `0x01`, `0x05` | The first slot word is `op20`: the command ends at once. | inferred |
| hq | 29 tokens, below | Consumed by the HQ: no word goes to the engine input on the fall-through path. | inferred |
| ge | 214 tokens | Words and/or an engine routine address go to the engine; see the next table. | inferred |

The 29 `hq` tokens, and what the program does with each:

- `0x16` to `0x1f` (the ten begin tokens): install the primitive's vertex routine (`op52`) and set the primitive condition byte the second slot word carries; no word is sent to the engine. The vertex routines run once per vertex (see [vertex-vectors.tsv](vertex-vectors.tsv)), so the engine routines the primitive modules name, such as `0x8801` for triangles, are sent at vertex time, not at the begin token. The earlier page's module table, which attributed those addresses to the begin tokens, is corrected in the [geometry-token page](../ge11/geometry-tokens.md).
- `0x20` to `0x29` (the ten end tokens): reset the vertex vector to the default forwarder (`op52 0x941`). On a conditional path they send the engine a primitive-completion routine (`0x82ea` points, `0x83f0` lines, `0x8801` triangles, `0x88b6` triangle strips, `0x86b7` and `0x8719` fans, `0x872a` quads, `0x87df` quad strips, `0x85e2` polygons; `alt_ge_addrs`). Inferred: the condition is "vertices are pending".
- `0x11` (material): installs material-tracking vertex routines (the setters at `0xf08` to `0xfbd`), conditionally sends `0xafa6`.
- `0x36` (flush), `0xab`, `0xac`, `0xad`, `0xdc`, `0xf4`, `0xfa`, `0xfe`: end at once or after a conditional jump to the shared exit; no word reaches the engine on the path walked. What flush and the pass-through token `0xfe` do on the board is **unknown** (see Unknown below).

Where a handler ends on a jump to `0x8c6` or `0x8c2`, the shared exit is a ten-way conditional jump on the primitive in progress (jump words `0x8c6` to `0x8cf`, each with a per-primitive condition byte). 144 slots carry it as their second word. Inferred: after a state token inside `glBegin` and `glEnd` the HQ re-enters the open primitive's routine.

### The `ge` tokens by engine module

The engine module is named by the address the handler sends. Tokens whose handler sends words but no address are listed last.

| Engine module | Tokens |
|---|---|
| `attrib` | `0x0b`, `0x0c`, `0x4e`, `0x5f`, `0x64` to `0x6f`, `0x77` to `0x7b`, `0x96`, `0x97`, `0xa3`, `0xb4` to `0xb9`, `0xe4` |
| `miscl` | `0x2b` to `0x32`, `0x34`, `0x35`, `0x39`, `0x8b`, `0x8c`, `0x91` to `0x93`, `0xa1`, `0xa2`, `0xa4`, `0xd2`, `0xd3`, `0xd6`, `0xd7`, `0xe0`, `0xed` |
| `raster` | `0x3a` to `0x44`, `0x46`, `0x47`, `0x49`, `0x60`, `0x98`, `0x9a`, `0x9f`, `0xd9` |
| `texload` | `0x7c` to `0x7f`, `0x8d`, `0x95`, `0x99`, `0x9b`, `0x9c`, `0xe3`, `0xe9` to `0xec`, `0xf1` |
| `glmodes` | `0x33`, `0x48`, `0x56`, `0x72` to `0x74`, `0xa5` to `0xa7`, `0xdd`, `0xde` |
| `clear` | `0x15`, `0x4a` to `0x4c`, `0xba` to `0xbe`, `0xcc` |
| `lightsource`, `lightmodel`, `lightenables` | `0x12` to `0x14`, `0x4f` to `0x55`; `0x57` to `0x59`, `0xbf` to `0xc1`; `0x0d`, `0x0e`, `0x71`, `0xa0`, `0xc2`, `0xc3` |
| `select`, `feedback`, `getlight` | `0x61`, `0x62`, `0xc4` to `0xc7`, `0xc9`, `0xcb`; `0x5d`, `0xc8`, `0xca`, `0x100`; `0xee`, `0xef` |
| `ueval1D`, `ueval2D` | `0xa9`, `0xae`, `0xb0`, `0xb2`; `0xaa`, `0xaf`, `0xb1`, `0xb3` |
| `sync` | `0x37`, `0x8e`, `0x8f`, `0xe6`, `0xf2`, `0xf9` |
| `ctxMisc`, `ctxSave`, `ctxSaveRE`, `texrestore` | `0x8a`, `0xf3`, `0xfb`, `0xfc`, `0xff`; `0x04`; `0x9e`; `0x9d`, `0xd8` |
| `colormode`, `texgen`, `geometryattribute`, `glExt`, `matrixfunc`, `entry`, `err`, `ge` | `0x09`, `0x0a`, `0x0f`, `0x10`; `0x5a`, `0x5c`, `0x75`, `0x76`; `0x45`, `0x4d`, `0xa8`; `0xe7`, `0xe8`; `0x2a`; `0x38`; `0x63`; `0x06` |
| pixel-path modules `pipecontrol`, `copypixels`, `fastpix`, `uout`, `histogram`, `minmax` and the block loaders | `0x03`, `0x85`, `0x86`; `0x87`, `0x88`; `0x90`, `0x94`; `0xda`, `0xdb`, `0xe5`, `0xf0`; `0xd4`; `0xd5`; `0x80` to `0x84`, `0x89`, `0xcd` (`CRAMBlockLoad`, `CRAMBlockFetch`, `ERAMBlockLoad`, `ERAMBlockClear`, `ERAMBlockFetch`, `ERAMParamLoad`) |
| words only, no engine address | `0x07`, `0x08`, `0xdf` (tagged attribute records), `0x5b` (two words), `0xe1` (filler, two words), `0xf8` (one word), `0xfd` (count word and a block) |

32 `ge` tokens send an engine address and no word (counting only paths with no loop or block move): the routine reads state the engine already holds. The forwarded word counts and sources are in `fwd_words` and `fwd_sources` of the table (`r27` is the next payload word; `r28` the matrix words; `r21` a count word; `+blk` a block move; `+loop` a counted loop whose length the program takes from a register).

## Token names against engine modules

The `name` column of the table is the macro name in [HQ3.h](HQ3.h), which records the client or kernel routine that sends the token (software expectation). The `ge_module` column is the module the engine program's own line table puts the routine address in. They are different kinds of label and can read oddly side by side. Three that do:

- `0x82`, named `InitTables` in the header and `CFIFO_CMD_GE_TABLE_LOAD` in [registers.md](registers.md): its handler forwards payload words and a loop, then sends engine address `0x3b2b`, the first word of the `ERAMBlockLoad` module. The role agrees: a block load into engine memory.
- `0x100`, named for `__glMgrim_CopyPixels` and `__glMgrim_DrawPixels`: it sends `0x893c`, inside `feedback` (`0x88d8` to `0x8dd8`, which token `0x5d` enters at its first word). Inferred reading: in feedback render mode OpenGL returns a pixel token and a transformed raster position for a draw or copy of pixels, so the pixel calls reach the feedback code. That the handler does so only in feedback mode is not shown.
- `0xcc`, named `END_GENERIC`: it sends `0x5faa`, inside `clear`, the same address that token `0x15` (colour-buffer clear) sends. Why the end of a generic primitive and a clear share one engine routine is **unknown**; the name rests on the sending routine, the module on the address. A program-counter trace of a `0xcc` command in flight, or the engine listing's routine names, would settle which label describes the routine.

## What the handlers of `0x36` and `0xfe` hold

Read from the `hq3_revB_HQ4` image; what each instruction does on the board is inferred, as everywhere on this page.

- `0x36` (flush): slot word 0 jumps to `0x946`. The first word there is a conditional jump to the shared exit `0x8c6`, then a filler word, then at `0x948` the end-of-command word `0x200000` (`op20`). So with no primitive open the command ends there and no word reaches the engine; with one open it re-enters the primitive's routine through `0x8c6`. The block after it at `0x94b` (two moves of the payload register to unit `d5`, then an engine address `0x6636`) belongs to a path this walk does not enter; whether the end word lets the delay words run into it is unknown.
- `0xfe`: the slot is not a jump. Its words are `0x040000` and `0x200200`, the second an `op20` with the operand that `0x07`, `0x08`, `0xf4` and `0xfa` also carry as their second slot word. Nothing is forwarded, so the command is consumed and dropped by the program as far as the code shows. What `op04` does is unknown.

## Which tokens reach the raster engine

- **Through the engine.** Every register the engine program writes to the raster engine goes out as a store to the output window, so a token reaches the raster engine through the engine routine it names. `ge_module_windows` in the table counts the distinct window addresses the routine's module loads; [the stream page](../ge11/ge-to-re-stream.md) lists them with the raster register each matches. The modules that load register windows are `attrib`, `clear`, `copypixels`, `fastpix`, `miscl`, `raster`, `texload`, `sync`, the context modules and the triangle, line and point modules. So `0x15` (clear), `0x3a` to `0x44` (stencil, depth, blend and other mode tokens in `raster`), `0x7c` to `0x7f` (raster register records), `0x87` to `0x94` (pixel moves) and the matrix tokens that also set scissor and window registers reach the raster engine this way. **Inferred**: a window-address load is the evidence, not a trace of the store.
- **Not through the program.** A command above `0x100`, for example the one-word register write `0x00180004 | register << 8` and the `0x0019`, `0x001a` classes, has no slot: word `0x200` jumps into `hq3misc`, words `0x202` to `0x23f` jump to themselves and the next code is at `0x240`. The kernel sends such commands to set up the raster engine (register `0x16d`, header `0x00196d04`, for example). **Inferred**: they take a hardware path to the raster engine. Published support: the HQ4 provides "straight through, host-to-raster-engine pixel reads and writes" and "reformat PCI data into raster engine register formats" ([OCTANE technical report](../../references/documents/octane-technical-report.pdf), section 4.2.1, p. 4-7; established as the report's statement). Inline blocks (header bit 31) are the other candidate; what takes them is **unknown**.
- **Destinations other than the engine.** Handlers for the pixel-path, copy and draw tokens also move words into units `d2`, `d16`, `d21`, `d22` and (line end) `d24`: `0x80`, `0x8d`, `0x8e` and `0xcd` use `d2`; `0x80`, `0x82`, `0x89`, `0x8d`, `0x9d`, `0xcd` and `0xd8` use `d16`; `0x8d`, `0x90`, `0x9d`, `0xb8` and `0xd8` use `d22`. No shipped file names these units, so which one is the raster interface is **unknown**; the 6.5 context-save RAM names ([HQ3.h](HQ3.h): `reif_ctx`, `hag_ctx`, `hif_ctx`) suggest a raster interface, a host address generator and a host interface, but not which move goes where.

## The command FIFO

- **Depth: unknown.** No shipped binary or published source states the depth of the command FIFO. Bounds from software, all **software expectation** (that `+0x020008` holds the FIFO level is itself inferred from its use): the Octane and Origin start-up (MgrasInitHQ, 6.5.22 and 6.5.30, IP30 text `0x137c`, IP27 `0x1478`) programs the high-water mark 71 words, the low-water mark 20, delay 100 (command FIFO, board `+0x040000`, `+0x040008`, `+0x040010`) and 64, 16, 0 for the data FIFO (`+0x040020`, `+0x040028`, `+0x040030`). The Octane text-port start-up (MgrasTpInit, IP30 `mgras_tport.o` `0x4c` to `0x1d8`) reads the FIFO level (low byte of `+0x020008`) before each 64-bit store to the command window and stores only when the level is below 112: the FIFO holds at least 113 words. The Indigo2 start-up programs `36 - 2A` or `32 - 2A` with `A` a kernel global ([the Indigo2 page](../../software/kernel/indigo2-host-startup.md#fifo-levels-and-the-high-water-level)); its level field is seven bits and [HQ3.h](HQ3.h) records 0x7f as "wedged". The Octane diagnostic writes 0x28 and 0x14 instead ([thresholds from both programs](../../software/kernel/hq4-host-interface.md#fifo-thresholds)). What would settle the depth: a board or a model of the input FIFO driven past its mark.
- Routes tried for the depth: the six shipped `mgras.a` members, the IDE guide, the OCTANE technical report, the product guide and the hardware developer handbook text (searched for FIFO).

## Where the shipped code writes commands: 0x124400, 0x120400 and 0x020400

| Address | Who writes it, on which host | Grade |
|---|---|---|
| `+0x120400` | The IRIX kernel on Octane (IP30) and on Origin (IP27): 313 sites in the IP30 `mgras.a` archive and 320 in the IP27 one of 6.5.22 and 6.5.30 (MgrasStart, MgrasCtxsw, MgrasValidateBanks, MgrasInitRSS, __glMgrSaveRSS, __Mgr_ReturnMode and others), all stores or loads relative to this address | software expectation as a count of sites |
| `0x124400` | The Octane and Origin GL client (`libGLcore.so` for `IP27GR532`), in its own process mapping ([gl-commands.md](../../software/opengl/gl-commands.md#port-and-status-offsets); that client is not held here, so not re-read) | software expectation |
| `+0x020400` | No IRIX store or load. The kernel does build the address: IP30 `MgrasInitialize` forms `board + 0x020400` (`ori 0x400` at `0x1d60`, `or` at `0x1d6c`) and passes it to `gfx_flow_alloc`, so it names a flow-control region there; what that region does is unknown. The public OpenBSD `impact(4)` driver writes its "normal command FIFO" here. A scan of all six IP22, IP27, IP28 and IP30 `mgras.a` archives found no store or load at `0x020400`, `0x020404`, `0x120404` or `0x124400`; the same scan finds the `0x120400` sites above, and `0x070080` and `0x070084` on Indigo2 (304 and 284 in the two IP28 builds), so it can see such a site | software expectation for loads and stores (negative); the address build is software expectation |
| `+0x070080`, `+0x070084` and client `+0x074080` | Indigo2 (IP22 and IP28): the kernel and the client | software expectation |

The client address is the kernel's plus `0x4000` on both hosts: `0x124400 = 0x120400 + 0x4000` on Octane and Origin, `0x074080 = 0x070080 + 0x4000` on Indigo2. MgrasMapGfx (IP30 `mgras.o` `0x397c`, IP27 `0x3dcc`, IP28 `0x3890`) maps board regions to the process in 16 KiB pages, choosing one of three region sets by tests on the caller's records. On Octane and Origin the sets are: offsets `0x020000` for `0x4000`, `0x120000` for `0x4000` and `0x028000` for `0x8000` (the status page, the command page and the query-answer page); `0x020000` for `0x104000` (one run from the status page through the command page); and `0` for `0x124000`. On Indigo2 they are `0x070000` for `0x200` with `0x07c000` for `0x4000`; `0x060000` for `0x20000`; and `0` for `0x100000`. **Inferred**: the process sees board offset `x` at `x + 0x4000`, so the client and the kernel use one register, and the Octane page at `0x020000` is mapped too but unused by IRIX for commands. Why the board has both `0x020400` and `0x120400`, and whether they differ (flow control, privilege or byte order), is **unknown: no shipped binary or published specification decides it**; routes tried: the kernel and client store sites, the mapping routine, the OpenBSD register header and the Indigo2 groups, which put the public window at `0x070080`. The mapping base `0x4000` itself is unread: it is the return value of a kernel routine (ddv_getaddr) that is not in these objects.

## Reset values

- **Host-interface registers: unknown.** No shipped software reads one of these registers before its first write. The Indigo2 kernel and PROM write the configuration word and the GIO word right after pulsing the board reset line ([the Indigo2 page](../../software/kernel/indigo2-host-startup.md#reset-and-configuration-words)); the Octane and Origin start-up (MgrasInitHQ above) writes `0x108c` ORed with the engine-count argument to `+0x011000`, `0x765b900f` to `+0x011008`, all ones to `+0x011028`, `+0x011038`, `+0x011048` and `+0x011058`, `0x0011000f` to `+0x011030`, and 2 to `+0x060008`. These are values the driver programs, **not** reset values. What a register holds before that write would need a read-before-write, which no shipped code makes; the repository's grading rule counts a read after firmware start-up only as ruling values out.
- **State the program establishes at its reset entry: software expectation.** Word 0 jumps to `0x268`. That code loads pointer registers (`r6` with `0x24`, `r4` with `0x10`), stores four words to unit `d4`, issues ten `op5f` words numbered 1 to 10 and six `op59` words numbered `0x1f` to `0x24`, and jumps to `0x8fb` (the code the context-open token `0x06` also runs). `0x8fb` loads the three token vectors (`op52 0x941`, `op53 0x5ef`, `op54 0x944`), loads `0xffff` into `r5` and `r7`, and stores `r22` to sixteen `d4.0` slots in three passes (slots `0x01`, `0x11`, `0x21`, `0x81`, `0x91`, `0xb1`, `0xc1`, `0xd1` before `r4` is loaded with `0x3f80`, and `0x31`, `0x41`, `0x51`, `0x61`, `0x71`, `0xa1`, `0xe1` after it), then sends engine address `0x7b75`. The second-pass and third-pass blocks repeat the stores after `op00 0x0040`. Reading: default current colour, normal and texture-coordinate words; **inferred**, since `r22` is not written by any instruction and the instruction set is undocumented.

## The user status word: bits 0 and 1

`+0x020000` on Octane and `+0x070000` on Indigo2. Bit 1 is set when the pipe is idle and bit 0 when the HQ has run every command ([the HQ4 page](../../software/kernel/hq4-host-interface.md#status-bits-and-waits), [HQ3.h](HQ3.h)). **What clears them: unknown: no shipped binary or published specification decides it.** Routes tried:

- No kernel routine stores to the status word: the stores the scan finds near `+0x020000` are to `+0x020010` (the flags word: `0x100000` from MgrasValidateBanks and MgrasValidateClip) and to `+0x020018` (the flag-clear word: `0x10000` from MgrasRestoreTexData), and on Indigo2 to `+0x07000c` (its flag-clear word). A read-only status word is therefore **inferred**, with the bits set and cleared by hardware.
- The host-interface program has no instruction that is known to write the status word. 31 handlers contain `op00 0x8000`, among them the kernel's `0xf2`, `0xf3`, `0xfa` and `0xfc` and the lighting and display-list tokens; the word is not special to commands that wait on bit 0, so it is not the writer. The kernel's wait for bit 0 follows the write of the command word `0x0000f200`: its slot sends the engine routine `0x6e98` (in `sync`) from the delay word and ends with `op00 0x8000`; the engine routine stores a header-style word to the output window ([the stream page](../ge11/ge-to-re-stream.md#raw-packets-at-the-window-base)). **Inferred only**: bit 0 follows a command being accepted and then finished, and bit 1 follows all three engines idle. A trace of the status word while `0xf200` and a draw command are in flight would settle both.

## Unknown, and what would settle each

| Unknown | Routes tried | What would settle it |
|---|---|---|
| Command FIFO depth | kernel levels, FIFO field widths, published text | a model or board driven past the high-water mark |
| Which unit among `d2`, `d16`, `d21`, `d22`, `d24` is the raster interface | destination census over the image; context-save RAM names | the HQ unit map or a trace of one `0x8d` command |
| What `0xfe`, `0x36` and the end-of-command words (`op20`, `op6c`, `op6d`) do on the board, and whether `0x36` runs on into its block at `0x94b` | the handler words above, slot words, shared exit | a program-counter trace, or the host-interface instruction set |
| Why `0xcc` shares engine address `0x5faa` with the colour clear | the engine address and module of both tokens | a program-counter trace of `0xcc` or the engine program's routine names |
| Whether commands above `0x100` take a hardware path to the raster engine | slot table, kernel use, OCTANE report | a trace of one register write |
| What clears status bits 0 and 1 | stores in six kernel archives; every `op00` form | a status trace |
| Why `0x020400` and `0x120400` both exist | store scan, mapping routine, public driver | a bus capture of the two writes |
| Register reset values | kernel and PROM start-up | a read-before-write on a board |
