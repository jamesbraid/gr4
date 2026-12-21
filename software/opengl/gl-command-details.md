# MGRAS GL client: per-call details, draw-buffer words and state words

What the IRIX 6.5.30 OpenGL client for the SI (`IP27GR532` `libGLcore.so`, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`, 3,567,976 bytes, dynamic symbols only) writes
for individual calls, beyond the token table in [the GL command stream](gl-commands.md). This page adds the
arithmetic each emitter applies, the draw-buffer triples, the per-capability token map, the pixel-transfer program
routines, the geometry-engine state words the client queries and the open items. The pixel read and copy sequences
are in [client pixel read](client-pixel-read.md).

Also searched as: `__glMgrim_*` emitters, `glDrawBuffer` words `0x490c`, `__glMgrasDrawBuffer`, swaptmesh token
`0xdc00`, pixel program routines `0x1f44` `0x352d`, `glPixelZoom` on IMPACT, `GL_IGLOO_COLORNORMAL_SGIX`, IRIS GL
colour after normal, `0x00010200`, LMC_COLOR, GE state word addresses, `GetBoardInfo` queries, SI OpenGL command
catalogue.

## Grades and sources

Every fact is read from the listing of that library and shows what the client sends, not what the board does with
it. **Software expectation** here means the listing (or a captured stream decoded against it) shows the word or the
arithmetic; **inferred** means a reading that another reading survives; **unknown** says what would settle it.
Addresses are in the client object. Rows marked "model run" come from an emulator running the stock client: they
show what the client sends, never what a board does.

## Reaching the port and the status words

- Every emitter forms the command port as process address `0x00124400` (`lui 0x12` plus `0x4400`) and stores 32-bit
  words with `sw` or `swc1`. A decoded model-run stream shows the same stores at aperture offset `0x120400`, so the
  pipe aperture sits at process address `0x4000` (inferred from the two offsets). **Software expectation** for the port.
- Status and flag words are reached through the current context block at fixed process address `0x1010`: at
  `+0x9f90` it holds the aperture base. The client reads `base + 0x020010` (HQ flags), writes `base + 0x020018`
  (flag clear), polls `base + 0x020000` (HQ status) and `base + 0x020200` (DMA status) and reads the query answer
  at `base + 0x028004`. **Software expectation** (`__Mgr_ReturnMode` `0xd990d10`, `__glMgrWaitForDMAWrite` `0xd9c2a20`,
  `__glMgrim_Finish` `0xd95e7c0`, `__glMgrWaitForDMARead` `0xd9c2fe0`).
- The client uses 32-bit stores only. The kernel mixes widths on the same port: a 64-bit store contributes two
  stream words, high word first (the kernel's bank validation pushes header `0x00009808` in the high word and the
  first payload word in the low word, then the second payload word with a 32-bit store). **Software expectation.**
- Query protocol, by the client (`0xd990d10`, 124 callers, and the kernel's copy): clear flag `0x20000` through
  `0x020018`; write `0x0000a20c` and three ints; poll `0x020010` bit 17; read `0x028004` (poll routine `0xd9917e0`).
  The poll reads `0x020010` six times back to back, then loops without bound around an indirect call with argument
  zero (a yield, inferred) and one more read per pass. **Software expectation.** Which answer each index expects is
  unknown (see below). A client whose queries all answer zero still creates contexts and draws: the answers for the
  matrix indices `0x3a` to `0x49` and `0x2a0` do not block context creation (model-run observation).
- Fence `0x000e0400` then poll `0x020010` bit 16; DMA-read fence `0x000e0100` then poll `0x020200 & 0x1eff == 0`.
  **Software expectation** as words; which DMA-status bits the mask names is unknown.
- A client killed in the middle of a packet leaves the kernel's per-slot parser open: a new context in the same slot
  lost its first words until the kernel's context-switch image marked its first delivery. See
  [the kernel context image](gl-commands.md#kernel-context-image-and-eviction).

## Per-call arithmetic the client applies

| Call | What the client does to its arguments | Where | Grade |
| --- | --- | --- | --- |
| `glClearDepth(d)` | clamps `d` to [0, 1], multiplies by the double `16777215.0` and truncates to an integer (token `0x0000bc04`); the constants are in the object's data at `gp - 0x3a08` and `gp - 0x3a00` (gp is `0xdadd098`) | `0xd980b10` | software expectation |
| `glClearIndex(c)` | takes `trunc(c * 16.0) & ((m << 4) | 0xf)` times `0.0625`, where `m` is the index mask at context `+0x7840`: the index to four fraction bits, masked to the index width (token `0x0000bd04`) | `0xd980ba0`, constants at file offsets `0x1d940c`, `0x1d9410` | software expectation |
| `glIndexMask(mask)` | sends `mask & m` | `0xd95e9d0` | software expectation |
| `glClearColor` | clamps each of four floats to [0, 1] | `0xd980970` | software expectation |
| `glClearStencil(s)` | `s` masked to the visual's stencil bits (context `+0xcb0`) | `0xd980c40` | software expectation |
| `glScissor(x, y, w, h)` | sends `x`, `w - 1`, `y`, `h - 1`; a negative size is the client's error and sends nothing | `0xd97c260` | software expectation |
| `glViewport(x, y, w, h)` | sends `x`, `y`, `min(w, max)`, `min(h, max)`, `max` a context field | `0xd97d050` | software expectation |
| `glAlphaFunc(f, ref)` | sends `f - 0x200` and `trunc(clamp(ref) * 4095.0 + 0.5)` sign-extended from 16 bits, a 12-bit fraction; the query `0x2cc` reads it back from bits 14:3 | `0xd95ea40` | software expectation |
| `glStencilFunc` | sends `func - 0x200`, the reference clamped to [0, 255] and the mask unchanged | `0xd95eec0` | software expectation |
| `glStencilOp` | maps KEEP 0, ZERO 1, REPLACE 2, INCR 3, DECR 4, INVERT 5; the query path maps them back the same way | `0xd95ef80` (map `0xd95f074`-`0xd95f1b4`), `0xd993294`-`0xd9932e4` | software expectation |
| `glLogicOp(op)` | sends `op - 0x1500` | `0xd95ee20` | software expectation |
| `glColorMask` | one word, red bit 0, green 1, blue 2, alpha 3 | `0xd95e8e0` | software expectation |
| `glLineStipple(factor, pattern)` | sends the factor clamped to [1, 256] less 1 and the pattern with its 16 bits reversed; the queries `0xc46` and `0xc47` undo both | `0xd960010` | software expectation |
| `glLineWidth`, `glPointSize` | a value not above 0 is the client's `GL_INVALID_VALUE` and sends nothing | `0xd9601f0`, `0xd9603f0` | software expectation |
| `glCullFace(mode)` | sends the enumerant as passed; the client accepts `0x404` to `0x408`, so `GL_LEFT` and `GL_RIGHT` reach the port too; every context setup sends `GL_BACK` | `0xd95f260` | software expectation |
| `glFrontFace(dir)` | only `GL_CW` (`0x900`) and `GL_CCW` (`0x901`); anything else raises error `0x500` and sends nothing; every context setup sends `0x901` | `0xd9544b0` | software expectation |
| `glEnable(GL_CULL_FACE)` | token `0x7200`, bit `0x1000` of the context word at `+0x700` set; the disable (`0x7300`) is written only while the bit is set; a host-culled `glDrawArrays` writes `0x7300` first, so a client that culls on the host turns the board's culling off | `0xd97e300`, `0xd980360`, `0xd9e39a0`, `0xd9e3bc0` | software expectation |
| `glFogfv` | colour `0x0000b410` four floats; start, end, density `0x0000b504`, `0x0000b604`, `0x0000b704` one float (a negative density is the client's error); index and mode `0x0000b804`, `0x0000b904` truncated to integer, the mode only for `GL_EXP`, `GL_EXP2`, `GL_LINEAR` | `0xd9614c0` | software expectation |
| `glClipPlane` | the plane enumerant and four doubles converted to float, not transformed | `0xd97c310` | software expectation |
| `glBlendEquationEXT` | accepts `GL_LOGIC_OP`, `GL_FUNC_ADD`, `GL_MIN`, `GL_MAX`, `GL_FUNC_SUBTRACT`, `GL_FUNC_REVERSE_SUBTRACT` | `0xd95eb20` | software expectation |
| `glPolygonOffsetEXT(factor, bias)`, `glPolygonOffset(factor, units)` | `0x0000e70c` with factor, bias or units, then a third word, 1.0 for the EXT call and 1.1 for the core call; the third word's meaning is unknown | `0xd9619a0`, `0xd961a10` | software expectation |
| `glClear(mask)` | for each set bit: `0x1500` (colour; skipped when the draw buffer is none), `0x4c00` (stencil, only when context byte `+0xc9a` is set), `0x4a00` (depth, only when `+0xc99` is set); the accumulation clear is done in the client and sends no token | `0xd9e3560` | software expectation |
| `glFlush` | `0x00003600`, then the client sets HQ flag `0x100000` through `0x020010` | `0xd95e740` | software expectation |
| `glFinish` | a query through the `__Mgr_ReturnMode` family, then poll HQ status `0x020000` bit 1; the query index was not read | `0xd95e7c0` | software expectation for the poll; the index is unknown |
| `glMapGrid1f`, `glMapGrid2f`, `glClearAccum` | `0x0000ae10`, `0x0000af20`, `0x0000bb10`; MapGrid sends `n`, `u1`, `u2` and the step | `0xd990410`, `0xd9905d0`, `0xd980a40` | software expectation |
| `glOrtho`, `glFrustum` | `0x00003518`, `0x00003418` and the six arguments as floats in order (read from a captured stream, not the listing) | | software expectation |

## The per-capability token map

`glEnable` and `glDisable` (`__glMgrim_Enable` `0xd97d970`, `__glMgrim_Disable` `0xd97f710`) reach each capability
through a compare tree on the enumerant. A token with a one-or-zero word is sent with 1 by the enable and 0 by
the disable unless the row says otherwise. **Software expectation** (each store walked in the listing).

| Capability | Token and word | Notes |
| --- | --- | --- |
| `GL_ALPHA_TEST` | `0x00006404` | |
| `GL_BLEND` | `0x00006504` | |
| `GL_DEPTH_TEST` | `0x00006604` | the enable sends 1 only when context byte `+0xc99` (the visual has depth) is set |
| `GL_DITHER` | `0x00006704`, 3 or 0 | every context setup sends 3 |
| `GL_FOG` | `0x00006804` | |
| `GL_LINE_SMOOTH` | `0x00006904` | the enable first reads `GL_LINE_WIDTH` and compares it with 1.0 |
| `GL_LINE_STIPPLE` | `0x00006a04` | |
| `GL_COLOR_LOGIC_OP`, `GL_INDEX_LOGIC_OP` | `0x00006b04` | one token; the colour enable sends it when context byte `+0xc94` is set, the index enable when it is clear (that `+0xc94` marks an RGBA context is inferred) |
| `GL_POINT_SMOOTH` | `0x00006c04` | the enable first reads `GL_POINT_SIZE` |
| `GL_POLYGON_STIPPLE` | `0x00006d04` | |
| `GL_SCISSOR_TEST` | `0x00006e04` | |
| `GL_STENCIL_TEST` | `0x00006f04` | |
| `GL_CLIP_PLANE0` to `5` | `0x0000a604` enable, `0x0000a704` disable, each with the enumerant | |
| `GL_POLYGON_OFFSET_FILL`, `_LINE`, `_POINT` | `0x0000e804` with the context's word at `+0x10000 - 0x606c`, bit 0, 1 or 2 set or cleared | |
| `GL_POLYGON_SMOOTH` | none: context flags only | |

Other capabilities (texture, convolution, histogram and further imaging) take other paths through the same tree
that were not read: unknown, settled by reading the rest of the compare tree.

## Lighting, light-model and per-fragment state words, and the queries that read them back

Read from the client listing and from decoded model-run streams (what the client sends; the board's use of each word is
**inferred** from the OpenGL specification). Grammar is **software expectation** unless a row says otherwise.

| Word or query | What it carries | Where it comes from |
| --- | --- | --- |
| `0x00000d00`, `0x00000e00` | `glEnable` and `glDisable(GL_LIGHTING)`, no payload | `__glMgrim_Enable` sets bit `0x40` of its flags word and `__glMgrEnableLighting` (`0xd9543a0`) writes `0x0d00` while that bit is set; `__glMgrDisableLighting` (`0xd9543d0`) writes `0x0e00`, as does `__glMgrSetSoftHardwareState` (`0xd9dfbfc`) as a header. The listing's other `0x0e00` words are payloads of `0x000c0004` headers |
| `0x00007104`, `0x0000a004` | enable and disable of light `i`, the word being the capability less `GL_LIGHT0` | `0xd97de60` passes `cap - 0x4000` to `__glMgrEnableLightSource` (`0xd97d950`), which writes `0x7104` and it; `0xd97fc28` to `__glMgrDisableLightSource` (`0xd97f6f0`) for `0xa004`. A word of 8 or more is outside the eight lights |
| `0x0000a304` | `GL_NORMALIZE`, 1 to enable and 0 to disable | `0xd97e1cc` and `0xd97ff54`. `GL_RESCALE_NORMAL` is `GL_INVALID_ENUM` to this client and sends nothing |
| `0x1214`, `0x1314`, `0x1414`, `0x4f14`, `0x5010`, `0x5108`, `0x5208`, `0x5308`, `0x5408`, `0x5508` | `glLightfv`: ambient, diffuse, specular, position, spot direction, exponent, cutoff and the three attenuations | packet headers read from the client; that the position is taken through the modelview current at the packet and the spot direction through its upper-left 3 x 3 is the specification's rule (inferred) |
| `0x0000570c`, `0x00005804`, `0x00005904` | `glLightModel`: ambient red, green and blue (alpha is not sent), local viewer, two-sided | |
| `0x00001118` | `glMaterialfv` for the faces named; `GL_AMBIENT_AND_DIFFUSE` sets both | |
| `0x0000bf04`, `0x0000c004`, `0x0000c104`; `0x0000c200`, `0x0000c300` | `glColorMaterial` face and parameter, and its enable and disable | |
| `0x00005604` | `glFrontFace`; it decides which faces culling affects and which colour two-sided lighting gives a polygon | |
| `0x00007200`, `0x00007300`, `0x00007404` | enable and disable of culling, and `glCullFace` (the client lets `GL_LEFT` through, which has no meaning here) | |
| `0x0000ef08`, `0x0000ee08` with queries `0x3ba` to `0x3bd` | `glGetLightfv` and `glGetMaterialfv`: the packet names the light or face and the parameter, and the four queries answer that parameter's floats | indices software expectation; that the board keeps one place for the answer is inferred |
| queries `0x55e` to `0x560`, `0xc1a`, `0xc1b`, `0x56b`, `0x56c` | the light-model ambient's red, green and blue, local viewer, two-sided, and the colour-material parameter and face | indices software expectation, answers inferred |
| queries `0x83`, `0x922`, `0x923` | the modelview, projection and texture stack depths as `base + 16 (depth - 1)`, with bases `0x925`, `0xb25` and `0xb45`, which the client subtracts before shifting right by 4 and adding 1 | arithmetic and bases software expectation; that the word is an address in the engine's stack is inferred |
| queries `0x286`, `0x288`, `0x2c6`, `0x2c8`, `0x2ca`, `0x2cc` | raster-state words: `0x286` has the polygon stipple, line stipple and fog enables in bits 0, 5 and 17; `0x288` the dither, stencil and alpha-test enables in bits 0, 4 and 6 and the logic op less `GL_CLEAR` in bits 29:26; `0x2c6` the stencil function, the three operations as `0x420c` numbers them and the reference; `0x2c8` the stencil value and write masks; `0x2ca` the depth function in bits 2:0 and the write mask as bits 27:4 all set; `0x2cc` the alpha function and the reference as the 12-bit fraction `0x3e08` sends. Index `0x3`, `glIsEnabled`'s second fog read, answers 0 | client decoding software expectation; that the board answers the state the client last set is inferred. The bits no query reads keep the setup value's |
| query `0x32b` | `GL_COLOR_WRITEMASK` and `GL_INDEX_WRITEMASK`: the index mask in a colour-index context, `glColorMask`'s channels in the bits `0x3b04` sends in RGBA mode | client decoding at `0xd992858` and `0xd9959f4`; one word for both is inferred |
| queries `0xc24` to `0xc28` | scissor box as x, y, x + width - 1 and y + height - 1, and the enable | `__glMgrDoGet` returns the last two answers less the first two plus 1 as the width and height (`0xd994f1c` to `0xd994f5c`); answering the width there instead shrank a flight-simulator demo's scissor by 255 columns on every read-back |
| queries `0xc4a` to `0xc4d`, `0xbce` to `0xbd6` | blend enable, factors and equation; fog colour, start, end, density, index and mode, with `0x286` bit 17 for the enable | |
| queries `0xc3d` to `0xc40`, `0xc17`, `0xc18`, `0xc30`, `0xc46`, `0xc47` | the line width, point size and stipple query set, with `0x286` bits 0 and 5 | |
| queries `0xc12`, `0xc13` | the depth clear value in the 24-bit units `0xbc04` sends, which the client divides by 16777215.0, and the index clear value as a float | client decoding software expectation |
| `0x0000ec10` with `0xc52`, `0xc78`, `0x194` and a value of 1 to `0x1d` or `0x1f` | the context setup's 32 detail-texture table writes (`mgrTM_Init`, `0xd999454`); any other `0xec10` is a texture-table write by the application | words software expectation; texturing is out of scope here |

What each lighting word does at the vertex is the specification's rule (**inferred**): emission, the light model's ambient and,
for each enabled light, its ambient, diffuse and specular terms with attenuation, the spot factor and the local or infinite
viewer, clamped to [0, 1], alpha the diffuse alpha; the normal goes through the inverse transpose of the modelview's upper-left
3 x 3 and is made unit length while `GL_NORMALIZE` is on, `GL_COLOR_MATERIAL` feeds the material, and with `0x5904` on the back
material and reversed normal give a back colour that a back-facing triangle takes, facing following `0x5604`. Where the client
computes the lit colour and where the board does is **unknown**; **settled by** a capture of a lit primitive's vertex colour
words against the unlit stream.

## Draw-buffer words

`__glMgrasDrawBuffer` (`0xd95f810`) sends `0x0000490c` and three words for the enumerant, in one of three variants.
The variants are read from the listing, with the stereo variant's jump table read from the `.got` word at file
offset `0x1d5140` (table at `0xdacc18c`). **Software expectation** for the triples. That context bytes `+0xc97` and `+0xc96`
are the visual's stereo and double-buffer flags, and `+0xcbc` the bits per colour component, is **inferred** from
which enumerants each variant accepts; nothing in the library stores them, so the GLX context-creation path sets
them.

| Variant | `GL_FRONT` | `GL_BACK` | Others |
| --- | --- | --- | --- |
| `+0xc97` set (stereo) | `(5, 0xa, 1)` | `(0xa, 5, 1)` | `FRONT_LEFT (4, 8, 0)`, `FRONT_RIGHT (1, 2, 0)`, `BACK_LEFT (8, 4, 0)`, `BACK_RIGHT (2, 1, 0)`, `LEFT (0xc, 0xc, 1)`, `RIGHT (3, 3, 1)`, `FRONT_AND_BACK (0xf, 0xf, 3)`, `AUX0 (1, 1, 0)`; else `(0, 0, 0)` |
| `+0xc96` set (double), `+0xcbc` below 8 | `(1, 2, 0)`, or `(0x48, 0x48, 1)` when `+0xce4` is set | `(2, 1, 0)`, or `(0x48, 0x48, 1)` when `+0xce4` is set | `FRONT_AND_BACK (3, 3, 1)`, or `(0x43, 0x43, 1)` when `+0xce4` is set; `AUX0 (1, 1, 0)` |
| `+0xc96` set, `+0xcbc` 8 or more | `(1, 4, 0)`, or `(0x48, 4, 0)` when `+0xce4` is set | `(4, 1, 0)`, or `(4, 0x48, 1)` when `+0xce4` is set | `FRONT_AND_BACK (5, 5, 1)`; `AUX0 (1, 1, 0)` |
| neither (single) | `(1, 1, 0)`, or `(0x48, 0x48, 1)` when `+0xce4` is set | not traced | `AUX0 (1, 1, 0)`; else `(0, 0, 0)` |

Context setups captured in a model run: a single-buffered visual sends `0xed08` with `0xb69, 0x404` then `(1, 1, 0)`;
a double-buffered one sends `0xed08` with `0xb69, 0x405` then `(2, 1, 0)` (`0x404` and `0x405` are `GL_FRONT` and
`GL_BACK`). The `(4, 1, 0)` triple is sent only by the deep variant, which is how a deep double-buffered visual on
SSI (8/8/8/8 and 12/12/12 double-buffered visuals the SI's X server does not offer) shows in a stream.
Each of bits 0 to 3 behaves as one colour-buffer slot (**inferred** from all three variants); bit 2 has no fixed
front or back meaning, since the stereo variant sends it as `FRONT_LEFT`. Which slot is displayed is decided by
swap and scanout, unknown until traced.

**Overlay (`+0xce4` and word-0 bit 6), inferred.** A context made on an overlay visual sends first word `0x48` and
draws index-1 lines after `glClear` with clear index 0 (SceneViewer's Open Inventor logo overlay, 80 by 80
viewport; ivview and pointblank also send `0x48`). SI's `glxinfo` lists level-1 8-bit colour-index visuals (`0x23`,
`0x24`). That `+0xce4` marks the overlay context and bit 6 names the overlay planes is inferred from those
observations; what bits 3:0 add beside bit 6 is unknown. Settled by a hardware capture of an overlay draw, or the
GLX context-creation code that writes `+0xce4`. An overlay window's indices appear through its own colour map only
while the X server has it installed: with the pointer elsewhere the server points the window's overlay display ID
at the default overlay map (XMAP overlay mode `0xc1`, map 24, entry 1 black), and with the pointer over it loads the
map into map 26 (entries 1 and 2 written `0x66007f00` and `0x1f0f1f00`) and switches the mode to `0xd1` (model-run observation of the server's writes; the boards' servers
differ in install policy).

## Begin and end emitters

`glBegin(mode)` (`__glMgrim_Begin` `0xd9726e0`) validates, sets the in-primitive flag at `0x1018` and calls a per-mode
routine through a table at context offset `0x2f34` (resolved from the object's `.got`; table initialiser
`0xd950030`). Each routine writes one zero-length token and installs the matching `glEnd` routine
(`__glMgrim_End` `0xd972820`), which writes one zero-length token and restores the default. **Software expectation.**

| Mode | Begin token | End token | Emitters (begin, end) |
| --- | --- | --- | --- |
| `GL_POINTS` | `0x00001600` | `0x00002000` | `0xd9722f0`, `0xd9724d0` |
| `GL_LINES` | `0x00001700` | `0x00002100` | `0xd972320`, `0xd972500` |
| `GL_LINE_STRIP` | `0x00001800` | `0x00002200` | `0xd972350`, `0xd972530` |
| `GL_LINE_LOOP` | `0x00001900` | `0x00002300` | `0xd972380`, `0xd972560` |
| `GL_TRIANGLES` | `0x00001a00` | `0x00002400` | `0xd9723b0`, `0xd972590` |
| `GL_TRIANGLE_STRIP` | `0x00001b00` | `0x00002500` | `0xd9723e0`, `0xd9725c0` |
| `GL_TRIANGLE_FAN` | `0x00001c00` | `0x00002600` | `0xd972410`, `0xd9725f0` |
| `GL_QUADS` | `0x00001d00` | `0x00002700` | `0xd972440`, `0xd972620` |
| `GL_QUAD_STRIP` | `0x00001e00` | `0x00002800` | `0xd972470`, `0xd972650` |
| `GL_POLYGON` | `0x00001f00` | `0x00002900` | `0xd9724a0`, `0xd972680` |

Attribute emitters in the same object: `glVertex2f/3f/4f` `0xdac8970`, `0xdac8a78`, `0xdac8bb8`; `glVertex3s`
`0xdac8b08`; `glColor3f` `0xdac7a5c`, `glColor4f` `0xdac7d0c`, `glColor3ub` `0xdac7b44`, `glColor3b` `0xdac79a0`,
`glColor3s` `0xdac7aec`, `glColor3us` `0xdac7bfc`; `glIndexf` `0xdac7f30`, `glIndexi` `0xdac7f5c`, `glIndexs`
`0xdac7f90`, `glIndexd` `0xdac7efc`; `glNormal3f` `0xdac808c`; `glTexCoord2f` `0xdac85fc` (`2fv` `0xdac8618`, one
64-bit store, s first), `glTexCoord3i` `0xdac874c`, `glTexCoord4f` `0xdac8844`; `glRasterPos2i` `0xdac81e8`, `3i`
`0xdac82fc`. Non-pixel emitters: `glBitmap` `0xd9c1b70` (display-list form `0xd9c1e70`), `__glMgrInitCI` `0xd94e830`,
`__glMgrInitRGB` `0xd973620`, `__glMgrasSet` `0xd9a1700` and `__glMgrasWrite` `0xd9a15f0` (flushed by `0xd9a1560`),
`__glMgrasSetData` `0xd95f5c0`, `__glMgrasEatData` `0xd97c180`, `__glMgr_WriteDMAHQSetup` `0xd9c2b10`,
`__glMgr_WriteDMAGESetup` `0xd9c2f80`, `__glMgrInitPixelStateCRAM` `0xd9bf030`, `__glMgrInitPixelStateERAM`
`0xd9bf260`, `__glMgrSendPixels` `0xd9665c0`, `__glMgrInitHostToRSS` `0xd9641b0`.

## Primitives: the swap-triangle-mesh token

Inside `GL_TRIANGLE_STRIP` the client can write a zero-length token `0x0000dc00` (IRIS GL `swaptmesh`). The routine
(`0xd9e36d0` to `0xd9e3734`) first tests a context byte at `+0x9258`. With it set the client keeps the mesh itself
(it exchanges two vertex pointers at `+0x31c4` and `+0x31c8` and flips a replacement pointer at `+0x2ee4`) and
sends nothing; with it clear it writes `0xdc00` and leaves the exchange to the board. A capture of a mesh program
holds 1,518 of them, 23 to a 156-vertex strip, one every 5 to 11 vertices. **Software expectation** for the routine, the
token and where it falls. **Inferred** meaning, from the client's own exchange: the mesh keeps three vertices, the
oldest `a`, the middle `b`, the newest `c`; a vertex normally replaces `a`, giving the strip triangle `b c n`; after
a swap it replaces `b`, giving `a c n`, so a run of swaps makes a fan around `a`; two swaps between vertices cancel.
Facing of a swapped triangle is **unknown**; a real SI's pixels for a strip with a swap under `GL_CULL_FACE` or
two-sided lighting would settle it. A twenty-first begin routine at `0xd9726b0` writes `0x0000cc00`; its caller was
not found and its use is unknown.

## Vertex attribute headers

Between `glBegin` and `glEnd` (and for the raster position) an attribute is one header plus the components as
written, with no conversion by the client. The attribute table is in [gl-commands.md](gl-commands.md#attribute-headers);
this is the reading of the class bits. **Inferred** from the table: bits 15:13 give the component count (0 four,
1 three, 2 two), bits 12:8 the source type (`0x00` float, `0x12` double, `0x18` int, `0x19` short, `0x14` unsigned
int, `0x15` unsigned short, `0x1c` int as colour, `0x1d` short as colour) and bit 7 marks byte-sized components.
Payload length is the 8-bit byte length rounded up to whole words, `(len + 3) / 4`: three bytes arrive packed in one
word, three shorts in two words (the first two in one word, the third in the high half of the second). **Software expectation**
as emitted for `glColor3ub`, `glColor3b`, `glVertex3s`, `glColor3s` and `glColor3us`; a captured stream with
such a header would confirm the round-up on the wire (the retained trace had none).

Packed colour bytes are in component order from bit 31 down: red 31:24, green 23:16, blue 15:8 and, for
`glColor4ub`, alpha 7:0. **Software expectation** for red, green and blue from a colour-bar program's words `0x87878700`,
`0x87870000`, `0x00878700`, `0x00870000`, `0x87008700`, `0x87000000`, which are white, yellow, cyan, green, magenta
and red at `0x87` only in that order; alpha in bits 7:0 follows, and a constant `0x00000060` read as black with
alpha `0x60` is consistent with it but does not settle it.

`glIndexs` sends the 16 bits of the short in bits 31:16 of one word (`0xdac7f90`); signedness is inferred from the
class. `glIndexub` as shipped stores its header twice and never the byte (`0xdac8ca4`). `glNormal3f` uses class 0
(`0x0000070c`), unlike `glVertex3f`.

## Bitmaps

Small `glBitmap` images (`__glMgrim_Bitmap` `0xd9c1b70`; display-list form `__glMgrRenderBitmap` `0xd9c1e70`): `0x00009420`,
flags, width, height as ints, floats `xo`, `yo`, `xm`, `ym`, an int `n` (the image length in words,
`ceil(ceil(w / 8) * h / 4)`), then an inline data block `0x80000000 | n * 4 | (bits & 3) << 22` with `n` words (`n + 1`
when the offset is not zero) copied in order, then a zero word when the number of words sent is odd. **Software expectation**:
the words and order, the block header and word count and the pad (after an odd length on the aligned path
`0xd9c1e3c`-`0xd9c1e50`, after an even one on the offset path `0xd9c1d00`-`0xd9c1d14`). The client takes this path only
in render mode, with the unpack swap, least-significant-first, row length, skip rows and skip pixels all zero, the field
at `+0x4b4` equal to 1 (inferred to be the alignment) and `n` at most 512; the 94 bitmaps of a system monitor
program all take it, with flags `0x1800f`, width 16, height 1 or 2 and one data word. The flags word is
`((8 - ceil(w / 8) % 8) % 8) << 14 | 0xf`; the meaning of bits 16:14 and 3:0 is unknown. Rows are `ceil(w / 8)` bytes,
bottom row first, most significant bit leftmost, first byte in bits 31:24 of its word: byte order software expectation
(`__glMgr_PushPixels` stores memory words, big-endian); row and bit order inferred from the OpenGL rules with the
unpack defaults the path requires. The raster position then moves by `(xm, ym)` on the board (inferred: the client
does not move its own copy on this path). An empty image sends `0x0000d608` with `xm` and `ym`
(`__glMgrUpdateRasterPos` `0xd9c9040`). Large images or other unpack state take `0x00009114` (flags, with the
least-significant-first flag as bit 17), rows through `0x9008` with `0x7c08` records and then `0x00009208` with `xm`
and `ym` (`func_d9c1530`): headers software expectation, meaning not read.

## Pixel-transfer programs and zoom

The client builds a program for the geometry engine from routines, loads each routine's parameters into engine memory
and sends the image; see the steps in [gl-commands.md](gl-commands.md#pixel-images). The routine addresses are
engine addresses as the client passes them. Seen programs (**software expectation** as words; that each is the program for
its format at default pixel-transfer state is inferred from which programs drew which images):

| Image | Program words at `0x13b` (routine / parameter address) |
| --- | --- |
| four unsigned bytes a pixel | `0x1f44/0`, `0x3e65/0xd91`, `0x156a/0x1b4`, `0x352d/0xdf3` |
| `GL_RGB` unsigned bytes | `0x1f44/0`, `0x1655/0xd91`, `0x3e65/0x1d6`, `0x156a/0x1b4`, `0x352d/0xdf3` |
| colour indices | `0x1a3e/0`, `0x352d/0x1d6` |

Function of each routine, from reading the shipped engine program listing (see [GE11.h](../../devices/ge11/GE11.h)), checked against traces of one call at a time (**inferred**; the
functions come from routine boundaries and from what the traced parameters do):

| Routine | Function | Parameters |
| --- | --- | --- |
| `0x1f44` | integer to float | one scale: 1/255 unsigned bytes, 2/255 signed bytes (then a bias), 1/65535, 2/65535, 2^-31; the element type is at engine memory `0xdbb`: 0 signed byte, 1 unsigned byte, 2 signed short, 3 unsigned short, 4 32-bit |
| `0x1865` | shift and add | a signed shift (left when positive) and an integer add: index shift and offset |
| `0x1a3e` | mask | AND mask: `0x1ff` for stencil, the map size less one for colour indices |
| `0x1e3e` | scale and bias | twelve (bias, scale) pairs cycling with the component's place in the row |
| `0x1655` | expand | which components the host format has (0 A, 1 B, 2 G, 3 R, 4 L, 5 LA, 6 RGB, 7 one index copied to all four), with fill values for the rest |
| `0x3874` | unpack | packed types: element size, then per-field scales, masks and right shifts |
| `0x1ac4` | lookup table | pixel maps: cycle length, table id, table offsets; each table word holds two 16-bit results, the high half for the first component of a pair |
| `0x156a` | clamp | clamp to [0, 1], then scale by twelve cycling output scales: 255, 127, 65535, 2^32 - 1, or a table's size less one |
| `0x399a` | compress | texture loads only: pick the internal format's components out of RGBA (0 A, 1 R, 2 R and A, 4 RGB) |
| `0x24d7`, `0x25a0` | bitmap to float, bitmap to integer | one bit a pixel, most significant first, to 0.0 or 1.0 (integer on colour-index visuals) |
| `0x3e65` | colour matrix | identity passes data through; the client always includes it in an RGBA program |
| `0x3663`, `0x3715`, `0x374a` | y zoom | repeat or drop rows; word 4 is 1/zoom |
| `0x3ef5` | x zoom | replicate for zooms above 1; the raster engine does the exact fraction |
| `0x352d` | hand-off to the raster engine | always last |

Routines work one row at a time in batches of 24 components. A program whose first routine is not a converter takes
32-bit elements as floats. The output goes to the raster engine in the transfer mode's component type, clamped;
colour and stencil indices keep their low bits. Read-side transfers run no engine program: the 6.5.22 client applies
no pixel transfer to `glReadPixels` (scales, biases and maps are ignored) and packs packed types on the CPU
(**inferred**; a read under a non-default red scale would confirm it for 6.5.30).

Destination box and zoom, as the client sends them (model run of a probe drawing a 4 by 3 RGBA image at raster
position 8.5, 8.5, **software expectation** as words): the words at `0xe34` hold the zoomed destination from the raster
position, corners in the order the image runs; the word at `0xe38` has the destination rows in its high half and the
source width in its low half (8 at zoom 1.5, which is not the width: unknown); `0x192` is `1 / |y zoom|` and
`0x191` stayed 0.

| `glPixelZoom` | Box at `0xe34` | `0xe38` | `0x192` | Ending routine | `0x8d20` word 0 | Image |
| --- | --- | --- | --- | --- | --- | --- |
| 1, 1 | 0,0 to 3,2 | `0x30004` | 1.0 | `0x352d` | 12 | 3 inline rows |
| 2, 2 | 0,0 to 7,5 | `0x60004` | 0.5 | `0x3663` | 4 | one DMA row of 48 bytes |
| 3, 1 | 0,0 to 11,2 | `0x30004` | 1.0 | `0x352d` | 12 | one DMA row of 48 bytes |
| 1, 3 | 0,0 to 3,8 | `0x90004` | 1/3 | `0x3663` | 4 | 3 inline rows |
| 0.5, 0.5 | 0,0 to 1,0 | `0x10004` | 2.0 | `0x3663` | 4 | one DMA row of 48 bytes |
| 1.5, 1.5 | 0,0 to 5,3 | `0x40008` | 2/3 | `0x3715` | 4 | one DMA row of 48 bytes |
| -1, 1 | -1,0 to -4,2 | `0x30004` | 1.0 | `0x352d` | 12 | 3 inline rows |
| 1, -1 | 0,-1 to 3,-3 | `0x30004` | 1.0 | `0x352d` | 12 | 3 inline rows |

A y zoom other than 1 ends the program with `0x3663` and a fractional x zoom with `0x3715`; under either, `0x8d20`
counts one row's words. A second probe drew a 16 by 4 RGBA image at x zooms 1, 0.5, 2, 1.5 and 3.25 with y zoom 1;
the x zoom is not carried only by the box width, the client also sends raster records `0x155` and `0x154` with an
8.8 factor and sets transfer-mode bit 19 or 20 in `0x159` (see [the raster register notes](../../devices/mgras/raster-reference.md)).
**Software expectation** as words:

| x zoom | Program at `0x13b` | Extra parameter block | Box at `0xe34` | `0x8d20` | Image |
| --- | --- | --- | --- | --- | --- |
| 1 | `0x8060`: `0x1f44/0`, `0x3e65/0xd91`, `0x156a/0x1b4`, `0x352d/0xdf3` | none | 0,0 to 15,3 | `0x40, 0, 0, 1, 0, 1, 0x49d0, 0x18` | four inline rows |
| 0.5 | same as zoom 1 | none | 0,0 to 7,3 | `0x40, 0, 0, 1, 0, 1, 0x49d0, 0x98` | one DMA line of 256 bytes |
| 2 | same as zoom 1 | none | 0,0 to 31,3 | as 0.5 | as 0.5 |
| 1.5 | `0x8070`: `0x1f44/0`, `0x3e65/0xd91`, `0x156a/0x1b4`, `0x3ef5/0xdf3`, `0x352d/0xe1c` | `0xcd6c` to `0xe1c`, 19 words | 0,0 to 23,3 (`0xe38` = `0x40020`) | as 0.5 | as 0.5 |
| 3.25 | as 1.5 | as 1.5, different table | 0,0 to 51,3 (`0xe38` = `0x40040`) | `0x20, 0, 0, 2, 0, 1, 0x49d0, 0x98` | as 0.5 |

- Integer zooms and zoom 0.5 use the unzoomed program; only the box width, the raster records and the draw's last
  word change. The last word is `0x98` for a DMA draw (`0x99` and `0x18` seen above are DMA and inline, bit 0
  clear here); the meaning of bit 0 is unknown.
- Non-integer zooms add routine `0x3ef5` with state at `0xdf3`, and the hand-off routine's state moves to `0xe1c`.
  The clamp routine's state at `0xdf3` then has 0 where zoom 1 had `0x1a000` in its ninth word (an output address,
  inferred), and the new block at `0xe1c` starts `0x1a000, 0x464, 0x464`.
- The block at `0xe1c` holds, after its header words (`0xa, 0x8, 0x4` and a byte stride), twelve offsets stepping by
  `0x10`, one 16-byte pixel of four float components (inferred). Zoom 1.5 sends stride `0x60` and `0, 0, 0x10, 0x10,
  0x20, 0x20, ...` (each pixel twice); zoom 3.25 sends stride `0x30` and `0` four times, `0x10` four times, `0x20`
  four times (each pixel four times). The replication count is the ceiling of the zoom. The raster engine then
  steps back down by `trunc(256 * n / z)`, the raster records' factor (the engine routine's count is the run
  length of the table's leading repeats: inferred).
- Large replication splits the row: at 3.25 the draw sends `0x20` and pass count 2 where the others send `0x40` and
  1, and the pass-size words of the blocks at `0xd91` and `0x187` halve (`0x104` to `0x84`, `0xa, 0x10` to `0x5,
  0x8`, `4` to `2`): the 16-pixel row goes through in two passes of 8 pixels, 32 components each (inferred,
  presumably to keep the replicated row in the engine's working memory).

The zoomed pixel-texture setup (the branch of `__glMgrInitPixelTexture` taken when the pixel descriptor's `+0x8c` is
not 5, 6 or 7) reads the raster position with a 49151.5 rounding bias and the zooms from context `+0x2e8` and
`+0x2ec`, makes each pass's box its zoomed rows times the RE count high and appends a fractional offset and
`1 / |y zoom|` as floats. **Software expectation** from the listing; a model run with `glPixelZoom(2, 2)` and pixel texgen
sent box 0,0 to 7,6 with `0x60004` for a 4 by 3 image on one RE. How the engine rounds a fractional zoom is
unknown; it is not published.

Other pixel-draw facts from the same captures: the destination rectangle at `0xe34` is the image's own (each
tile's offset from the raster position), not window pixels; a program drawing a 293-row image loads `0, 0, 99, 0` for
every row while the raster position moves up the window. The client sends `0x0000d700` (`__glMgrLoadRasterPosInfo`)
before each draw, so the engine adding the raster position is inferred. `glRasterPos2i(x, y)` is
`0x58003808` plus two ints (taken as `glRasterPos4f(x, y, 0, 1)`). The raster position of `glRasterPos2i(0, 0)`
arrives through the projection as 0.500003; how the engine rounds it is unknown. Not seen in the captures:
`glReadPixels` and `glCopyPixels` tokens (a later probe of its own does reach them, see
[client pixel read](client-pixel-read.md)), other pixel formats and types, pixel-transfer scale, bias and maps.

## Geometry-engine state words behind the queries

By setting each queryable GL state to a non-default value on an emulator and reading it back, then reading the
answers the client decodes, the sibling gr4 reading maps where the 6.5.22 client finds each piece of state. The
addresses are 6.5.22 HQ3 microcode addresses and the encodings are what the client decodes, **inferred**, not board
observations. The matrix indices `0x3a` to `0x49` and the raster-position words agree with the query answers seen
on the HQ4 stream, so the low state addresses look the same there; the selection words are `0x8c` higher on HQ4,
the same offset that separates the texture parameter blocks.

| Word | Contents |
| --- | --- |
| `0x004`-`0x007`, `0x008`-`0x00a`, `0x00b`-`0x00e`, `0x00f` | current colour, normal, texture coordinates (floats), edge flag |
| `0x029` | matrix mode less `0x1700` |
| `0x03a`-`0x049`, `0x04a`-`0x059`, `0x06a`-`0x079`, `0x1b9`-`0x1c8` | modelview, projection, texture and colour matrix tops |
| `0x083`, `0x896`, `0x897` | modelview, projection and texture stack pointers |
| `0x1fa` | enables: polygon stipple bit 0, line stipple bit 5, fog bit 17 |
| `0x1fc` | dither bit 0, stencil test bit 4, alpha test bit 6, logic op 29:26 |
| `0x23a` | stencil function 2:0, fail 5:3, depth-fail 8:6, depth-pass 11:9 (keep, zero, replace, increment, decrement, invert), reference 19:12 |
| `0x23c` | stencil value mask 7:0, write mask 15:8 |
| `0x23e` | depth function 2:0; depth writes on when the 24-bit mask in 27:4 is all ones |
| `0x240` | alpha function 2:0, reference 14:3 as 12 bits over 4095 |
| `0x29f` | colour write mask, bits 0 to 3 for R, G, B, A (the index mask in colour index) |
| `0x2a0` | the error word; answering anything but small values makes the client loop |
| `0x2bf`, `0x2c4`-`0x2d0` | raster distance, w, colour, texture coordinates, x and y plus 49151.5, z, and valid in bit 2 of `0x2d0` |
| `0x32e`-`0x331` | light and material query results, copied there first by the two query tokens |
| `0x4d2`-`0x4d5`, `0x4df`, `0x4e0` | light-model ambient (sent as RGB only), colour-material parameter and face |
| `0xafb`-`0xb00`, `0xb01`-`0xb18` | clip plane enables in bit 31, then the planes in eye space |
| `0xb42`-`0xb4a` | fog mode, density, start, end, colour and index |
| `0xb7e`-`0xb88` | clear colour, depth (24-bit integer), index and stencil |
| `0xb8b`-`0xb8f` | polygon modes, shade model, local viewer, two-sided |
| `0xb91`-`0xb9c` | viewport, depth range, scissor box and its enable |
| `0xba4`, `0xbb1`-`0xbb4`, `0xbba`, `0xbbb` | line smooth, point size, line width, cull face, front face, line stipple (pattern bit-reversed, repeat less one) |
| `0xbbe`-`0xbc1` | blend enable, source, destination, equation |
| `0xc16`, `0xc18` | polygon offset factor and units |
| `0xc59`, `0xc60` | selection: the name stack depth (`GL_NAME_STACK_DEPTH`) and the count of record words held; `0xce5` and `0xcec` on HQ4; the records themselves are not decoded |

Departures in the 6.5.22 client, independent of the board: `glGetBooleanv` of the line and point polygon-offset
enables is an error; the blend colour's query answers zeros; `glGetMap` returns control points transposed.

The raster-position queries `0x350` to `0x35c` are geometry-engine addresses that the pixel-parameter loads write:
a perfly parameter load writes `0x35c` (the word 4, the raster-position valid mask), `0x350` (1.0) and `0x351`
(eleven words: raster colour, texture coordinates, x and y plus 49151.5, and z). **Software expectation** for these three
addresses.

## IRIS GL colour after a normal

In IRIS GL a vertex whose colour came after the last normal is not lit; OpenGL lighting ignores that order. The
client does not carry the rule; `glIglooInterfaceSGIX` (`0xd9e3860`, LMC routine `0xd9e3740`) sends it to the board
as words. **Software expectation** from the listing: the routine keeps two context flags, bit 0 LMC_COLOR mode and bit 1 the
colour-normal rule. `GL_IGLOO_COLORNORMAL_SGIX` nonzero sets bit 1 and writes `0x00010200` if bit 0 is set; zero
clears bit 1 and writes `0x0000df00`. `GL_IGLOO_LMC_COLOR_SGIX` 1 sets bit 0 and writes `0x0000dd00`, then `0x00010200`
if bit 1 is set, `0x0000df00` if not; any other value clears bit 0 and writes `0x0000de00` or `0x0000df00`, chosen
by a flag read at `0x1018`. That path writes nothing while the byte at `+0xc94` is clear (so it marks an RGBA
context: inferred). `0x00010200` reaches the board exactly when both flags are set, and the library sends it again
after an LMC change though bit 1 never cleared. **Inferred:** `0x00010200` turns the rule on and `0x0000df00` and
`0x0000de00` turn it off. **Unknown:** what else `0x0000dd00` and `0x0000de00` do, whether the vertex keeps its alpha
under the rule, and what it does to a lit colour index. Settled by a real SI+T drawing a program that sends a colour
after a normal under lighting, with and without alpha below 1.

A model-run capture of a space-shooter demo that calls `cpack` then `move2i` and `draw2i` under lighting showed
`0x0000df00` then `0x00010200` before its lines, which arrive as `0x00000210` colour and `0x1800` / `0x3800000c`
vertices. On plain SI the client drew those textured lines itself on the host, so nothing reached the board.

## A lit panel that looked wrong, and what it was

A frame of a flight-simulator demo (Performer, a car model) with lighting showed a uniform pale strip under a dark
body side. The stream decoded for that frame (model run, trace of about eight seconds): every `0x5904` word was 0
(two-sided lighting off), no `0x5604` was sent (front face stays `GL_CCW`), every `0x7404` carried `GL_BACK` (culling
on 395 times, off 169). One frame rebuilt offline from the decoded words by the OpenGL rules found exactly one
triangle over the strip: a flat panel low on the car's side, front facing, lit by one headlight at (0, 0, 1, 0) in eye
space (diffuse and specular 0.64, light-model ambient 0, material from colour material with white specular and
shininess 128), so `n . VP = n . h = 1` and the colour clamps to (1, 0.650, 0.640). The screendump showed the colour
after a display gamma of 1.7, the value the X server ran with in an earlier boot (the server's `-gamma 1.7`
argument): `255 * (166/255)^(1/1.7)` is 198 and the blue term 196. Conclusion, **inferred** for the board: the strip is
the OpenGL colour of a viewer-facing panel with a full specular highlight, not an unculled back face; with
`n . h` exactly 1 it does not depend on the geometry engine's precision. A real SI's pixels for the same frame would
settle it.

## Context slots, slot reuse and eviction as the kernel does them

Source: the 6.5.30 IP27 `mgras.o` (file offsets) and the kernel's context allocator, read as disassembly, with captured streams
from a model Origin 2000 running stock GL clients. Software expectation as what software writes; what the board keeps per slot is
**inferred** from the fact that nothing else carries GL state and the clients never re-send it.

- **The image carries no GL state.** The 63-word image written at a context switch differs between two clients at the same
  moment only in word 0, the window words 2, 11 and 14 and the unused clip-rectangle words 5 to 10, and each client's image is
  the same from turn to turn except word 1. No word follows a client's viewport, clear colour, current colour, projection or
  depth-test enable, and no client re-sends its state after a switch; nothing touched the geometry-engine ports
  (`0x058000` to `0x0583ff`) at the switches. Word 0 is different for every context (`0x3bcd` and `0x5420` for two clients,
  `0x237a` for the X server, `0xb27` for the kernel's default context) and the same values come back for each new pair of
  client processes. A clean read of the kernel reads word 0 as the context's slot in the engine's ERAM: allocated when a GL
  context is created, -1 for a context without one, and copied out to host memory and back when room runs out (by DMA, not
  through the engine ports). That the board keeps each context's state in its slot is inferred; how large a slot is and what a
  slot holds are not known.
- **A new context and a reused slot.** The kernel's allocator (`0xc0000000003f38c8` in the 6.5.30 kernel, no symbol name) zeroes
  the new context, sets image word 0 to -1 and ORs `0xc0000000` into image word 1 (`0x3f38e0` to `0x3f395c`). After writing the 63
  words `MgrasCtxsw` clears bit 27 of image word 1 for every context, and bits 31, 30, 29 and 26 for every context except the one
  saved at its frame's `0x28`, which the captured images show to be the default context (`0x3f8e54` to `0x3f8ea4`). Both of bits
  31 and 30 set therefore marks a context's first delivery (**software expectation** for the captured run: 207 images, each of the 36
  context openers follows exactly one image with both bits in its slot since that slot's previous opener, and no other image has
  both). The kernel reuses slots across processes: `0x5420` went from one client's context to another's, and `0x3bcd`, `0x5420`
  and `0x6c73` were reused by every client of that run. A client killed partway through a packet leaves that packet open under
  its slot (one was killed after `0x2000000c` and one of its three words in slot `0x5420`), so the next new context in that slot
  inherits an open packet unless the consumer starts the slot's entry afresh at the marked first delivery. Whether the board does
  this, what each bit means to it, and whether bit 30 alone suffices (no capture or disassembly separates it from both bits) are
  **unknown**. The default context, whose images carry bits 31 and 30 without a slot (word 0 is -1), is the one case the rule
  must not reset.
- **A packet can be split by a switch.** In one capture a client's context was switched out 33 words into the 156 data words of
  its fourth engine table load, another context was loaded and sent one `glFlush` header, and the first client resumed and sent
  its remaining 123 words. A single parser for the board would take the `glFlush` as table data and the rest as headers, and the
  X server later polled HQ flag bit 16 without end, so whatever consumes the stream must keep its parser position per context.
  Where the board keeps the position is **unknown**.
- **Context eviction.** When the kernel needs ERAM room it reads a context out to a host buffer and later writes it back,
  possibly under another address. `MgrasEramRead` (`.text` `0xf18`) builds a DMA read descriptor, kicks it, and then writes
  `0x0000fc08` with the ERAM address and a word count, then `0x00000100`; `MgrasEramWrite` (`.text` `0x11f0`) writes the image
  back in chunks of at most `0x384` words, each as `0x0000fd04` with the count, the descriptor and a kick with bit 4 clear,
  then `0x0000fb08` with the ERAM address and count, and ends with `0x0000fa00`. In a four-node Origin 2000 run of an
  interactive 3-D viewer, three read-outs of `0x1854` words from slots `0x3bcd`, `0x84c6` and `0x9d19` were kicked `0xbd` from
  DMA-map slot 2 to offsets `0x9000`, `0x21000` and `0x29000` of one kernel buffer, then one write-back of the image at offset
  `0x29000` to slot `0x5420`, kicked `0xa5`, in six chunks of `0x384` words and one of `0x33b`. The context that had been in
  `0x9d19` came back under `0x5420`, the address of another window's context, so state keyed by the ERAM address alone gives the
  moved context the other window's state (a 111-column scissor box then clipped the viewer's clear and grid). Later chunks of
  one write-back continue it by their ERAM addresses alone: each chunk's address follows the last, but in host memory a chunk
  can sit on a page the list does not place next to the previous one's. The kernel also writes a few words to ERAM inline
  (`0x0000fd04` with a count of one, an inline data block, then `0x0000fb08` with the address, to `0xb26`); that the block is
  data for the engine and not another context image is inferred. The read-out of a context whose ERAM address matches no known
  context saves nothing. That the kernel only stores and returns the buffer, writing back what it read from the same place, is
  inferred.

## Stream and framing notes

- A decoded client stream after a third context selection: 1,041 words (opener `0x600`, `0x8c04, 0`; five GE table
  loads of `0x8204` with their inline blocks and a zero word after each, 128, 256, 156, 156 and 156 data words;
  `0x0a04, 8` colour-index width; `0x9a08, 0x500, 0x500`; viewport and scissor for 100 by 100; the `0x7c08` record
  blocks of 33 and 1 triples with one pad word each; a `0x7f08` block of three pairs; the query `0xa20c, 0x3a, 0, 1`
  after the `0x020018 <- 0x20000` clear). The header framing consumes all 1,041 words and ends exactly on the last
  (**software expectation**). Opcode `0x9a` is emitted but its effect is unknown.
- A 64-bit store contributes two words, high first. The closing word `0x0000f400` is an ordinary class-0 opcode the
  kernel writes after the context-switch tail, only when it switches to its default context; nothing ever closes a
  stream, and the kernel's context switch (`MgrasCtxsw`) never reads `0x120400`.
- The first word of a context image in the stream is not self-describing: after `0x130500 <- 0x4fc` and the
  acknowledgement of interrupt bit 19 the next 63 words are the image and the HQ raises bit 28; a value-based rule
  cannot tell an image word from a command word.

## Emitter addresses of the state and enable calls

Addresses in the stock IRIX 6.5.30 `IP27GR532` client library (SHA-256 `626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`)
of the routines that write the tokens above, for the calls whose rows above do not name them. Read from the listing
(**software expectation** as code; a software expectation of the board, not a board measurement). Where a capability has two
addresses they are the enable path (in the enable routine at `0xd97d970`) and the disable path (in the disable routine at
`0xd97f710`), and the data literals the routines load live in
the object's data segment at file offset = listing address less `0xd900000`.

| Call or capability | Header and payload | Emitter |
|---|---|---|
| `glDepthRange(n, f)` | `0x00004808` + floats `n`, `f` | `__glMgrim_DepthRange` (`0xd960590`) |
| `glMatrixMode(m)` | `0x00002a04` + enum (`0x1700`, `0x1701`, `0x1702` or `0x1800`) | `__glMgrim_MatrixMode` (`0xd97d110`) |
| `glLoadMatrixf(m)` | `0x00002b40` + 16 floats `m[0]` .. `m[15]` in memory order | `__glMgrim_LoadMatrixf` (`0xd97c650`) |
| `glMultMatrixf(m)` | `0x00002d40` + 16 floats | `__glMgrim_MultMatrixf` (`0xd97c430`) |
| `glLoadIdentity()` | `0x00002c00` | `__glMgrim_LoadIdentity` (`0xd97c9f0`) |
| `glShadeModel(m)` | `0x00004704` + enum (`0x1d00` flat, `0x1d01` smooth) | `__glMgrim_ShadeModel` (`0xd960500`) |
| `glDepthFunc(f)` | `0x00004304` + int `f - 0x200` (0 never .. 7 always) | `__glMgrim_DepthFunc` (`0xd95f1d0`) |
| `glDepthMask(b)` | `0x00003c04` + int `b` | `__glMgrim_DepthMask` (`0xd95e970`) |
| `glCullFace(mode)` | `0x00007404` + enum `mode`, as the application passed it | `__glMgrim_CullFace` (`0xd95f260`, stores at `0xd95f2a8` and `0xd95f2ac`); `__glMgrlc_CullFace` (`0xd958c00`) compiles the same pair into a display list |
| `glFrontFace(dir)` | `0x00005604` + enum `dir`, `0x900` (`GL_CW`) or `0x901` (`GL_CCW`) | `__glMgrim_FrontFace` (`0xd9544b0`, stores at `0xd95450c` and `0xd954510`); `__glMgrlc_FrontFace` (`0xd956450`) compiles it |
| `glEnable(GL_CULL_FACE)`, `glDisable(GL_CULL_FACE)` | `0x00007200`, `0x00007300`, no payload | `__glMgrim_Enable` (`0xd97e300`-`0xd97e324`), `__glMgrim_Disable` (`0xd980360`-`0xd980394`), both for capability `0xb44` |
| `glDrawBuffer(b)` | `0x0000ed08` + two ints (a table word and the enum), then `0x0000490c` + three ints | `__glMgrim_DrawBuffer` (`0xd95fba0`), then `func_d95f810` |
| `GL_ALPHA_TEST` (`0xbc0`) | `0x00006404`, 1 or 0 | `0xd97dea4`, `0xd97fcb4` |
| `GL_BLEND` (`0xbe2`) | `0x00006504`, 1 or 0 | `0xd97dd00`, `0xd97fa8c` |
| `GL_DEPTH_TEST` (`0xb71`) | `0x00006604`, 1 or 0; the enable sends 1 only when the context byte at `0xc99` (the visual has depth) is set | `0xd97daf4`, `0xd97f88c` |
| `GL_DITHER` (`0xbd0`) | `0x00006704`, 3 or 0 | `0xd97e520`, `0xd980290` |
| `GL_FOG` (`0xb60`) | `0x00006804`, 1 or 0 | `0xd97e238`, `0xd9802f4` |
| `GL_LINE_SMOOTH` (`0xb20`) | `0x00006904`, 1 or 0; the enable first reads `GL_LINE_WIDTH` and compares it with 1.0 | `0xd97df0c`, `0xd97fcd8` |
| `GL_LINE_STIPPLE` (`0xb24`) | `0x00006a04`, 1 or 0 | `0xd97dd28`, `0xd97fab0` |
| `GL_COLOR_LOGIC_OP` (`0xbf2`) and `GL_INDEX_LOGIC_OP` (`0xbf1`) | `0x00006b04`, 1 or 0. The colour enable sends it when the context byte at `0xc94` is set and the index enable when it is clear, so one token enables the operation for the context's own colour form | `0xd97e504` and `0xd97e830`, `0xd980274` |
| `GL_POINT_SMOOTH` (`0xb10`) | `0x00006c04`, 1 or 0; the enable first reads `GL_POINT_SIZE` | `0xd97e294`, `0xd980000` |
| `GL_POLYGON_STIPPLE` (`0xb42`) | `0x00006d04`, 1 or 0 | `0xd97e7e4`, `0xd97f948` |
| `GL_SCISSOR_TEST` (`0xc11`) | `0x00006e04`, 1 or 0 | `0xd97e114`, `0xd97fec8` |
| `GL_STENCIL_TEST` (`0xb90`) | `0x00006f04`, 1 or 0 | `0xd97e58c`, `0xd980354` |
| `GL_CLIP_PLANE0` to `5` (`0x3000` to `0x3005`) | `0x0000a604` to enable, `0x0000a704` to disable, each with the enumerant | `0xd97de34`, `0xd97fbfc` |
| `GL_POLYGON_OFFSET_FILL` (`0x8037`), `_LINE` (`0x2a02`), `_POINT` (`0x2a01`) | `0x0000e804` and the context's word at `+0x10000 - 0x606c` with bit 0, 1 or 2 set or cleared: fill, line, point | `0xd97dd70`, `0xd97dc68`, `0xd97e3c8`; `0xd97faf8`, `0xd97f9e8`, `0xd980114` |
| `glStencilMask(mask)` | `0x00003a04` + the mask | `__glMgrim_StencilMask` (`0xd95e880`) |
| `glClear` | `0x00001500` for the colour bit, `0x00004c00` for the stencil bit when the context byte at `0xc9a` is set, `0x00004a00` for the depth bit when `0xc99` is set; the accumulation bit calls a routine through the context and sends no token | `__glMgrim_Clear` (`0xd9e3560`, `0xd9e3638`) |
| `glBlendFunc(src, dst)` | `0x00003f08` + both enumerants unchanged, after the client validates them | `__glMgrim_BlendFunc` (`0xd95ebd0`) |
| `glBlendColorEXT(r, g, b, a)` | `0x0000d910` + four floats | `__glMgrim_BlendColorEXT` (`0xd960600`) |
| `glPolygonMode(face, mode)` | `0x0000a808` + both enumerants | `0xd95f310` |

Further addresses read in the same pass:

- Context setup: the opener `0x600`, `0x8c04` is written by `func_d952298` at `0xd952df8`; the colour-index word
  `0x0a04` by `__glMgrInitCI` (`0xd94e830`, store at `0xd94e890`) for each colour buffer, called by `func_d9502f0` when
  the visual's colour-index flag (`+0xc95`) is set; `0x9a08` plus two computed ints by `func_d9504d0` (called from
  `0xd951dec`, stores at `0xd950578` to `0xd950590`), whose split-off fragment `func_d9505b0` writes `0x2300` as the first
  int instead; the five GE table loads by `func_d94edf0` (a `0x00000000` header follows each table, the last included).
- Inline blocks and register batches: `0x80000060` is formed by `__glMgrNewInitFastPath`; raster register pairs (`0x7f08`)
  and triples (`0x7c08`) are flushed by `func_d9a1560` (triples at `0xd9a167c` to `0xd9a16d4`: record count is words / 3 by
  multiplying with `0xaaaaaaab` and shifting; word count is `(words + 1) & ~1`); the filler `0x0000e1LL` (`LL = 4n + 4`,
  then `n`, then words `0xdead1 + i`) is `__glMgrasEatData` at `0xd97c180`; the two-word register set `0xed08` is
  `__glMgrasSetData` at `0xd95f5c0`.
- Query and fence: the query answer is read at `base + 0x028004` at `0xd99186c` in `func_d9917e0`; the kernel's copy of
  the query routine is at `0xc00000000040424c` and of the fence at `0xc0000000004033e0`. The host-to-board DMA setup
  clears flag `0x10000` (`0x020018 <- 0x10000`) at `0xd9c2be0` (the call's delay slot) and passes the kick byte and fence
  token to its callee at `0xd9c2bb4`, `0xd9c2bc0` and `0xd9c2bd8`. The poll loop of `func_d9917e0` strobes the semaphore
  register `0x040068` once per pass between reads of `0x020008` and `0x020010` in the model trace.
- `glFinish` queries through `func_d995cf0` then `func_d991b80` before polling HQ status `0x020000` bit 1 (index not
  read); `glReadPixels` runs a span engine `func_d9688d0` whose board reads use unresolved function pointers.
- `glOrtho` and `glFrustum` send `0x00003518` and `0x00003418` followed by the six arguments as floats in the order
  left, right, bottom, top, near, far (not read in the listing; **observed** from a probe that sent `glOrtho(0, 128, 0,
  128, -1, 1)` as `0x3518, 0, 0x43000000, 0, 0x43000000, 0xbf800000, 0x3f800000` and `glFrustum(-1, 1, -1, 1, 1, 8)`).
- Culling: the cull-face enable and disable both test bit `0x1000` of the context word at `+0x700`;
  `__glMgr_RestoreGE11CullState` (`0xd9e39a0`) and the host-cull `glDrawArrays` path (`__glMgrim_HostCullDrawArraysEXT`,
  `0xd9e3bc0`) write `0x7200` or `0x7300` from that bit, the latter turning board culling off first. `glCullFace` accepts any
  mode from `0x404` to `0x408` (`sltiu` at `0xd95f290` and `0xd95f29c`). Polygon smoothing sends no token (the path sets context
  flags only, `0xd97e120` to `0xd97e164`).
- `glClearDepth` clamps with the double `1.0` at `gp - 0x3a08` (`0xdad9690`) and scales by the double `16777215.0` at `gp - 0x3a00`
  (`0xdad9698`) with gp `0xdadd098`; `glClearIndex` uses the single-precision constants `0x41800000` (16.0) and `0x3d800000`
  (0.0625). The pixel-read and per-fragment routines load the single literals 1.0 (`0x1d93f4`), 4095.0 (`0x1d9414`), 1.1
  (`0x1d9418`), 16777215.0 (`0x1d9450`) and the double 0.5 (`0x1d96a0`).
- The read DMA setup routine (`__glMgr_ReadDMAHQSetup`) is at `0xd9c3070`, called after the DMA read function `func_d9c46d0`.
- The swap-triangle-mesh token `0x0000dc00` is written by `func_d9e36d0` (`0xd9e36d0` to `0xd9e3734`), which first tests a byte of
  the context at `+0x9258`; the begin and end routines are `__glMgrim_Begin` (`0xd9726e0`) and `__glMgrim_End` (`0xd972820`),
  entered through the table initialiser `func_d950030` and the `.got`. The `__glMgrim_IglooInterfaceSGIX` stores are at `0xd9e3860`
  and the LMC routine at `0xd9e3740`.
- The context image words that follow a context selection are not self-describing (for example `0x39e9`, `0xec000000`), so a
  parser cannot recognise them by value; they are counted by position after the selection and acknowledgement (see
  [context image](../../devices/hq3/context-image.md)).
- Bitmaps: the image rows are `ceil(w / 8)` bytes, bottom row first, the most significant bit leftmost, the first byte in bits 31:24
  of its word (byte order **software expectation**: `__glMgr_PushPixels` stores memory words big-endian; row and bit order **inferred** from
  OpenGL 1.2.1 3.6.4 and 3.7 with the unpack defaults). The other path (`0x9114`, `func_d9c1530`) sends least-significant-first as
  bit 17 of its flags word; it also sends `0x9208` with `xm` and `ym` (`0xd9c1b44` to `0xd9c1b5c`) to move the raster position. The
  host-to-board image blocks of `glDrawPixels` set bit 7 of the last `0x8d20` word only on the DMA path (`0xd966ca0` to `0xd966cbc`).
- Pixel images (`__glMgrSendPixels`): the program lists seen are `0x1f44/0, 0x3e65/0xd91, 0x156a/0x1b4, 0x352d/0xdf3` for four
  unsigned bytes a pixel (`0xd91` then holds bytes a row, followed by `0x4064`); `0x1f44/0, 0x1655/0xd91, 0x3e65/0x1d6, 0x156a/0x1b4,
  0x352d/0xdf3` for `GL_RGB` unsigned bytes (`0xd91` holds `0x40f2`); `0x1a3e/0, 0x352d/0x1d6` for colour indices. The HQ pixel format
  word `0x000c0004` is written at `0xd966a64` to `0xd966ad0` and `0xd966bb4` (value `0xe8d` in the four-byte case); the draw header
  `0x8d20` at `0xd966bcc`; inline blocks at `0xd9670bc` to `0xd96716c`. The brackets `0xd214` and `0xd300`, `0xe910` and `0xea00`,
  and `0xd700` are written by `__glMgrSaveRSS` (`0xd9c8da0`), `__glMgrRestoreRSS` (`0xd9c8dd0`), `__glMgrSaveTexmode` (`0xd9a17c0`),
  `__glMgrRestoreTexmode` (`0xd9a17e0`) and `__glMgrLoadRasterPosInfo` (`0xd9c9030`); the raster register blocks go through
  `__glMgrRSSRegShadow` (`0xd9c8e70`) and `__glMgrRSSRegSet` (`0xd9c8f80`) and are flushed by `__glMgrFlushImageRegs` (`0xd9c8de0`).
  The parameter load `0xcd00 | len` (`0xcd24`, `0xcd38`, `0xcd64`) is `__glMgrInitPixelStateERAM` (`0xd9bf260`); the destination words
  at `0xe34` come from `__glMgrInitHostToRSS` (`0xd9641b0`). **Software expectation** as words; the roles are the **inferred** ones stated above.

## Listing offsets behind the clip words, inline blocks and vertex emitters

Software expectation, read from listings: file offsets of the 6.5.30 IP27 board module (`mgras.o`, relocatable object)
and virtual addresses of the IP27 6.5 OpenGL client library (SHA-256 begins `626d6d94fb5e`). They locate the code that forms
the words described above; they say nothing about the board.

- **Context image word layout, one captured sample.** For a 128 by 128 window whose top-left pixel is at screen (256, 256),
  the kernel's image holds: word 2 (and 14) `0x02800100`, the window's lower-left pixel as `y << 16 | x` with y counted up
  from the bottom (x 256, y 640 = 1024 - 256 - 128; OpenBSD's driver packs its window-origin register the same way);
  word 3 `0x11` (mode 1, rectangle 0 enabled); word 11 `0x0100017f` (columns 256-383 as `first << 16 | last`, the X server's
  `0x147` layout); word 12 `0x028002ff` (rows 640-767 from the bottom, the `0x148` layout). The X server's own image carries
  `0x03ff0000` in word 2, the window-origin register's reset value, and 0 in word 3. The field split is settled by this one
  sample, because x and y differ and 640 is the window's bottom, not its top. That the board loads these words into the
  origin and clip registers is inferred from the matching values.
- **Where the clip words are formed.** The kernel's clip validation (listing `0x61d8`-`0x67b4`) computes words 2 to 15 from
  the window and its visible rectangles and either stores them in the saved context (`0x63cc`-`0x6440`) or, when the
  context is loaded, sends them as one `0xe43c` packet (`0x64b0`-`0x6588`). Word 3 is `(mode << 4) | enables` with enable
  bit i selecting rectangle i (`0x6428`-`0x6434`, `0x6504`-`0x650c`). Rectangle 0 is words 11 and 12, rectangle 1 words 9
  and 10, rectangle 2 words 7 and 8, rectangle 3 words 5 and 6, each `first << 16 | last`, inclusive, rows counted up from
  the bottom (`0x663c`-`0x6750`). All four pairs are stored on every call; a pair whose enable bit is clear carries leftover
  stack contents (`0x63e8`-`0x6424`, `0x6534`-`0x6558`). One to four visible rectangles give mode 1 and one enable bit each
  (`0x6284`-`0x62b8`, `0x663c`-`0x6750`); none visible with a non-zero width gives mode 1 and rectangle 0 the window clamped
  to the screen (`0x6598`-`0x662c`); five or more give mode 1 with no enable bits, `0x10` (`0x6284`-`0x6288`). The null clip
  (a window of no size, from the null-clip routine) gives mode 2 with rectangles 0 and 1 both the whole screen, word 3
  `0x23`, and word 2 `0x04000000`, the origin at row 1024 (`0x677c`-`0x6798`, `0x67b4`-`0x67e8`).
- **Captured use.** Every one of 29,597 images of one OpenGL Performer viewer context (slot `0x84c6`) was the null clip; in
  another session its window contexts carried `0x11` with one full-screen rectangle once the window was mapped. That mode 1
  draws inside the rectangles and mode 2 excludes them is inferred; what bounds a window whose image has `0x10` is unknown.
- **Clip ID in word 4.** For a window with more visible pieces than four rectangles the kernel binds the whole window as
  rectangle 0 in mode 1 (`0x11`) (file offsets `0x6598`-`0x662c`) and, when the window record's word `+0x2c` is non-zero,
  computes word 4 as `(x & 3) | (y & 3) << 2 | 1 << (4 + ID)`, taking the ID from record word `+0x28` (`0x62d8`-`0x62f0`,
  `0x65d4`-`0x65dc`). Every other path leaves bits 7:4 of word 4 clear. The kernel stores the same word at `0x5ec` of its
  register shadow (`0x634c`), the slot the X server's shadow gives register `0x17b`, so word 4 is inferred to load `0x17b`.
  A full-screen window covered by several others got ID 1 over exactly its visible boxes and word 4 `0x20`. The client's
  stencil, depth and alpha raster set-up at a switch (`0x166` 7, `0x167` `0xffff`, `0x168` `0x0ffffff1`, `0x169` 7) is not
  clip state; `0x165` `0x44841000` is undecoded.
- **Inline data block formation.** The bitmap routine (`0xd9c1b70`) sets bits 23:22 of the header to the image pointer's low
  two bits and hands the pixel-push routine (`0xdac61a0`, resolved from the global-offset-table word at file offset
  `0x1d8834`) one word more than the length gives, starting from the rounded-down pointer (`0xd9c1ce0`-`0xd9c1cfc`); every
  other block the listing forms has an offset of zero. The setup flush routine at `0xd9a1560` forms
  `0x80000000 | ((words * 4) & 0x000fffff)`, the mask built by `lui $v0, 0xf; ori $v0, $v0, 0xffff`. The context-setup tables
  use `0x80000214`, `0x80000414` and `0x80000284` for 5-word descriptors followed by 128, 256 and 156 data words, which is
  `0x14` plus the data bytes in every case, not the 8-bit length the general form would read. Read as a 16-bit class the
  header is `0x8000` only while the block is under 64 KiB; the length field is 20 bits, so a consumer must test bit 31.
- **Vertex, normal and enable emitters.** `0x3800000c` (integer vertex) comes from `0xdac8ac0` and `0x3800380c` (integer
  raster position) from `0xdac82fc`: the header, then x, y and z as passed; that the board converts them unscaled is
  inferred from the specification. The normal headers `0x12000718` (doubles, each a 64-bit store with its high word first),
  `0x1c00070c` (ints), `0x1d000706` (shorts: x in 31:16 and y in 15:0 of one word, z in 31:16 of the next) and `0x1c800703`
  (bytes in 31:24, 23:16 and 15:8) come from `0xdac8040`, `0xdac80cc`, `0xdac8114` and `0xdac7fd0`; the client converts
  nothing. Dither `0x00006704` is sent as 3 by the enable routine (`0xd97d534`, `0xd97e51c`) and 0 by the disable routine
  (`0xd97f160`, `0xd98028c`). `GL_NORMALIZE` sends `0xa304` with 1 (`0xd97e1cc`, from `0xd97d980`) or 0 (`0xd97ff54`);
  `GL_RESCALE_NORMAL` is `GL_INVALID_ENUM` to this client and sends nothing.
- **Colour-normal word emitter.** The routine behind the igloo interface call spans `0xd9e3740`-`0xd9e3998`; the flag read
  that picks between `0x0000df00` and `0x0000de00` is at `0x1018` of the context and the RGBA-context byte at `0xc94`.
- **Kernel context allocator and context-switch clears.** The allocator's body that zeroes a context, sets word 0 to -1 and
  ORs `0xc0000000` into word 1 is `0xc0000000003f38e0`-`0xc0000000003f395c`; the clears after the 63 words are at
  `0xc0000000003f8e54`-`0xc0000000003f8ea4`, the branch that skips the four-bit clear landing at `0xc0000000003f8e90`
  (the bit-27 clear). The default context's captured images alternate word 1 `0x98000000` and `0x90000000`.
  The kernel has 15 call sites into the switch routine and they were not all traced, so a new context whose word 0 is
  still -1 and lands on the entry shared by the default context may not start it afresh (unknown).

## Further words and values the IP27 client sends

Added from the client-library readings and emulator traces of the 6.5.30 `IP27GR532` client. Everything here is a **software expectation**: it is what the client sends or computes, not what a board does with it. Addresses are in that library.

**Batches of raster registers.**

- A `0x7f08` batch (`__glMgrasSet`, `0xd9a1700`, flushed by `func_d9a1560` at 400 words or on demand) carries (register, value) pairs. The last block of one captured context creation was `0x7f08, 3, 6, 0x80000018, 0x15a, 0xffffffff, 0x15b, 0xf0000, 0x187, 0x101`: three pairs in six words.
- A `0x7c08` batch (`__glMgrasWrite`, `0xd9a15f0`) carries three-word records. At the flush (`0xd9a167c` to `0xd9a16d4`) the record count is words / 3 and the word count is `(words + 1) & ~1`. Two captured blocks match: `0x7c08, 0x21, 0x64` is 33 records in 99 words padded to 100, and `0x7c08, 1, 4, 0x80000010, 0xc00016f, 0, 0x24a, 0x111` is one record in 3 words padded to 4. The pad word is stale buffer content: the `0x111` is the first word of the previous block's second record.
- The pixel draw sends `0x7c08` records `0x155, value, 0x2b6` and `0x154, 0, 0x2b4` and `0x7f08` pairs for `0x159` before the draw (`0xc10080` for four-byte pixels, `0xc00080` for three-byte, `0xc00001` for colour indices) and `0x156, 0xffffffff` after it. The emitters are `__glMgrRSSRegShadow` (`0xd9c8e70`), `__glMgrRSSRegSet` (`0xd9c8f80`) and `__glMgrFlushImageRegs` (`0xd9c8de0`).

**Geometry-engine parameter loads.** The `CRAM` load (`__glMgrInitPixelStateCRAM`, `0xd9bf030`) has header `0x00008000 | len` with `len = 0x20 + 4 * (a + b)` bytes; from `0x100` bytes up the header is `0x00008000` and an inline block `0x80000000 | len` follows. The payload is `a / 5`, `a % 5`, `4 * a`, the address, 0, `(a == 0) | (b == 0) << 1`, `a`, the `a` words of the first list, `b`, then the `b` words of the second. A push with argument -2 appends to both lists, 0 or 1 to the first, and -1 flushes with the address. Observed headers run from `0x8024` to `0x8070`. The `ERAM` load (`__glMgrInitPixelStateERAM`, `0xd9bf260`) has header `0x0000cd00 | len` and the same payload with `a / 4` and `a % 4`; observed headers `0xcd24`, `0xcd38`, `0xcd4c`, `0xcd64`. The second list was empty or equal to the first in every capture.

**Pixel draw words.**

- The HQ format word `0x000c0004` (`__glMgrSendPixels`, `0xd966a64` to `0xd966ad0`, `0xd966bb4`): bits 1:0 are the element size `__glBytesPerElement` returns for the type (1, 2, or 3 for four-byte pixels); bits 3:2 are `(w - 1) & 3` of word `+0x38` of the routine's first argument; bit 6 is byte `+0x4a4` of the context being nonzero; bit 7 is a format of `0x8000` (`GL_ABGR_EXT`). The word is written only when bit 7 or `+0x4a4` is set (`0xe8d` for four-byte pixels in the two traced programs), and `0x000c0004, 0xe00` follows the image. That `+0x38` is the unpack alignment and `+0x4a4` swap-bytes is **inferred** from OpenGL's pixel-store state (`+0x4a4` is the first of the words `+0x4a4` to `+0x4cc` that `__glMgrDrawPixels` saves and restores); what the HQ does with the word is **unknown**.
- The first word after header `0x8d20` is words a row, **inferred** from three captures: 69 for 69 four-byte pixels, 51 for 68 three-byte pixels and 50 for 100 colour indices. The remaining words were unused.
- An inline image block is one row per block, `0x80000000 | offset << 22 | words * 4`, where `words` includes the extra word the offset adds, unlike glBitmap's block (`0xd9670bc` to `0xd96716c`). A zero word follows an odd count. One traced program sent 299 rows of 50 words.
- The DMA draw's descriptor names kick byte `0xa7` in every capture. By the kick-byte formula that is slot 3 with bit 4 clear (see [host transfer tables](../kernel/host-transfer-tables.md#the-kick-byte-im_dma_cntl_stat)); the GE-transfer reading of bit 4 clear is inferred from the X server's `0xb1` to `0xbf` split.

**Context setup and enable captures.** Every context setup sends `0x00006604` + 0 (depth test off) and `0x00006704` + 3 (dither); `glEnable(GL_DEPTH_TEST)` sends `0x6604` + 1 and no `0x7504`, `glDisable(GL_DITHER)` sends `0x6704` + 0. The blend-function words sent at setup are 1 and 0, the enumerants `GL_ONE` and `GL_ZERO` themselves. The colour-index setup word `0x00000a04` carried 8 for the two captured colour-index programs' visual. `glIndexs(2)` and `glIndexs(3)` appeared as words `0x20000` and `0x30000`. `glXSwapBuffers` produces no main-port word from `libGLcore.so`, and its literal-store catalogue holds no `0x3700` selector; a computed store of the swap token is not excluded (inferred).

**Swap and bank words in a captured `swap` case.** The kernel sent bank token `0x9808` with (0, 0) and then (1, 1), each just before swap token `0x3700`, and after each swap interrupt wrote XMAP index 0 with `0x4000` and then 0 (bit 14 is the window's display ID). Every GL context image carries 1 in words 16 and 17 and the X server's images carry 0.

**HQ4 query indices.** The indices on this page are the 6.5.22 values; the HQ4 listing sits `0x8c` higher for the state queries, which gives (software expectation, not read from a trace): depth range near and far `0xc21` and `0xc22`, polygon offset factor, bias and units `0xca2` to `0xca4`, clip-plane enables `0xb87` to `0xb8c` with the planes from `0xb8d`, stencil clear value `0xc14` and `glGetError` `0x32c`. The stack-depth queries (`0x83`, `0x922`, `0x923`) are answered from six symbol-table words of the HQ4 listing at file offsets `0x210`, `0x214`, `0x218`, `0x220`, `0x224` and `0x228` (entries 121, 122, 123, 125, 126, 127 by the `44 + 4n` rule).

**Other words.** A captured GE table load reads `0x8204, 0x20, 0x80000214, 0, 0x200, 0x634, 0, 0x80` followed by 128 words. Destination `0x634` is the value [the microcode files](../ucode/microcode-files.md) give for the earlier `hq3.u` and `hq3_revB.u` listings, not the `0x6c0` of the HQ4 listing, so which image that run loaded is **unknown**. `glRotatef`, `glTranslatef` and `glScalef` send the angle in degrees followed by the axis, or the vector, and multiply on the right. The IRIS GL colour-after-normal rule is the one in SGI's *OpenGL Porting Guide* (007-1797-030), appendix B, "Color/normal flag". `libGLcore.so` is an ELF32 n32 MIPS-IV object with 4,595 exported functions in `.dynsym` and no `.symtab`. The visual numbers one emulated X server offered are `0x37` (12/12/12 double-buffered, no alpha) and `0x33` (8/8/8/8 double-buffered); visuals `0x29`, `0x2b` and `0x2d` carry alpha planes. Those are the X server's own assignments, and [the visual page](../../devices/mgras/visual-buffers.md) lists other numbers for other servers.

## Unknowns and how to settle them

| Unknown | Settled by |
| --- | --- |
| The answer each `0x00a2` query index expects at `0x028004`: the matrix indices `0x3a`-`0x49` and `0x2a0` at context creation, the `0x3ba`-`0x3bd` light-query indices, `0x1fa`, `0xa104`, `0x8b08` | a physical capture of `0x028004` after each query; a model run with every answer zero did not block context creation |
| Which raster registers each state change writes through the `0x7f` pairs and what the three words of a `0x7c` triple name | a capture of one small program reduced to the pair and triple blocks around each GL call |
| The round-up of non-multiple-of-four payloads on the wire | a stream of a program calling `glColor3ub` or `glVertex3s`, parsed with the rule, staying aligned |
| What the board does with context-image word 1 bits 31 and 30, and whether it starts a new context's parser from them | a hardware capture of a client killed mid-packet; or the HQ program's context-first-switch behaviour |
| What each `0x490c` word means beyond the front and back bits: bits 2 and 3 of the first two words, the third word, bits 3:0 of `0x48` and `0x43` beside the overlay bit | a capture drawing into a deep double-buffered or stereo visual on a two-engine board, compared with the pixels shown |
| What the bank token's two words and context-image words 16 and 17 select, and whether the kernel's image restores the bank after a swap | a capture where a context switch falls between a window's swap and its next drawing, and one of a stereo or front-and-back draw buffer |
| What the GE program keeps in a context's slot and whether GE parameters move with a context | a trace in which a pixel draw spans an eviction of its context |
| What the board shows in a GL window created but never drawn | the `context` case on hardware; no capture in the corpus reads such a window |
| Whether the board restores context-image words 2, 3 and 5 to 12 into the window and clip registers, what clip mode 2 does, and what bounds a window of five or more rectangles (`0x10`); the kernel's encoding is software expectation from `MgrasValidateClip` | a capture with a window partly covered by one window and then by several |
| What the GE does with a parameter load's second list; whether `CRAM` and `ERAM` loads address one memory; the meaning of `0x8d20` words after the first; how the GE rounds the raster position of an image | hardware, or the GE program |
| Programs, parameters and the HQ format word for formats, types, transfer state and zoom the captures did not use | a probe drawing each combination with `glDrawPixels`, reduced to its loads and `0x8d20` |
| GE table destinations and the meaning of opcodes `0x82`, `0x8c`, `0x06`, `0x9a` | hardware |
| Which split of a quad or polygon, which line rule and which matrix-stack depths the board uses | pixels of the probe's quad, line and stack cases on a real SI |
| Per-capability side paths in enable and disable beyond the table above | further reading of the same listing |
| The third word of `0xe70c` and how it scales bias or units | the depth of an offset polygon's pixels on a real SI |
| How the GE carries out IRIS GL's colour-after-normal rule (alpha, lit colour index; what else `0xdd00`, `0xde00` do) | a real SI+T drawing a colour after a normal, with alpha below 1 |
| How the GE evaluates lighting: precision, term order, whether it transforms a light position by the modelview at receipt | pixels of a lit primitive on a real SI |
| The GE's clipping arithmetic and whether it keeps a guard band that rasterises primitives crossing the x or y planes unclipped | the pixels of a primitive crossing the near plane and one crossing a side plane |
| What bits 16:14 and 3:0 of glBitmap's flags word mean, and how the board stores a colour index in either bank | hardware |
