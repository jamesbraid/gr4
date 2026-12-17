# GE11 pixel program routines and state words

Also searched as: pixel program, `0x13b`, imaging pipeline routine, `glPixelMap`, `glPixelTransfer`, GE state
readback, query state words, ERAM state addresses, `__Mgr_ReturnMode`, return-mode query.

The routines the pixel program names in the geometry engine's program, and where the engine keeps each piece of GL
state that the client reads back. Token routing is in [geometry-tokens.md](geometry-tokens.md); the client's own
command grammar is [the GL command stream](../../software/opengl/gl-commands.md).

## Pixel program routines

The public gr4 workspace ([techomancer/gr4](https://github.com/techomancer/gr4)
commit `494e4f78558ecdc06f4f43fa77d5c99fcd95b4a2`, `GE11.h`; "gr4" on this page means that
workspace, not this repository, whose own [GE11.h](GE11.h) carries the same readings) gives each
routine address a function, read from the shipped engine program listing
and checked against 6.5.22 traces of one GL call at a time. The listing
is the same in the revision-B and HQ4 images it compared. **Inferred**:
the functions come from the listing's routine boundaries and from what
the traced parameters do, not from executing the engine. A trace taken
from a board, or from a decoded run of one routine, would settle each
function.

The client loads a pixel program as pairs of (routine address, state
address) at engine address `0x13b`, one pair per module in order, the last
always the hand-off. A module's state sits in engine memory `0x100` to
`0x1ff` or in ERAM from `0xc00`; the module does not care which. State words
0 to 4 hold pointers and batch counts, and the parameters start at word 5,
except the y zoom, whose reciprocal is word 4. **Inferred**, as above.

| Routine | Function | Parameters (state word 5 on, except the zooms) |
| --- | --- | --- |
| `0x1f44` | integer to float | one scale: 1/255 for unsigned bytes, 2/255 for signed bytes (then a bias), 1/65535, 2/65535, 2^-31. The element type sits at ERAM `0xdbb`: 0 signed byte, 1 unsigned byte, 2 signed short, 3 unsigned short, 4 32-bit |
| `0x1865` | shift and add | a signed shift (left when positive) and an integer add: `GL_INDEX_SHIFT` and `GL_INDEX_OFFSET` |
| `0x1a3e` | mask | an AND mask: `0x1ff` for stencil, the map size less one for colour indices |
| `0x1e3e` | scale and bias | twelve (bias, scale) pairs cycling with the component's place in the row |
| `0x1655` | expand | which components the host format has (0 A, 1 B, 2 G, 3 R, 4 L, 5 LA, 6 RGB, 7 one index copied to all four), with fill values for the rest |
| `0x3874` | unpack | packed types: element size, then per-field scales, masks and right shifts |
| `0x1ac4` | lookup table | `glPixelMap`: cycle length, table id, then table offsets. Each table word holds two 16-bit results, the high half for the first component of a pair |
| `0x156a` | clamp | clamp to [0, 1], then scale by twelve cycling output scales: 255, 127, 65535, 2^32 - 1, or a table's size less one when a table follows |
| `0x399a` | compress | texture loads only: pick the internal format's components out of RGBA (0 A, 1 R, 2 R and A, 4 RGB) |
| `0x24d7` | bitmap to float | one bit a pixel, most significant first, to 0.0 or 1.0 |
| `0x25a0` | bitmap to integer | the same as 0 or 1, on colour-index visuals |
| `0x3e65` | colour matrix | `SGI_color_matrix`; identity passes data through. The client always includes it in an RGBA program |
| `0x3663`, `0x3715`, `0x374a` | y zoom | repeat or drop rows; word 4 is 1/zoom |
| `0x3ef5` | x zoom | replicate for zooms above 1; RE4 does the exact fraction |
| `0x352d` | hand-off to the raster engine | always last |

Routines work on one row at a time in batches of 24 components. A
program whose first routine is not a converter takes 32-bit elements as
floats (`GL_FLOAT`). The output goes to RE4 in the transfer mode's
component type, clamped; colour and stencil indices keep their low bits.

Read-side transfers run no engine program. gr4 reports that the 6.5.22
client applies no pixel transfer to `glReadPixels` (scales, biases and
maps are ignored) and packs packed types on the CPU. **Inferred**; a
trace of the 6.5.30 client's command stream for `glReadPixels` under a
non-default `GL_RED_SCALE` would confirm it for 6.5.30.

## State words behind queries

gr4 (`GE11.h`, commit `494e4f78558e`) mapped where the 6.5.22 client
finds each piece of GL state, by setting every queryable state to a
non-default value on its emulator and reading it back, then probing the
answers the client decodes. **Inferred**: the addresses are 6.5.22 HQ3
microcode addresses and the encodings are what the client decodes, not
board observations. The matrix indices `0x3a` to `0x49` and the raster
position words agree with the query answers seen on the HQ4 stream, so
the low state addresses look the same on HQ4; gr4 reports the selection
words `0x8c` higher on HQ4, the same offset that separates the texture
parameter blocks (see [texture traces](../te1/texture-traces.md#further-readings-from-gr4)).
[The GL command details](../../software/opengl/gl-command-details.md#geometry-engine-state-words-behind-the-queries)
carry the same table; change both together.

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

gr4 also lists departures in the 6.5.22 client, independent of the
board: `glGetBooleanv` of the line and point polygon-offset enables is
an error; the blend colour's query answers zeros; `glGetMap` returns
control points transposed.

