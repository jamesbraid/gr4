# MGRAS pixel texture state

The words the IRIX OpenGL client writes when pixel texture is on, plus what its
code says about the colour-table upload and the fourth texture coordinate. This
page covers what the client sends. It does not say what the board does with it.
Nothing here is checked on a physical board, and no independent review has been
done yet.

Related pages: [GL command stream](gl-commands.md) (word framing and texture
transfers), [IMPACT board facts](../../devices/mgras/board-facts.md), facts 29 to 32 (the
published pixel texture text), and [devices/re4/registers.toml](../../devices/re4/registers.toml) (the
`texmode1` field).

## Sources and grades

- **Client library.** The IRIX 6.5.30 public `libGLcore.so` for `IP27GR532`,
  SHA-256 `626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`.
  Read as machine code at the addresses named below. This is a different build
  from the 6.5.0 `IP28GR432` library the rest of the repository reads, so the
  addresses do not carry over.
- **Re-read status.** The `IP27GR532` library is not in this checkout, so the
  addresses below could not be rechecked. The pixel texture control word logic was
  re-read in the 6.5.0 `IP28GR432` library (the pixel module, the draw routine
  at `0x0da87dc8` to `0x0da88250`): the flag word at offset `0x58` of the bound
  texture object, bit 0 set before the send and cleared after it (`and` with `-2`),
  bit 1 set on a condition, bit 22 set from the alpha setting, the Q filter test
  against `0x8185` and `0x8186` with mask `0xfff3ffff` and OR `0x00040000`, and
  register number `0x18a` passed to the record writer. Those facts hold in both
  builds. Statements about the bind routine, the record writer's buffering, the
  colour table sender and the 4D image path were not re-read and are graded
  inferred until they are.
- **Public API text.** The Khronos registry texts for `SGIX_pixel_texture` and
  `SGIX_impact_pixel_texture` are stored in `references/documents/opengl-extensions/`.
  They name the modes and enum values. They are not hardware sources.
  The Khronos text for `SGIS_texture4D` is not stored here.
- **Grades.** A word that the client's code emits is **established** as code,
  the same grade the [texture transfers section](gl-commands.md#texture-transfers)
  gives words a routine shows. What a bit means is **inferred** or **unknown**.
  A listing shows what software sends, not what the board does with it.

## Pixel texture control record

The client emits register record `0x18a` each time it changes the pixel texture
control word. Each record carries a register number, a value and a third word.
The third word comes from a client lookup table. Its values are not decoded here.
The record is framed by the client's existing `0x7c08` header and an inline data
block. Whether `0x7c` is the raster triple command that
[devices/hq3/registers.toml](../../devices/hq3/registers.toml) names is not shown.

The control word is the object flag word at offset `0x58` of the bound texture
object. The client changes it in these places:

- **Enable and clear bracket.** Before an enabled pixel send, the client sets bit
  0 and emits `0x18a` with the word (code at `0xd96a004` to `0xd96a068`). After
  the send, it clears bit 0 and emits `0x18a` again (code at `0xd96a1ec` to
  `0xd96a210`). A successful enabled draw is bracketed by a set record and a
  clear record. The code is established (re-read in `IP28GR432`). Calling bit 0 the pixel texture enable
  is **inferred** from that bracket.
- **Alpha bit.** When the client's alpha setting is nonzero (the setting the
  least-significant alpha token produces), the DrawPixels path sets bit 22 (code
  at `0xd96a03c`). When the setting is zero, the path leaves the word as it was.
  The code shows no path that clears bit 22 in the draw routine.
  Whether another path clears it is not shown. The bit's meaning is **inferred**.
- **Q filter bits.** The client reads the texture's Q filter before the send
  (code at `0xd96a044`). Round and floor both clear bits 18 and 19 and then set
  bit 18, with mask `0xfff3ffff` and OR `0x00040000` (code at `0xd96a048` and
  `0xd96a050`). Ceiling skips that update. The code is established (re-read in `IP28GR432`). Why round
  and floor give the same bits, and what ceiling leaves in bits 18 and 19, is
  **unknown**.
- **Bit 1.** Depending on client state, the draw path can set bit 1 (code at
  `0xd96a024`). The alpha setter also accepts the reserved values `0x8187` and
  `0x8188` and updates the field that drives that bit. Bit 1's meaning is
  **unknown**.
- **Bind routine (inferred, not re-read).** The general texture-binding routine reads the same word and
  emits `0x18a` (code at `0xd99e300` and `0xd99e304`). The record is written
  outside the pixel path too. Which of the word's bits have pixel texture
  meanings is **unknown**.

The record writer stores the register number, the value and the third word in a
client buffer, and the flush sends them with the header above (code at
`0xd9a15f0`). No indirect object alias is needed to link the flag word to the
emitted record. Inferred: this part was not re-read.

The chip that receives record `0x18a` is not known. The same low 12 bits name
registers in more than one block: `texmode1` is `0xe111` in the RE4 block, and
`tl_mode` is `0xf1a1` in the TE1 block. So no `devices/` entry is made for `0x18a`.

## Colour table upload

Everything in this section is **inferred**: it was not re-read from a binary
reachable in this checkout.

The client's sender for a colour table (code at `0xd9a53b4` to `0xd9a54fc`)
works like this:

- It sends a selector word first, then the red, green and blue planes, one
  after another. The selector's value is not read from the code here; the captured upload writes `0x15c` = `0x90000000` first, then 768 writes to `0x15d` ([captures](../../devices/te1/pixel-texture-captures.md#texture-colour-table)).
- For each plane, an input entry becomes `floor(256 / width)` byte writes. After
  the client's format conversion, input entries are three bytes apart. At width
  256, each plane gets one byte per entry. A 256-entry table is then 768 bytes.
- The path writes no fourth plane, so it carries no alpha table data. Whether an
  RGBA table's alpha lookup works is **unknown**.
- Other selector values, partial uploads and widths that do not divide 256 are
  not qualified.

The sender clears `texmode1` bits 15 to 12 before it chooses the table format
(code at `0xd99ef00`). Its RGB-compatible path then writes `0xe` in that field
(code at `0xd99ef6c` and the send at `0xd99efbc`). That is the only field value
read from the client. The field is in [devices/re4/registers.toml](../../devices/re4/registers.toml). Its
other values are **unknown**.

## Four-dimensional images

The target values and the callback behaviour below are **inferred**, not re-read.
The `glTexImage4DSGIS` entry point exists in the 6.5.0 `IP28GR432` library
(the GL API module), but its upload path was not followed.

- The client accepts the target values `0x8134` and `0x8135` in
  `TexImage4DSGIS`. It keeps the depth and the extent argument apart in the image
  description. Both go through indirect callbacks in the upload path. Those
  callbacks did not resolve to emitted record fields. No packet field for the
  extent is known, so its encoding for the board is **unknown**.
- The Khronos text marks the 4D extension as incomplete and does not write its
  rasterization rule. The 4D filtering rule is therefore **unknown**.
- In a pixel send, the pixel's alpha is the public Q input. The client emits the
  control record around that send. How the selected Q value reaches a separate
  emitted field is not established. That is **unknown**.

## Further client observations on the control record

Software expectation: read from the shipped OpenGL client library and from traces of the IRIX 6.5.30 client driving
the emulated board. The traces show what the client sent, not what a board does with it.

- **Where the record is built.** In the enabled draw path the current object's word at `+0x58` is loaded at
  `0xd96a004`, bit 0 set at `0xd96a008`, and the word stays in the third argument register to the call at `0xd96a068`,
  which emits `0x18a`. The record's third word is loaded in that call's delay slot at `0xd96a06c` from a lookup table;
  it is not a pointer. The clearing record's word is loaded at `0xd96a1ec` and cleared at `0xd96a1f8`, and its call is
  at `0xd96a210`. An earlier reading took the argument to be a constant one set before the object load and missed the
  post-send record; the instruction sequence above replaces it.
- **The bracket is conditional.** At `0xd969ff4` a zero word at `+0x488` of a client shadow structure skips the whole
  flag-and-`0x18a` block. Before that, `0xd969fd8` compares the current object with the shadow's bound-object pointer
  and on a mismatch calls the texture-binding routine at `0xd99daf0`; only a successful pointer recompare at `0xd96a378`
  sets the shadow word to one. The skip applies when the object's target selector byte (at `+0xb3`) is not four or six:
  other values take the branch at `0xd96a44c`, which bypasses the binding comparison and reaches the zero shadow check.
  The byte is an object target selector, not a texel-format code. The object constructor stores its third argument at
  `0xd97b4c0`, and the bind routine selects four on its `0x806f` target path (passed at `0xd97b610`). In the captured
  two-dimensional case the byte was two, the shadow word was zero, and the client-record trace of the texture-control and
  corner probes held no `0x18a` record; the enable queries read zero before and one after enabling, with no error.
  Another capture of a 2 by 2 draw reports a GE parameter `0x18a` holding 1 in both the disabled and the enabled draw.
  Unknown: whether that is the same register as the client record; would be settled by decoding which block the
  GE-load stream addresses.
- **Record shape in volume captures.** With an explicit 3D texture the record block holds four words: the register,
  the value, `0x300` and `0x183`; its header is `0x7c08` with count one and word count four. A 2 by 2 by 1 RGBA image
  gave `0x18a` = `0x3c040045` before the pixel input and `0x3c040044` after it.
- **Three-dimensional versus ordinary controls.** The depth-one enabled draw sent TEXMODE2 `0x180` = `0x815804`,
  TXSIZE `0x181` = `0x1112`, TXLOD `0x183` = 1, TXCLAMPSIZE `0x18c` = `0x4002` and `0x111` = `0x40859`; the per-depth
  tables are on [pixel-texture-captures](../../devices/te1/pixel-texture-captures.md).
- **Table-enable state.** Enabling `GL_TEXTURE_COLOR_TABLE_SGI` changed `0x111` from `0x00040859` to `0x0004e859`, a
  change of `0x0000e000`. With the table disabled a one-pixel read of the textured point returned `ff0000ff`; with the
  RGB table enabled it returned cyan. On a visual with eight alpha bits the alpha stayed `0xff` where an RGBA table
  with zero alpha was expected; format and width queries reported RGBA and 256, all four component-size queries
  reported zero, and `glGetColorTableSGI` returned `GL_INVALID_ENUM`. Software expectation (captured values), alpha
  lookup **unknown**. *OpenGL on Silicon Graphics Systems* (007-2392-003, printed page 169, PDF page 213) describes
  alpha lookup for an RGBA table and alpha preservation for an RGB table, but does not settle this combination.
- **Queries on this client.** Pixel-texgen enable reads zero then one; `GL_PIXEL_TEX_GEN_MODE_SGIX` (`0x832b`) returned
  `GL_INVALID_ENUM` in both phases. The 4D texture extension was absent from the client's extension list, so the 4D
  upload was not reached from a public probe. Deep double-buffer and stereo visuals were also not offered on the
  tested SI-T configuration.
- **Four-dimensional upload state.** In `TexImage4DSGIS` the client keeps depth and extent in separate image-description
  words at `0xd97a430` to `0xd97a454` and `0xd97a4b4` to `0xd97a4bc`, and later passes that state through indirect
  callbacks beginning at `0xd97a4f0`; static analysis did not resolve them to emitted fields.
  Unknown: whether extent has its own upload field; would be settled by a capture of two otherwise identical 4D
  images differing only in extent, with a matching proxy definition as a target control, and paired enabled
  `DrawPixels` calls differing only in alpha.

### The two-dimensional pair capture

Observed on the emulated board (Origin 2000 with an SI-T texture board, IRIX 6.5.30 client). A 2 by 2 RGBA unsigned
byte draw with a 2 by 2 RGBA texture, nearest filter, clamp wrap, replace environment and the same raster position was
drawn once with pixel texgen disabled and once enabled with mode RGBA, in one process and also in separate processes.
The disabled draw returned its input pixels. The enabled draw also returned the input pixels instead of the four
texels, with no GL error, so the emulated board did not sample.

- The draws carry the same GE program loads at `0x13b` and setup loads at `0x187`, `0x19b` and `0x1ef`, with
  identical values in both. The enabled draw adds pixel-clip queries (`0xa20c` packets addressing `0x28c` and `0x28e`,
  each followed by two words of value 1; the disabled stream has only the earlier initialisation writes to those
  addresses). Both queries return 3 in both draws. Of 1,080 FIFO words in the disabled draw's tail and 259 in the
  enabled one, all 259 appear in order in the disabled tail and the last 257 are identical; the enabled tail adds no
  new numeric value.
- TEXMODE1 was `0x40858`, whose enable bit (as the texture-path page reads it) is clear, and no write to the texture
  DMA control word or to TEXMODE2 appears in either draw. No enabled-only register has been identified: the added
  clip queries are an incoming-state difference, not a register meaning.
- Unknown: which guest-visible state changes when `GL_PIXEL_TEX_GEN_SGIX` is enabled; would be settled by a
  capture that decodes the consumed state of the enabled draw against the disabled one, repeating disabled, enabled
  and disabled draws in one context to separate the transition from initialisation. Wider images, DMA raster input,
  float input, other modes, volumes and other filters are not covered by this capture.
- Mode queries on this client returned `GL_INVALID_ENUM` for `GL_PIXEL_TEX_GEN_MODE_SGIX` in every phase, although the
  enable query succeeded, so the mode could not be read back. The registry text accepts this token in `glGetIntegerv`
  with initial value `GL_NONE`; which IRIX 6.5 revision of the extension the client follows is not established.
  `PixelTexGenSGIX` with NONE, RGB and RGBA raised no error; ALPHA raised `GL_INVALID_ENUM` (`0x500`). Whether client
  or emulated board produces the errors is unresolved.

### Public texturing behaviour the client is expected to follow

Public API behaviour (OpenGL 1.2.1 printed pp. 112-139, `SGIX_pixel_texture`, `SGIS_texture_border_clamp`
registry extension 36, `SGIS_pixel_texture`), not board measurements.

- With pixel texgen enabled the pixel group's R, G, B, A become S, T, R, Q. The mode picks the fragment colour before
  texturing: `GL_NONE` takes pixel RGB and pixel alpha; `GL_ALPHA` pixel RGB with raster-position alpha; `GL_RGB`
  raster-position RGB with pixel alpha; `GL_RGBA` raster-position RGB and alpha. Under `GL_RGBA` with `GL_REPLACE` the
  texture alone supplies the colour. Texgen applies to drawing and copying pixels, not to texture definitions or
  `glReadPixels`. A mode other than the four is `GL_INVALID_ENUM`; calling `PixelTexGenSGIX` between `Begin` and `End`
  is `GL_INVALID_OPERATION`. The IMPACT text lists the Q ceiling, floor, round and the two alpha-shift tokens as extra
  modes and gives no numeric values for the alpha shifts. The capability is initially disabled and accepted by
  enable, disable, `glIsEnabled` and the four state getters.
- The border-clamp coordinate range is `[-1/(2N), 1 + 1/(2N)]` for nearest and linear filtering, N being the size
  on that axis; a tap outside the image takes the border colour. For a width of four that is `[-0.125, 1.125]`.
- Pixel-texture level of detail is an open issue in the extension text; a solid-colour mip chain cannot show which
  level was sampled. Intermediate precision of the sized internal formats is likewise not measured by endpoint
  values. Unknown: pixel-texture level selection on the board; would be settled by a draw whose base level and level
  one hold different colours at a coordinate selecting different texels.
- One-dimensional texturing: a 4-texel RGBA8 image is sampled at `floor(4*S)` for nearest, with T and R ignored; a
  linear sample halfway between texels 1 and 2 averages them with equal weight; repeat maps `-0.125` to `0.875` and
  `1.125` to `0.125`; with both 1D and 2D enabled the 2D image is used (OpenGL 1.2.1 printed pp. 124-129 and 138).
- Observed on the same emulated client: 21 two-dimensional controls (base formats alpha, luminance,
  luminance-alpha, RGB and RGBA, sized-format endpoints, nearest and linear, a two-level chain, repeat, clamp and
  border clamp) all read back the submitted pixels, with no GL error. Ordinary textured triangles with stored
  borders sampled correctly after a model correction. In the 3D cases the client raised `GL_INVALID_ENUM` (`0x500`)
  from `GL_TEXTURE_MIN_FILTER` before any mip level was uploaded, and `GL_INVALID_VALUE` (`0x501`) from a 4 by 4 by 4
  RGBA8 upload with border one. The layer producing these errors is not established.

### Public specification identities

- `SGIX_pixel_texture`: registry revision last modified 17 January 2017, extension number 499 (replacing the
  colliding number 15a). It maps pixel-group RGBA to fragment S, T, R, Q and picks fragment colour from the pixel
  group or the current raster colour; it does not give IMPACT's private Q-filter encoding or fourth-dimension
  arithmetic.
- `SGIX_impact_pixel_texture`: revision 1.2, 27 March 1997. It defines least- and most-significant alpha selection
  before the texture colour table and a two-pass fourth-dimension interpolation using ceiling and floor Q filters with
  framebuffer blending, so a probe that varies alpha must not assume plain S/Q and T/Q division.
- `texture4D.spec` in the GLX extension archive (`extension_info.tar.Z`, dated 15 March 1997, revision 1.25) defines the
  fourth extent, `TexImage4DSGIS` and Q wrapping but marks itself incomplete and leaves rasterisation unwritten; the
  current registry text for `SGIS_texture4D` is byte-identical to it.
- The registry enum map gives `0x8139` for `GL_PIXEL_TEX_GEN_SGIX`, `0x8189` and `0x818a` for the least- and
  most-significant alpha settings (`0x8187` and `0x8188` are reserved), and `0x8184` to `0x8186` for the Q filters.
  The generated headers of the period omit the IMPACT tokens.

## Open questions

- The meaning of bits 0, 1, 18, 19 and 22 of record `0x18a` on the board.
  Settling it needs a register manual or board tests of enabled and cleared
  draws with each alpha token and Q filter.
- The chip that receives record `0x18a`. See above.
- Why round and floor set the same bits, and the ceiling case.
- The encoding of the 4D extent, the physical layout of a volume texture in
  texture RAM, and the storage limit per texture. No source here gives them.
- The alpha lookup of an RGBA colour table, and the meaning of the other
  `texmode1` colour table values.
