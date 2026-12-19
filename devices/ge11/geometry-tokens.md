# GE11 geometry tokens: the path from the host to the geometry engine

How a command the host writes to an IMPACT board reaches the GE11: who sends it, how the word is framed, how the host-interface program (HQ) picks a handler from the token number, what that handler forwards to the geometry engine, and what the engine's own program does with it. Written for a driver or a model that has to accept or produce the same traffic. The word catalogue is [gl-commands.md](../../software/opengl/gl-commands.md); the file formats and the load are [microcode-files.md](../../software/ucode/microcode-files.md) and [microcode-download.md](../../software/kernel/microcode-download.md); the instruction word is [program-format.md](program-format.md).

Also searched as: geometry tokens, command tokens, host-interface token dispatch, `hq3_revB_HQ4.u`, GE address, `0x124400`, `mgras_ge*.u`, token table.

## Sources and grades

- **Host-interface program.** `usr/gfx/ucode/hq3_revB_HQ4.bin` and its listing `MGRAS/hq3_revB_HQ4.u` (6.5.0 base set; SHA-256 `2c73fecd8563fa31ed34a73bf97367af5b9763a38dede8498b1e533a2944d075` and `2d35e2ec932937e3456bfb76da153cd84ed4b3bdddef67580f0b2f5baa95557c`). The six host-interface images share the slot structure (same self-jump slots, same count of jump slots); the HQ4 image is the one quoted.
- **Geometry-engine program.** `ge11_revB_HQ4.bin` and `MG/mgras_ge_revB_HQ4.u` (`ff465fb459d477bc81d135a72725522d3e7e0369a2fd1afe43311e6f6b0a8fb2`, `83d9bc68c0913463f0d6069c6169eddadebe5a757545450ca60844d8815bdc75`), listed with the field decoder of the sibling InfiniteReality notes, which reads the same 72-bit word ([GE11.h](GE11.h)). Module names are the bare names the shipped listing carries.
- **Senders.** The 6.5.0 `libGLcore.so` for `IP28GR432` (SHA-256 `eca0027567a5ae885ca2a996349ef838c07364c6c2e7535ba65076eb359a5c2e`) and the kernel members `mgras.o` and `mgras_init.o` (hashes in [microcode-files.md](../../software/ucode/microcode-files.md#sources-and-grades)).
- **IRIX source** was read only for the geometry engine's diagnostic: its test list and symbol names, used in [the README](README.md#where-the-chip-and-unit-names-come-from). Everything else here is a reading of shipped binaries or of this workspace's other pages.

Grades use the QEMU manual-page ratings: a fact read from a shipped binary is a **software expectation** (what the software and the shipped programs do, not a measurement of the board); a reasoned step is **inferred**; the rest is **unknown**. Nothing here is established, observed or an approximation. The host-interface program's instruction set is not documented: the instruction forms below are named from where they sit and are **inferred**.

## Summary

| Statement | Grade |
|---|---|
| The host writes a control word and then its payload words to the command FIFO ([framing](#framing)). | software expectation |
| The host-interface program dispatches on the command through two-word slots, slot `t` at program word `2 * t`, each a jump to the handler ([dispatch](#how-the-host-interface-program-dispatches-a-token)). | inferred: the slot contents and handler names fit every named token; no board trace |
| A handler forwards the payload words and then sends the geometry engine the address of one of its routines ([handler shape](#what-a-handler-does)). | inferred: 109 of 111 fixed-length handlers forward exactly the payload ([evidence](#what-a-handler-does)) |
| The engine program has no command table of its own; the next routine is the address the host-interface program sent ([engine side](#what-the-geometry-engine-does-with-an-address)). | inferred |
| The six `GE11_TOKEN_*` values in `GE11.h` are not host tokens of those names ([the six names](#the-six-names-in-ge11h)). | software expectation, negative |

## Who sends a token

- **The GL client.** `libGLcore.so` stores a control word and then the payload as 32-bit stores to the command port, one function per token (`__glMgrim_*`, `__glMgr*`). [HQ3.h](../hq3/HQ3.h) names 151 distinct token values, 146 of them with a payload size; [gl-commands.md](../../software/opengl/gl-commands.md#commands) has each command's header and payload.
- **The kernel.** `MgrasStart`, `MgrasCtxsw`, `MgrasEramRead`, `MgrasEramWrite` and the swap and texture routines store tokens through the command window (`0x120400` on an Octane, the user FIFO `0x070080` on an Indigo2). Their tokens are in [the kernel table](#kernel-tokens-and-the-geometry-engine-addresses-they-reach).
- **Nothing sends a token to the geometry engine directly.** The only path to the engine's program is through the host-interface program. The kernel's diagnostic-port stores ([load steps](../../software/ucode/microcode-files.md#load-sequence)) write the program and start the engine; they are not commands.

## Framing

The control word (bit 31 clear), as [HQ3.h](../hq3/HQ3.h) and `CFIFO_CTL` in [registers.toml](../hq3/registers.toml) record it:

| Bits | Field | Used by the program |
|---|---|---|
| 7:0 | payload byte count; the payload follows in whole 32-bit words | the number of words a handler forwards |
| 20:8 | command; handlers exist for `0x00` to `0x100` | selects the dispatch slot |
| 21 | sync | unknown: not read; settled by finding whether any handler or the formatter tests bit 21 of the control word in the host-interface listing, or by a board write with it set |
| 22 | set by the kernel | unknown: not read; settled the same way for bit 22 |
| 29:23 | convert (formatter control) | inferred: converts the payload before the program sees it |
| 30 | pad flag | inferred |

Example: `glViewport` stores `0x00003310` and then four words; command `0x33`, 16 payload bytes, convert 0. [gl-commands.md](../../software/opengl/gl-commands.md#word-framing) has the inline block and the 64-bit store rules. Whether the formatter converts before the program runs is not shown; the handlers forward words as they arrive.

## How the host-interface program dispatches a token

The image starts with a table of two-word slots: for token `t`, slot `t` is at word `2 * t` and holds a jump to the handler. The table covers tokens `0x00` to `0x100`; words `0x202` to `0x23f` are jump-to-self fill and code resumes at `0x240`. Software expectation for the layout, **inferred** that the board's sequencer jumps to word `2 * t` for command `t`:

- The IDE diagnostic's host-interface tests read the jump target of token `t` from word `2 * t` and wait for the program counter to reach it ([microcode-download.md](../../software/kernel/microcode-download.md#where-the-program-starts)).
- Of the 256 slots for tokens `0x00` to `0xff`, 248 hold a jump (opcode byte `0x80` to `0xbf`, target in the low 13 bits); the other eight (`0x01`, `0x05`, `0x07`, `0x08`, `0xad`, `0xf4`, `0xfa`, `0xfe`) hold a return word or a short run of other words. Ten of the 248 slots, for tokens `0x5e`, `0x70`, `0xce` to `0xd1`, `0xe2`, `0xf5`, `0xf6` and `0xf7`, jump to themselves, and their second word jumps to itself too: a halt. The same ten in all six images. No shipped client or kernel routine sends those tokens. Software expectation; counted from the committed [token table](../hq3/token-routing.tsv).
- Of the 151 token values [HQ3.h](../hq3/HQ3.h) names, 149 have a slot that jumps somewhere other than itself (`0x100` included); `0x05` and `0x08` hold other words. For the tokens that are handlers, the listing's line table puts the slot's jump target in the module that fits the token: all ten `BEGIN_*` tokens in `hq3pnts`, `hq3line`, `hq3tris`, `hq3quads` or `hq3polys`, the twelve matrix tokens in `hq3matrix`, the evaluator tokens in `hq3eval`, the selection tokens in `hq3select`, the return and query tokens (`__MGR_RETURN_MODE`, `GET_LIGHTFV`, `GET_MATERIALFV`, `SPIN_AND_RETURN`) in `hq3get`, the irisgl swap-mesh and colour tokens in `hq3irisgl`. A wrong offset rule would not do that.
- In the two HQ4 images, 144 slots have `0x88c8c6` (a jump to `0x8c6`, a shared exit) in their second word, and the ten `BEGIN_*` slots a jump to `0x8c2` with a per-primitive condition byte.

| Host-interface module | Tokens (slot jumps here) | Geometry-engine modules reached by the handlers' `op5a` |
|---|---|---|
| `hq3main` (10) | `0x00`, `0x8a`, `0xf2`, `0xf3`, `0xf8`, `0xf9`, `0xfb` to `0xfd`, `0xff` | `ctxMisc` |
| `hq3ctxsw` (2) | `0x02`, `0x04` | none |
| `hq3copypixels` (2) | `0x03`, `0x8e` | none |
| `hq3misc` (26) | `0x06`, `0x15`, `0x36`, `0x37`, `0x4a` to `0x4c`, `0x63`, `0x8c`, `0x93`, `0x96` to `0x98`, `0x9a`, `0x9d` to `0x9f`, `0xa4`, `0xcc`, `0xd8`, `0xe0`, `0xe1`, `0xe4`, `0xe6`, `0xed`, `0x100` | `texrestore`, `clear`, `miscl`, `attrib`, `raster`, `sync`, `ctxSaveRE`, `err`, `feedback` |
| `hq3modes` (64) | `0x09` to `0x10`, `0x3a` to `0x49`, `0x4d`, `0x4e`, `0x60`, `0x64` to `0x6f`, `0x72` to `0x74`, `0xa6` to `0xa8`, `0xb4` to `0xc3`, `0xd9`, `0xe7`, `0xe8` | `attrib`, `raster`, `glExt`, `lightenables`, `colormode`, `glmodes` |
| `hq3material`, `hq3light` (1, 17) | `0x11`; `0x12` to `0x14`, `0x4f` to `0x59`, `0x71`, `0xa0`, `0xa3` | `lightsource`, `lightenables`, `attrib`, `lightmodel`, `entry` |
| `hq3pnts`, `hq3line`, `hq3tris`, `hq3quads`, `hq3polys` | `0x16`, `0x20`, `0x38`; `0x17` to `0x19`, `0x21` to `0x23`; `0x1a` to `0x1c`, `0x24` to `0x26`; `0x1d`, `0x1e`, `0x27`, `0x28`; `0x1f`, `0x29` | `entry`, but not from the begin tokens: those send nothing, and the `entry` addresses sit in the per-vertex routines they install, in the end tokens' conditional paths and in the raster position (`0x38`); [the routing page](../hq3/token-routing.md#what-each-class-means) |
| `hq3matrix` (12) | `0x2a` to `0x35` | `miscl` (10), `matrixfunc`, `glmodes` |
| `hq3clip` (2) | `0x39`, `0xa5` | `miscl`, `glmodes` |
| `hq3texture` (27) | `0x5a` to `0x5c`, `0x5f`, `0x75` to `0x7f`, `0x95`, `0x99`, `0x9b`, `0x9c`, `0xe3`, `0xe5`, `0xe9` to `0xec`, `0xf0`, `0xf1` | `texload`, `attrib`, `texgen`, `uout` |
| `hq3select`, `hq3get` (11, 5) | `0x5d`, `0x61`, `0x62`, `0xc4` to `0xcb`; `0x8b`, `0xa1`, `0xa2`, `0xee`, `0xef` | `select`, `feedback`; `miscl`, `getlight` |
| `hq3pixelpath`, `hq3drawpixels` (24, 1) | `0x80` to `0x89`, `0x8f` to `0x92`, `0x94`, `0xcd`, `0xd2` to `0xd7`, `0xda`, `0xdb`; `0x8d` | `fastpix`, `uout`, `sync`, `texload` |
| `hq3eval` (10) | `0xa9` to `0xac`, `0xae` to `0xb3` | `ueval1D`, `ueval2D`, `uevalcoord`, `miscl` |
| `hq3irisgl` (4) | `0xdc` to `0xdf` | none |

Software expectation for the table: each token's slot is read from the image, its jump target is resolved to a module by the listing's line table, and each `op5a` address by the engine listing's line table.

**Tokens `0x00` to `0x08` are not dispatched like the rest.** Word 0 (token `0x00`) is the reset and initialisation entry (`0x838268`, a jump to `0x268`; [microcode-download.md](../../software/kernel/microcode-download.md#where-the-program-starts)); the slots of tokens `0x01` to `0x04` are a return word and jumps into the context-switch and copy-pixel code, token `0x05` is a return word and `0x06` a jump into `hq3misc`; tokens `0x07` and `0x08` have one `mov r22 -> d5.4` word and a return. Yet the client sends `glVertex*`, `glColor*`, `glNormal*` and `glTexCoord*` with command `0x00`, `0x02`, `0x07` and `0x08` ([attribute headers](../../software/opengl/gl-commands.md#attribute-headers)). Read since: tokens `0x00` and `0x02` run through two vector words that the primitive and colour-mode handlers load (`op52`, `op53`), and tokens `0x07` and `0x08` through their slots; the words reach the engine as tagged transfers. **Inferred**, with the evidence and the unknowns on [the vertex-path page](vertex-token-path.md); a program-counter trace, or a sequencer model, while a `glColor4f` and a `glVertex3f` are sent would settle it.

## What a handler does

A handler is a short run of program words. In the HQ4 image, a handler that takes `n` payload words has this shape:

| Words | Form | Reading |
|---|---|---|
| 1 to 2 | `nop`, `op04 0x0000` | the first words of a handler; roles unknown |
| `n` | `mov r27 -> d5.0` (`r28` for the matrix loads and frustum/ortho; `r4`, `r21`, `r8`, `r25` in a few) | forward one payload word from the data path to the engine's input (inferred) |
| 1 | `op5a <address>` | send the address of a geometry-engine routine (inferred) |
| 1 to 3 | `op59 0x0001`, `op02 0x0000` | unknown |
| 1 | `op20 0x0200` | the handler's last word; it ends many routines in the image |

A long payload uses a block form instead: `KERN_WINDOW` (`0xe4`, 60 bytes) is `op55 0x000f` (15) and one `mov r27 -> d5.0 low=08` at `0x95f` to `0x961`, then `op5a 0x5307` (`attrib`). 15 words is 60 bytes.

Worked examples, read in `hq3_revB_HQ4.bin` with `ge11_revB_HQ4.bin`. HQ addresses are program words; GE addresses are engine-program words. The other images place the same handlers elsewhere: in the base `hq3.bin` (with `ge11.bin`) the viewport slot `0x066` jumps to `0x881` and its `op5a` names `0xc43d`, matrix mode `0x054` to `0x88b` (`0x9402`), load matrix `0x056` to `0x82b` (`0x65c2`) and clip plane `0x14a` to `0xab9` (`0xc3de`). A reader must use one image's pair throughout.

| Command | Header the client stores | Slot | Handler | Forwarded | Engine routine |
|---|---|---|---|---|---|
| `0x2a` matrix mode | `0x00002a04`, 1 word | `0x054`, jump to `0x89f` | `0x89f` to `0x8a5` | 1 (`0x8a1`) | `0x92d6`, `matrixfunc`; the first operand read is at `0x92d9` |
| `0x33` viewport | `0x00003310`, 4 words | `0x066`, jump to `0x895` | `0x895` to `0x89e` | 4 (`0x897` to `0x89a`) | `0xc311`, `glmodes`; operand reads at `0xc311`, `0xc313`, `0xc315`, `0xc317` (operands 0 to 3) |
| `0x2b` load matrix | `0x00002b40`, 16 words | `0x056`, jump to `0x83f` | `0x83f` to `0x854` | 16 (`0x841` to `0x850`, through `r28`) | `0x65c2`, `miscl` |
| `0xa5` clip plane | `0x0000a514`, 5 words | `0x14a`, jump to `0xacd` | in `hq3clip` | 5 | `0xc2b2`, `glmodes`; 5 operands |
| `0xb0` clean-up 1D | `0x0000b030` (command and size from HQ3.h), 12 words | `0x160`, jump to `0xa38` | in `hq3eval` | 12 | `0x0053`, the first word of `ueval1D` |

Evidence that a handler forwards its payload and then names an engine routine:

1. The regenerated token table ([routing page](../hq3/token-routing.md#how-the-table-is-made), `tools/impact-routing.py`, HQ4 image): of the 111 tokens whose handler forwards a fixed number of words (no loop or block move) and whose payload size [HQ3.h](../hq3/HQ3.h) gives, 109 forward exactly the payload in words. The two that do not are `0x08` and `0x38`, which send tagged records. An earlier hand count over the 104 sized tokens whose handler reaches an `op5a`, in both the HQ4 and the base images, found 98 whose first block of `mov ... -> d5.0` words equals the payload size; its six exceptions were `0x11` material (24 bytes), `0x38` raster position (16), `0x9d` DMA set-up (16), `0xa1` spin-and-return (4), `0xe4` window clip (60; the block form above) and `0x36` flush (0 bytes, 2 words forwarded). Five of those six have a loop or block move, which the generator leaves out of its 111, and `0x38` is the tagged record, so the two counts agree on which tokens forward exactly their payload; the hand count is not regenerated by the committed tools.
2. The `op5a` operand is an instruction address inside the engine program in all 234 uses (190 distinct); the `0x082` handler's `op59` operand is one too. The modules are the engine program's state, attribute, lighting, evaluator, texture and primitive-entry modules (table above); the evaluator and map-grid tokens reach `ueval1D`, `ueval2D` and `uevalcoord`, three of them at the modules' first words (`0x53`, `0x18b`, `0x39b`).
3. For the 104 tokens of the earlier hand count, the engine routine reads the same number of operand words as the payload (highest `A = 0x1f` offset read, plus one, over the routine's first 120 words, stopping at the end-of-command wait) in 66 for the HQ4 pair and 67 for the base pair. That count misses operands read after a branch; the viewport row is one match. Like the hand count in item 1 it is not regenerated by the committed tools.
4. In the engine program, command words are read as source `A = 0x1f` with a word offset `D = k` ([GE11.h](GE11.h)).

`op5a` is the form the token handlers use. Two other forms carry engine addresses in the context-switch code: `op5f` with `0x7a14` and `0x7a63` (`ctxSave`) and `0x6e98` (`sync`), and `op59` with `0x6e80` (`sync`), `0x94dd` (`select`) and, in the `0x8c` handler, `0x633f` (`miscl`). The roles of `op59 0x0001`, `op02` and `op20 0x0200` are **unknown**.

## Table load and two texture tokens

Three handlers resolved with each image's own engine listing (line table of the matching `mgras_ge*.u`), six image pairs. Software expectation for the words; the module is the listing's own name for the routine.

| Token | Handler address in the two HQ4 images (in the other four) | Forwarded | Engine address and module |
|---|---|---|---|
| `0x082` table load (client routine `InitTables`) | `0x1161` in `hq3pixelpath` (`0x114d`) | five descriptor words, then the data words in a loop | `0x3b2b`, `ERAMBlockLoad` (`0x3b46` in the `_DB` engines), reached by `op59` |
| `0x05f` second texture-mode word | `0xd68` in `hq3texture` (`0xd54`) | one word | `0x5386`, `attrib` (`0x5384` in the `_DB` engines), `op5a` |
| `0x0eb` | `0xdd9` in `hq3texture` (`0xdc5`) | one word | `0x4f4e`, `texload` (`0x4f4d` in the `_DB` engines), `op5a` |

The `0x082` handler starts with the shared conditional jump to `0x8c6` and two preface words, forwards the words in the order above with `mov r27 -> d5.0`, ends with `op59` naming the engine routine, `op02` and `op20 0x0200`, and has no instruction after its loop that reads the stream, so it does not consume the zero word the client writes after each load. What the `0x05f` routine (`attrib`) does with its operand is read in [the visual, texture and context words page](../../software/opengl/visual-texture-and-context-words.md#the-second-texture-mode-word-0x5f-and-the-base-word-0xeb): it parks the word unchanged at engine data word `0xf0`. `texload` writes the `0x0eb` operand to two raster-engine registers, `texture_base` and `texture_loader_base_block`, through address registers loaded with their output-window addresses (**software expectation** for the stores, **inferred** that the value is the operand; the same page). Senders and operands, read since: the kernel sends `0x0eb` (`_MgrasWriteTexBase`, the context's texture base block) and the client sends `0x05f` (a float or `0x000e0100`); see [the visual, texture and context words](../../software/opengl/visual-texture-and-context-words.md#the-second-texture-mode-word-0x5f-and-the-base-word-0xeb).

## What the geometry engine does with an address

- **No command table in the engine program.** A search of the engine program for a 512-slot table matching the 90 nonzero words of `mgras_geif.u`, at strides 1 to 4, finds none. The host-interface program carries 190 distinct engine addresses as `op5a` operands, so the token-to-routine map is in the host-interface image, not in the engine and not in `mgras_geif.u` (nine of the 190 are `mgras_geif.u` entries).
- **Engine start and wait.** The program begins at word 0: two no-op words, a sequencing word, then at word 3 a transfer to `bootinit` at `0x2702` that ends in an indirect transfer. Words `0x0c` to `0x47` then load address registers and clear staging words, and word `0x4a` is `0x77f1c007c8bcf80000`, a relative transfer to itself. Software expectation for the words; **inferred** that the wait at `0x4a` is the idle state between commands.
- **End of command.** The same wait word occurs 114 times in the HQ4 program, at the ends of handlers. In the sibling InfiniteReality program the same word is the end-of-command transfer, whose target the dispatch hardware supplies as the next command's address (sibling notes, commit `285af2fc4ba5`). **Inferred** to hold here: the engine takes the address the host-interface program last sent. 96 of the 190 distinct addresses reach a group-31 transfer within 400 words.
- **Operands.** A routine reads command words as `A = 0x1f` with offset `D = k`. The viewport routine at `0xc311` reads offsets 0 to 3, one per forwarded word. Software expectation.
- **What `mgras_geif.u` is.** 90 addresses, of which 9 are `op5a` targets. The engine's `entry`, `glmodes` and `ge` modules load many of them as immediates (for example `0xd05` and `0xcef` in `entry`), which fits internal pipeline-stage addresses held in registers. Its reader is **unknown**: no shipped file loads it.

## Kernel tokens and the geometry-engine addresses they reach

The kernel stores these through the command window; the handler is the slot at word `2 * token`. All **inferred** from the slot and handler words; the tokens' roles are [HQ3.h](../hq3/HQ3.h)'s and [gl-commands.md](../../software/opengl/gl-commands.md#kernel-context-image-and-eviction)'s.

| Token | Sent by | Handler | Forwarded | Engine address |
|---|---|---|---|---|
| `0xff` | `MgrasStart`, engine count byte, before the stall bit is cleared | `0x24f`: `mov r27 -> d5.0`, `op5a`, `op02`, `op20` | 1 | `0x7928`, `ctxMisc`: reads one operand; an external-memory store word with immediate `0x5b1` at `0x7931` |
| `0x8c` | `MgrasStart`, raster-engine count shifted right by one; the client's context opener | `0x9ec`: `mov r27 -> d5.0`, `op59 0x633f`, `op02`, `op20` | 1 | `op59` names `0x633f` (`miscl`) |
| `0xfd` | `MgrasEramWrite`: word count, then the data | `0x240`: `mov r21 -> d5.0`, `mov r27 -> d5.0 low=08`, `op20` | 1 plus the block | none sent; the launch is `0xfb` |
| `0xfb` | `MgrasEramWrite`: address and count, per 900-word chunk | `0x255`: `mov r8 -> d5.0`, `op5a`, `mov r25 -> d4.0`, `mov r25 -> d8.0`, `op02`, `op20` | 1 plus two through other registers | `0x78a4`, `ctxMisc`: a transfer to `0x1016` in `umemove` |
| `0xfc` | `MgrasEramRead`: address and count | `0x25b`: `mov r27 -> d5.0`, `op5a`, `op00`, `op20` | 1 | `0x7880`, `ctxMisc` |
| `0xfa` | `MgrasEramWrite`: end of one engine's set | `0x1f4` (slot): `op00 0x8000`, `op20` | 0 | none sent |
| `0xf3` | no kernel sender found | `0x264`: `mov r27 -> d5.0`, `op5a`, `op00`, `op20` | 1 | `0x7826`, `ctxMisc` |
| `0xf4` | `MgrasCtxsw` after switching to the kernel's own context | `0x1e8` (slot): `op42 0x00ca`, `op20` | 0 | none sent |
| `0x37` | `MgrasSchedSwapBuf` | `0xa00`: `op5a`, then two conditional jumps to themselves | 0 | `0x6e19`, the first word of `sync` |

The `0x00008c04` and `0x0000ff04` words that `MgrasStart` stores before it clears the stall bit are the first command words the freshly loaded program sees. The `0x0000ff04` store is built by a shift in the object code (`0x3fc1 << 34`, 6.5.0 `MgrasStart` `0x232c`; the 6.5.30 Octane object does the same at `0x2134`), so [gl-commands.md](../../software/opengl/gl-commands.md#commands) found no literal `0x0000ff04`: the kernel does send it, with the engine count byte. Which engine answers the second `0xfc`, `0xfd` or `0xfb` of a two-engine board is chosen by the host-interface program or the hardware, not by any word the kernel sends ([GE11.h](GE11.h) note); the slot words add nothing to that.

## The six names in GE11.h

`GE11.h` names six protocol tokens. Reading the senders shows that five of the six values are host commands that shipped software does send, but for other purposes than the header's labels; none is a primitive delimiter. The real primitive begin and end tokens are `0x16` to `0x29` ([gl-commands.md](../../software/opengl/gl-commands.md#primitives)); a vertex is the attribute command `0x00`, its format in the control word's high bits. Sender counts are immediate loads of the header word in the disassembly (software expectation).

- `GE11_TOKEN_BGNLINE` (0xE9): **Software expectation**: the save-texture-mode command, not a begin-line token: `libGLcore.so` stores the header `0x0000e910` with 16 payload bytes at 0xdabf42c, and nothing else in the client or kernel sends the value.

- `GE11_TOKEN_LINEVERTEX` (0xE8): **Software expectation**: a one-word state command, not a line-vertex token: `__glMgrim_Enable` and `__glMgrim_Disable` store `0x0000e804` at six sites, the first at 0xda9bdb0, on the branch for enumerant `0x2a01`. **Inferred** from that pairing: a polygon-offset enable.

- `GE11_TOKEN_ENDLINE` (0xE7): **Software expectation**: polygon offset, not an end-line token: `libGLcore.so` stores the header `0x0000e70c` with three payload words at four sites, the first at 0xda77990; a fifth immediate load at 0xda79f44 is only a comparison in the display-list interpreter.

- `GE11_TOKEN_BGNTRIS` (0xE6): **Unknown: no shipped software or published source depends on it as a begin-triangles token.** No sender of command `0xE6` is in the client or the kernel objects read. Routes tried: the constant scans listed after this list.

- `GE11_TOKEN_TRISVERTEX` (0xE5): **Software expectation**: texture read-back set-up, not a triangle-vertex token: the client stores `0x0000e50c` (12 payload bytes: a row count, a format word and a fixed third word) at five sites, the first at 0xdac2744, and the kernel's `mgras_tex_io.o` at address 0x1480 in the 6.5.0 IP28 build.

- `GE11_TOKEN_ENDTRIS` (0xE4): **Software expectation**: the kernel's window clip packet (60 payload bytes), not an end-triangles token: `MgrasValidateClip` in `mgras.o` builds the header by a shift at address 0x38e0 in the 6.5.0 IP28 build, so no literal `0xe43c` exists.

The scans for `0xE6`: the client's immediates for `0xe3xx` to `0xeaxx` (with `0xe70c`, `0xe804`, `0xe910` and `0xe50c` found as positive controls), the same scan of every 6.5.0 and 6.5.30 kernel member, and a scan for headers built by a shift as the kernel builds `0x0000ff04`, which found only `0xe43c`. They are scans of constants, not a read of every routine.

All sender sites, from the disassembly of `libGLcore.so` (6.5.0, `IP28GR432`) and of the 6.5.0 IP28 and 6.5.30 IP30 members of `mgras.a`:

| Command | Header | Object and addresses |
|---|---|---|
| `0xE9` | `0x0000e910` | `libGLcore.so`: `0xdabf42c` |
| `0xE8` | `0x0000e804` | `libGLcore.so`, in `__glMgrim_Enable` and `__glMgrim_Disable`: `0xda9bdb0`, `0xda9c0c8`, `0xda9c38c`, `0xda9db2c`, `0xda9dec8`, `0xda9e1c0` |
| `0xE7` | `0x0000e70c` | `libGLcore.so` stores: `0xda77990`, `0xda77a24`, `0xda7f2a4`, `0xda7f310`; comparison in `__glMgr_InterpretDL`: `0xda79f44` |
| `0xE5` | `0x0000e50c` | `libGLcore.so`: `0xdac2744`, `0xdb20194`, `0xdb3f1fc`, `0xdb3f21c`, `0xdb3f23c`; `mgras_tex_io.o`: IP28 text `0x1480`, IP30 text `0x135c` |
| `0xE4` | `0x0000e43c`, built as `0x390f << 2` in the high word of a 64-bit store | `MgrasValidateClip` in `mgras.o`: IP28 text `0x38e0` (routine `0x353c`), IP30 text `0x3668` (routine `0x3364`) |
| `0xE6` | none found | none |

Dispatch slots and handlers for the six commands in the host-interface image (`hq3_revB_HQ4.bin`):

| Command | Dispatch slot (HQ word) | Handler module | What the handler does |
|---|---|---|---|
| `0xE4` | `0x1c8` | `hq3misc` at `0x95e` | the block form above (`op55 0x000f`), then `op5a 0x5307` (`attrib`) |
| `0xE5` | `0x1ca` | `hq3texture` | forwards its words, then `op5a` |
| `0xE6` | `0x1cc` | `hq3misc` | forwards two words, then `op5a 0x6e2d` (`sync`); no shipped sender |
| `0xE7` | `0x1ce` | `hq3modes` | state handler |
| `0xE8` | `0x1d0` | `hq3modes` | state handler |
| `0xE9` | `0x1d2` | `hq3texture` | forwards its words |

`GE11.h` also names twelve `GE11_CMD_*` values (`0xC0` to `0xC5`, `0xC8` to `0xCB`, `0xD0`, `0xD1`) as matrix, viewport, light and clip commands. The token table does not bear those names out (software expectation): the viewport is `0x33` and the clip plane `0xa5`; `0xc4`, `0xc5`, `0xc9` and `0xcb` are selection and render-mode tokens in `hq3select`, `0xc8` and `0xca` reach `feedback`; `0xc0` to `0xc3` are light-model and colour-material state in `hq3modes`; and `0xd0` and `0xd1` are halt slots that no shipped software sends.

Inside the engine program, immediates `0xe1` to `0xeb` in the `ge` module (`0x8161` to `0x818d`) are control-memory addresses of stores (`r95 = 4`, `C = 0x1e`), not token values; the same run uses `0xe2` and `0xe3`, which `GE11.h` does not name. Whether any host-interface-to-engine or engine-to-raster word has the header's meaning for these values is unknown; the names stay in `GE11.h`, marked there as not matching the host commands. Only `0xE6` has no sender at all.

## What the token path accepts after a microcode load

Summary of what this page and [microcode-download.md](../../software/kernel/microcode-download.md) show for the loaded pair (engine program, then host-interface program, then the stall bit cleared). All **inferred** from the shipped images and the senders; none is a board trace.

- **Accepted.** A control word whose command field (bits 20:8) is `0x00` to `0x100`, with its payload in whole words as the byte count in bits 7:0 says. Of the 256 slots for `0x00` to `0xff`, 238 jump to a handler of their own (ten more jump to themselves and eight hold other words, [above](#how-the-host-interface-program-dispatches-a-token)); slot `0x100` jumps too. The handler forwards exactly the payload words in 109 of the 111 fixed-length sized tokens, and most then name one engine routine ([evidence](#what-a-handler-does)).
- **Not accepted in any useful way.** The ten tokens `0x5e`, `0x70`, `0xce` to `0xd1`, `0xe2`, `0xf5`, `0xf6` and `0xf7` halt the sequencer (both slot words jump to themselves). No shipped software sends them. The six `GE11_TOKEN_*` names in the header are not host tokens of those names ([above](#the-six-names-in-ge11h)).
- **First commands after the start.** The kernel's `0x0000ff04` (engine count byte) and then `0x00008c04` (raster-engine count), one payload word each ([kernel table](#kernel-tokens-and-the-geometry-engine-addresses-they-reach)).
- **Above `0x100`.** Word `0x200` is token `0x100`'s own slot (it jumps to `hq3misc`). Words `0x202` to `0x23f`, where slots for `0x101` to `0x11f` would sit, jump to themselves, and code resumes at `0x240`. Whether a command field above `0x100` is dispatched through those words is unknown.
- **Token 0.** Unknown: whether a header with command `0x00` dispatches to program word 0 (the reset entry, `0x838268`) or runs through the vertex-path vectors; it would be settled by one read of the sequencer's counter after sending that token on a board ([vertex-path page](vertex-token-path.md)).
- **Beyond the dispatch table.** What each engine routine accepts as operands is only known by count (the viewport routine reads offsets 0 to 3); the operand arithmetic is not decoded.

## What the geometry program does for each class of GL command

Class-level roles. The basis is the engine module each handler names (table above), the module names, and the public description of the engine: the OCTANE Technical Report (printed p. 4-7, section 4.2.2, and section 4.4.13, printed pp. 4-18 and 4-19) says the GE11 handles matrix manipulation, coordinate transformation, lighting, clipping, culling and the 3D-to-2D conversion, plus image processing (convolutions, colour look-ups, histograms), and that colour tables are implemented in GE11 microcode; the HQ4 text (p. 4-7) says the host interface parses the stream into primitives, tracks attributes and updates the engines, and balances load across engines by command FIFO fill. **Inferred**: a module name and a handler's forwarding are the evidence, not the arithmetic of the routine.

| Class (tokens, handler module) | Engine modules | What the engine does (inferred) |
|---|---|---|
| Matrix mode, load, multiply, push, pop, frustum, ortho (`0x2a` to `0x35`, `hq3matrix`) | `matrixfunc`, `miscl`, `glmodes` | holds the matrix stacks and the transformed-vertex matrix; `0x2b` forwards 16 words |
| Viewport, clip planes, window clip (`0x33`, `0xa5`, `0xe4`, `hq3clip`, `hq3misc`) | `glmodes`, `attrib` | state for clipping and the viewport transform; the clip planes forward 5 words each |
| Lights, materials, light model (`0x11` to `0x14`, `0x4f` to `0x59`, `hq3light`, `hq3material`) | `lightsource`, `lightenables`, `lightmodel`, `entry` | lighting state; the per-vertex lighting runs in the primitive routines |
| Vertex, colour, normal, texture coordinate, begin and end (`0x00`, `0x02`, `0x07`, `0x08`, `0x16` to `0x29`) | `entry`, per-primitive modules (`point`, `triflatz`, `trirgbz` and the line and polygon routines) | transform, light, clip and assemble primitives, then send raster set-up values to the raster engine as the stream in [ge-to-re-stream.md](ge-to-re-stream.md) |
| Texture state and generation (`0x5a` to `0x5c`, `0x5f`, `0x75` to `0x7f`, `hq3texture`) | `texgen`, `texload`, `attrib`, `uout` | texture coordinate generation and texture load set-up |
| Evaluators and map grids (`0xa9` to `0xb3`, `hq3eval`) | `ueval1D`, `ueval2D`, `uevalcoord` | polynomial and grid evaluation into vertices |
| Pixel paths and pixel texture (`0x80` to `0x92`, `0xd2` to `0xdb`, `hq3pixelpath`) | `fastpix`, `uout`, `zoom`, `copypixels` | convert and zoom pixel data and feed the raster engine; imaging operations (convolution, colour tables, histogram, minmax) run in the engine's microcode with state in its external memory ([HQ3.h](../hq3/HQ3.h)) |
| Selection, feedback, queries (`0x5d`, `0x61`, `0x62`, `0xc4` to `0xcb`, `0x8b`, `0xa1`, `0xa2`, `0xee`, `0xef`) | `select`, `selectmods`, `feedback`, `miscl`, `getlight` | build hit and feedback records and answer state queries ([results page below](#which-results-the-geometry-engine-produces-for-the-guest)) |
| Context switch, save and restore (`0x02`, `0x04` in `hq3ctxsw`; `0xf2`, `0xf3`, `0xf8`, `0xf9`, `0xfb` to `0xfd`, `0xff` in `hq3main`) | `ctxSave`, `ctxSaveRE`, `ctxRestore`, `ctxMisc` | save and restore engine and raster context |
| Swap and synchronisation (`0x37`, `hq3misc`) | `sync` | wait for the pipeline, then continue |

Unknown: what each routine computes (its arithmetic and operand order), and which classes the engine handles by itself rather than by passing the operands through. It would be settled by decoding the engine instruction semantics, or by a trace of the engine's input and output FIFOs for a single command ([program-format.md](program-format.md)). The question of what an emulator may skip belongs to the emulator, not to this repository.

## Which results the geometry engine produces for the guest

Everything the guest reads back from the board that depends on geometry-engine state comes through one path: the guest sends a query token (`0xa2` for a word read, `0xa1` for a current attribute), the host interface hands the address to the engine routine in `miscl`, and the answer appears at `0x028004` with flag `0x020010` bit 17 set ([gl-commands.md](../../software/opengl/gl-commands.md#queries-fences-and-transfers)). By routine, in the `IP28GR432` client, the guest-visible results that the engine produces are:

- `glGet*` state, clip planes, lights and materials, the current colour, normal, texture coordinate and edge flag, `glIsEnabled` (the 151-site table in the page above);
- selection hit records (`select`, `selectmods`) and feedback records (`feedback`), read back by `__glMgrGetSelectData` and `__glMgrGetFeedbackData` through the same query ([client-selection-feedback.md](../../software/opengl/client-selection-feedback.md));
- minmax results (`__glMgrim_GetMinmaxEXT` reads entry 118) and the clip-box and colour-matrix state, with histogram and colour-table state held in the engine's external memory (HQ3.h);
- the kernel's finish: `__Mgr_ReturnMode` with the literal `0x1fa` and arguments 1 and 1, then a poll of the raster subsystem's idle bit.

Not produced by the engine: pixel read-back data (read from the raster side through the data port and the DMA path, [gl-commands.md](../../software/opengl/gl-commands.md#pixel-images)), the write fence (`0x000e0400`, class `0x000e`, which the host interface itself answers by setting flag bit 16; whether it waits for the engine to drain is unknown), and the pipe-idle status bit 1 (its source is unknown). **Inferred** from the senders, the routing and the engine modules named; no board trace separates the engine's answers from the host interface's relay of them. It would be settled by a trace of the engine's output FIFO and the answer word for one `glGetFloatv` and one selection hit.

## Unknown, and what would settle each

| Unknown | What would settle it |
|---|---|
| Whether tokens `0x00` and `0x02` really run through the `op52` and `op53` vectors, and which token the `op54` vector serves | A sequencer trace, or a model that reproduces the host-interface program, while those tokens are sent ([vertex-path page](vertex-token-path.md#unknown-and-what-would-settle-each)). |
| What `mov rN -> d5.0` and `op5a` do on the board; why the matrix loads use `r28` | The host-interface chip's instruction set, or a trace of the engine's command input while one viewport command is sent. |
| What `op59`, `op02`, `op20 0x0200` and the shared exit at `0x8c6` do | The same. |
| Whether the engine's end-of-command wait takes the address the host-interface program sent, as the sibling notes show for the sibling's program | The same trace. |
| What `mgras_geif.u` is for | A reader in a shipped binary, or the assembler's own documentation; none is held. |
| What the second engine of a two-engine board answers | A two-engine board or a model, with the kernel's `0xfc` and `0xfb` traffic. |
| Whether commands above `0x100` are dispatched through slots | Words `0x202` to `0x23f` jump to themselves (word `0x200` is token `0x100`'s slot) and code resumes at `0x240`; a program-counter trace after a command above `0x100` is sent would settle it. |
