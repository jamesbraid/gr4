# MGRAS GL client: polygon stipple upload, clip queries and colour-index lighting

Small client behaviours of the stock IRIX 6.5.30 OpenGL client (`IP27GR532` `libGLcore.so`, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`, 3,567,976 bytes) on an SI with texture option
in an Origin 2000. Each section says what the client sends or computes, from the binary and from decoded streams of
model runs (an emulator running the stock client: what the client sends, never what a board does). The wider
command stream is in [the GL command stream](gl-commands.md) and [per-call details](gl-command-details.md).

Also searched as: `glPolygonStipple` upload, header `0x00004e80`, `__glMgrLoadPolygonStippleRAM`, pixel clipping
queries `0x28c` `0x28e`, raster registers `0x113` `0x114`, draw-pixels clip adjustment, colour-index lighting,
`GL_COLOR_INDEXES` material, index lighting equation, indexed lighting probe, `sgi_gl_index_value`.

## Polygon stipple upload

The pattern sender at `0xd96d9b0` through `0xd96d9ec` emits header `0x00004e80` followed by 32 consecutive 32-bit
words: a 128-byte payload sent in ascending memory order. **Established** (read from the binary). The header
decodes as class-zero opcode `0x4e` with a 128-byte (`0x80`) payload; the load loop sends each pair of words in ascending order. A public probe
using `glPolygonStipple` with unpack alignment one and `GL_UNPACK_LSB_FIRST` true showed these complete packets in a
model run:

| Pattern | Payload |
| --- | --- |
| zero | 32 zero words |
| alternating rows | `0xaaaaaaaa`, `0x55555555`, repeated |
| sparse asymmetric | words 0, 1, 2 are `0x80000000`, `0x40000000`, `0x20000000`, word 31 is `0x1`, others zero |

The sparse input sets only pixels (x, y) = (0,0), (1,1), (2,2), (31,31). It distinguishes row reversal from bit
reversal: **observed** payload word zero is input row zero, and payload bit 31 is column zero. A consumer that wants
bit zero as column zero reverses the bits of each word without reordering rows. The client's own unpack conversion
precedes this transport; other client revisions and unobserved upload forms are unknown. The public OpenGL 1.2.1
rule is a 32 by 32 bitmap sampled with window coordinates modulo 32. What the board does with the pattern (physical
storage, which rows the two engines own) is unknown.

## Pixel clipping queries

When pixel texture is enabled the client queries two dynamically indexed table entries with arguments `1, 1`;
in the captured run they are `0x28c` and `0x28e` (the draw-pixels entry spans `0xd969ab0` to `0xd96a524`). The client
sign-extends each answer's high and low halves. The second answer participates in Y cropping: for positive unit
zoom a negative adjustment is `min(low - exclusive_image_end + 1, 0)`, and a positive lower-edge adjustment is
`max(high - image_start, 0)` (**established** client arithmetic at `0xd969d84`-`0xd969ec4` and from `0xd96a4d8`).
Parallel X calculations begin at `0xd969ee8`; their effect on the transmitted width is unverified.

A zero Y answer trims a two-row input to one row at raster Y zero and to zero rows at raster Y one: a corner draw
sends two pixels in one row, while the default position sends no input draw. Ordinary pixel drawing is unaffected
(it succeeds through the independent X11 drawable read).

The same client first writes raster triples `(0x113, 3, 0x28c)` and `(0x114, 3, 0x28e)` for its four-by-four drawable
(**observed**). That each query returns the programmed packed clip word of the corresponding register is
**inferred**. Neither the record's third word nor the query index is a raster register address. A real
matching-board query capture or a decoded GE program would settle the register-to-query association.

## Single-row XImage reads

The words below are those of a one-pixel (1 x 1) XImage request, which the client widens to a two-pixel native unit. It
writes to `XFRSIZE`, `XFRCOUNTERS`, `XFRMODE` and `XFRCONTROL` the values `0x00010002`, `0x00010002`, `0x00010080` and
`0x0000000a`; the sequence written to the command window `0x120400` is `0x19530400010002`, `0x19580400010002`,
`0x19590400010080`. The data-port reads at `0x2d1c0` and `0x2c1c4` that follow returned `0xff` and `0xff` in a successful
model run and zero in a failed one.

A genuine two-pixel (2 x 1) XImage request sends the same endpoint words, size and counters but the mode word `0x80`
(`0x19590400000080`). So `0x00010080` belongs to the padded 1 x 1 read and `0x80` to the 2 x 1 read: bit 16 of the mode
word is a stride skip of 4 bytes ([transfer mode](../../devices/re4/transfer-mode.md)), which fits a one-pixel row read as
an eight-byte unit. An earlier version of this page attributed the `0x00010080` words to a two-pixel request; the primary
traces of the two requests, taken in one probe run, settle it. Software expectation, from words the IRIX 6.5.30 client and
X server sent in model runs, not from a board; what the board returns is unknown. The full 2 x 1 sequence and the
single-buffered 1 x 2 and larger multirow comparisons are in
[client pixel read](client-pixel-read.md#ximage-reads-the-x-servers-path). Would be settled on the X server side by the
routine that writes register `0x159` for a small frame-buffer read (`mgrasReadImage12` and `mgrasReadImage24` in the
server module), which gr4 holds only for the older Indigo2 module.

## Colour-index lighting

The standalone `mgras_indexed_lighting` probe checks the public OpenGL 1.2.1 colour-index lighting equation (section
2.13.5, printed pages 53 to 54) against the client's results. These are the public software rules, not board
arithmetic: native MGRAS arithmetic, index-buffer precision beyond the tested values and board revision are not
measured, and no MGRAS command encoding is established for them.

With material indexes `am`, `dm`, `sm`, scalar diffuse intensity `d` and specular intensity `s`, per enabled light
the diffuse and specular RGB reduce to scalars by `0.30 R + 0.59 G + 0.11 B`; `s0 = min(s, 1)` and
`c0 = min(am + d * (1 - s0) * (dm - am) + s0 * (sm - am), sm)`. The direction product is `max(dot(n, VP), 0)`
(section 2.13.1), so perpendicular and negative-facing normals give zero diffuse and specular terms even at zero
shininess; two-sided lighting applies the same rule to the back material. The controls the probe uses:

- front material `(am, dm, sm) = (2, 6, 10)`, a directional light with diffuse and specular 0.5 and a +Z normal:
  `d = 0.5`, `s = 0.5`, index `2 + 0.5 * 0.5 * 4 + 0.5 * 8 = 7`; the same at a lit point and at the current raster
  position;
- `d = 0.5`, `s = 0.25` with `(2, 6, 10)` gives 5.5;
- a two-sided back face uses the back ambient index; a one-sided back face uses the front material; an unlit point
  or raster position keeps the current index;
- the perpendicular-normal and reversed-normal controls use ambient indexes 2 (front) and 4 (back); a reversed normal
  under two-sided lighting applies the same clamped direction product to the back material, so it yields 4;
- the result is capped at `sm` (a public-equation property, also checked) and is
  independent of the RGBA ambient material and light state;
- per-vertex indices are masked by the visual's index width before interpolation: with 8-bit indices 256.5 becomes
  0.5 and 255.5 stays 255.5, and their interpolation at the chosen pixel gives 197.7265625 (index 197), where
  interpolating first would give 255.7265625 (index 255); the probe accepts a one-index interval because the
  specification does not promise fractional precision for colour-index storage and readback.

The probe requests a colour-index visual of at least eight bits, skips (exit 77) when none exists or when the
context reports fewer than eight or more than 21 index bits (the upper bound keeps quarter-index values exact in a
`GLfloat` wrap test). Whether the board's geometry engine applies this equation, and how it rounds the index, is
unknown; settled by pixels of a lit colour-index primitive on a real board, or the GE program.

Public references for the probe: OpenGL 1.2.1 sections 2.13.1 (colour-index material and lighting state, printed pages
45 to 48), 2.13.5 (printed pages 53 to 54) and 2.13.6 (raster position, printed page 54). The probe also keeps the
window open for up to 300 seconds on request (`--hold-seconds N`); a missing display or visual, or an index width
outside 8 to 21 bits, skips with exit 77, while context or window creation failure is an error. The checks read GL
state and framebuffer contents of the selected server and visual: they do not measure the X colormap's displayed
colours or index-buffer precision beyond the tested values.
