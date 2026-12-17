# MGRAS raster arithmetic reference

What the held material says about the arithmetic of the IMPACT raster path (RE4 setup and span walk, PP1 pixel
operations, TE1 and TRAM texturing) and what it leaves open, one row per pipeline stage. It records facts
only. It does not say how to build a model.

Grades. **Established**: a published SGI document states it, or a shipped binary shows it directly.
**Software expectation**: what shipped software or a shipped diagnostic assumes the board does (a value written, a
mask tested, a comparison made); it is not a measurement. **Inferred**: follows from the above by stated
reasoning and another reading survives. **Unknown**: nothing held settles it. The project legend in
[AGENTS.md](../../AGENTS.md#7-published-documents) has no separate software-expectation grade; the rows
here would be "established" there when read from a binary, and this page keeps them apart because the claim is about the
software, not the silicon. "Header" below means a comment in the named `devices/` header, whose own grade applies.

Scope. Indigo2 IMPACT and Octane MGRAS boards (RE4 raster engine, PP1 pixel processor, TE1 texture engine with TRAM).
Facts about other families (InfiniteReality, VPro) do not transfer and none is used. No physical board was read.
The repository's own earlier pages and headers were taken as they stand, and their grades were not re-derived. The 6.5.7 IRIX
source of the diagnostic was read only for the small tests' expected arrays and draw sequences; those rows say so.

## Sources

- Octane Technical Report, [octane-technical-report.pdf](../../references/documents/octane-technical-report.pdf),
  chapter 4 (printed pages 4-8 to 4-17). Cited as "Octane report".
- Octane IDE Reference Guide 108-0217-002 ([hardware-references](../../references/documents/INDEX.md)), the
  diagnostic transcript on printed pages 7-12 to 7-14. Cited as "IDE guide".
- OpenGL on Silicon Graphics Systems 007-2392-002, chapter 16 (printed pages 378-384). Cited as "OpenGL guide".
- Repository headers and pages: [RE4.h](../re4/RE4.h), [PP1.h](../pp1/PP1.h), [TE1.h](../te1/TE1.h),
  [GE11.h](../ge11/GE11.h), [HQ3.h](../hq3/HQ3.h), [antialiasing.md](antialiasing.md),
  [texture-path.md](../te1/texture-path.md), [2d-transactions.md](../re4/2d-transactions.md),
  [gl-commands.md](../../software/opengl/gl-commands.md), [board-facts.md](board-facts.md).

## Table

Settling routes name what is cheapest first. "Diag" is the shipped Octane standalone diagnostic (`ide`, IP30 build), whose
test routines are named in the IDE guide transcript (`mg_color_tri`, `mg_z_tri`, `mg_points`, `mg_lines`,
`mg_stip_tri`, `mg_logicop`, `mg_dither`, `mg_tex_poly`, `mg_notex_poly`, the alpha-blend and scene tests with
per-PP1 CRC checks). The diagnostic (IRIX 6.4 disc, IP30 build, sha256 `43237354...`) compares
read-back pixels with stored expected tables, and its "CRC" values are plain 32-bit sums of those tables. It holds no model
of the board's arithmetic. What it settles is on [ide-raster-tests.md](ide-raster-tests.md); rows below cite it as "Diag".
The three TE1 render checksums in [te1/registers.toml](../te1/registers.toml) are in the same program (the one-TRAM revision B
value is `0xbdfc48fc`).

### 1. Vertex snap and setup

| Fact | Grade | Source | Settle |
|---|---|---|---|
| RE4 computes X and Y with 8 bits of subpixel precision; vertices keep 8 fraction bits after projection | established | Octane report 4.2.3 p. 4-8, 4.4.1 p. 4-13; [board-facts.md](board-facts.md) fact 27 | n/a |
| Window X, Y reach the RE4 as single-precision floats biased by +49151.5, so the 23-bit mantissa holds a 24.8 fixed-point position | software expectation | Diag `0x208673a0` to `0x208673c8` (the host setup adds the double 49151.5, converts to single and sends the bit pattern); [RE4.h:286-296](../re4/RE4.h), [GE11.h:459-462](../ge11/GE11.h) agree. Second shipped program, independent of the microcode reading | n/a |
| The add of the bias rounds to the 1/256 grid in the float ALU; the ALU rounding mode (nearest, truncate) | unknown for the GE ALU. The diag's host add is a double add then `cvt.s.d` in the FPU's current mode, which the routine does not change (nearest unless set elsewhere, not checked) | Diag `0x208673b0` | Operand-level trace of the triangle setup module (`trigeom`, [GE11.h:299](../ge11/GE11.h)) with a vertex at an exact half step (n + 1/512) |
| What the +0.5 of the bias means (pixel centre convention, or a rounding offset) | inferred: the bias is 49152 - 0.5, so the stored position is the diag's input coordinate minus half a pixel. The stored triangle images cover a pixel when its centre `col + 0.5` is inside, consistent with a centre convention | Diag `0x2081c608` tables ([ide-raster-tests.md](ide-raster-tests.md)); the y origin of the tables is not pinned | A primitive at a known sub-pixel position read back |
| Rounding when the geometry stage snaps window X and Y (truncate, nearest or floor) | unknown, see the ALU rounding row above; the grid is 1/256 (the 12.8 style format of other boards is 24.8 here) | n/a | Same trace |
| The geometry stage clips Z as well as X and Y: the six planes of the view volume (near and far included) plus up to six user planes | established (published statement); guard-band and exact clip arithmetic unknown | Octane report 4.4.11 p. 4-18 and 4.2.2 p. 4-7 | Clip-module trace with a primitive crossing the far plane |
| Whether a vertex's 1/w reaches the raster engine: S/W, T/W and 1/W are iterated by the texture engine from per-vertex values the geometry stage sends; colour does not use it (section 3) | inferred | [TE1.h](../te1/TE1.h) register set; section 10 | Setup-write trace of one textured triangle |
| Edge slopes are signed 64-bit s.24 values, computed by the GE as `(dx)/(dy)` with float division from a reciprocal seed | inferred | [RE4.h:296-299](../re4/RE4.h), [GE11.h:447, 455, 468](../ge11/GE11.h) | Microcode trace; reciprocal seed table accuracy needs the ROM, not held |
| 2D integer lines and blocks take integer coordinates; a block's end register is the inclusive last column and row | software expectation | [2d-transactions.md:45](../re4/2d-transactions.md) (public OpenBSD driver) | n/a for the 2D path |

### 2. Edge and tie rule

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Spans are walked down in -Y from the top vertex; the top scanline is `floor(cw.y)` and each edge starts at `x = cw.x + dxdy * (cw.y - floor(cw.y))` | inferred | [RE4.h:301-304](../re4/RE4.h) (microcode reading) | Setup-write trace plus one triangle readback |
| First pixel of a span is `ceil(x0)` for left-to-right spans and `floor(x0)` for right-to-left | inferred | [RE4.h:310-311](../re4/RE4.h) | Same |
| The right end of a span at an exact pixel-centre tie | software expectation: excluded (the stored table is the diag's expected image) | Diag `mg_color_tri` red table, row for y = 11 where the edge x = 11.5 gives 11 pixels, not 12; all 16 rows match the centre-strictly-inside rule | n/a |
| Which of a shared left, top or bottom edge owns an exact-centre sample | unknown | no table row puts a centre exactly on a left, top or bottom edge (left edge at x = 0 against centres at 0.5; apex row empty) | Two adjacent triangles sharing an edge through a pixel centre, read back |
| Each RE4 owns alternate scanlines (`y % numRE4s`) | software expectation | [PP1.h pixel memory layout](../pp1/PP1.h); [two-re.md](two-re.md) | n/a |

### 3. Colour and alpha interpolation

| Fact | Grade | Source | Settle |
|---|---|---|---|
| R, G, B and A are iterated in 12 bits | established | Octane report 4.2.3 p. 4-8 | n/a |
| Register format 12.12: start value is `c * 0xFFF000` (12-bit integer part, 12 fraction bits) | software expectation | Diag host setup pool holds `16773120.0` (`0xFFF000`) and `2^24` at `0x209321b0`, `0x209321a0`; [RE4.h:309](../re4/RE4.h) (GE11 microcode reading) agrees | n/a |
| Colour is a screen-space plane equation (`dre = dr/dy + trunc(dxdy0) * drx`, minus `drx` when direction and slope sign disagree); no per-pixel 1/w for colour | inferred | [RE4.h:309-314](../re4/RE4.h); [GE11.h:468](../ge11/GE11.h) | Setup trace of a triangle with unequal w; readback of a wide triangle |
| Reduction of the 12-bit iterated value to an 8-bit store (truncate or round); clamp behaviour at the ends | inferred (fit to the diag's stored tables): neither. The iterated value is rounded to 12 bits, scaled to 8.4 and dithered with the Bayer matrix in section 13 (172 pixels per ramp, 0 mismatches); constants 0.5 and 0.75 alternate between the two neighbouring levels. Whether dither was enabled by the test's state, or is the store's behaviour, was not decoded | Diag `mg_color_tri` tables ([ide-raster-tests.md](ide-raster-tests.md)); the diag's constant-colour routine `0x20835714` is `trunc(c * 4095)`, `y = x - (x >> 8)`, fields `y >> 4`, `(y >> 4) + 1` and `y & 0xf` | End clamp: a ramp that reaches 1.0; the dither enable state |
| Where the colour plane is sampled | inferred (fit to the diag's stored tables): the stored ramps fit the exact plane at `x = col`, `y = row + 1` with mean error under 0.05 level on all three channels | Diag `mg_color_tri` tables; slope quantisation not modelled | n/a |
| Alpha is iterated like colour | inferred | [RE4.h:309-314](../re4/RE4.h) (`dae`, `dax` in the same list) | Same trace |

### 4. Depth interpolation, store, rounding

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Z is iterated in 24 bits | established | Octane report 4.2.3 p. 4-8 | n/a |
| Z registers hold the value times `0x1000` as a 64-bit pair, with the same plane-equation stepping as colour | inferred | [RE4.h:316-318](../re4/RE4.h) | Setup-write trace |
| Stored form: a 32-bit ZST word, depth in bits 23:0, stencil in 31:24; `glReadPixels` depth returns `Z << 8 | Z >> 16` | software expectation | [PP1.h](../pp1/PP1.h) ZST comment; read from the 6.5.22 library and kernel | n/a |
| Depth clear value is a 24-bit integer | software expectation | [GE11.h:720](../ge11/GE11.h) (state address 0xB86) | n/a |
| Rounding of the float-derived Z start and slopes to 24 bits, and of per-pixel accumulation | unknown | none held | Diag `mg_z_tri` expected CRC; or a depth readback of a slanted plane at known coefficients |
| Depth comparison encodings (NEVER..ALWAYS 0-7); depth write enable | software expectation | [PP1.h Z mode](../pp1/PP1.h), [GE11.h:703](../ge11/GE11.h) | n/a |
| Whether depth can be stored as float (the PP1.h pipeline comment says "24-bit integer or floating Z") | unknown | the comment has no cited source | Search the library's Z mode writer for a second format |
| Polygon offset arithmetic (the token carries a factor and a bias, plus a third word of unknown meaning) | unknown | [gl-commands.md](../../software/opengl/gl-commands.md) glPolygonOffset row | Depth readback of an offset triangle against a plain one |

### 5. Stencil

| Fact | Grade | Source | Settle |
|---|---|---|---|
| 8 stencil bits per pixel, held in the depth buffer word | established | Octane report 4.4.10 p. 4-17, p. 4-12; the word layout is in the next row | n/a |
| Function 0-7 and op encodings KEEP 0, ZERO 1, REPLACE 2, INCR 3, DECR 4, INVERT 5; reference 8 bits, value mask and write mask 8 bits | software expectation | [PP1.h](../pp1/PP1.h) stencil constants; [GE11.h:699-702](../ge11/GE11.h); [gl-commands.md](../../software/opengl/gl-commands.md) | n/a |
| INCR and DECR saturate or wrap at 255 and 0 | unknown | none held | Diag stencil step in `mg_z_tri` or a 256-pass readback |
| Order of stencil, depth and alpha tests, and what each failure writes | inferred | [PP1.h:51-53](../pp1/PP1.h) lists alpha, stencil, depth in that order; the Octane report p. 4-12 names the PP1 operations without an order | A pass that fails alpha but would pass stencil, read back |

### 6. Alpha test

| Fact | Grade | Source | Settle |
|---|---|---|---|
| The pixel processor performs the alpha test | established | Octane report p. 4-12 | n/a |
| Reference value is sent as a 12-bit fraction (`/4095`), function 3 bits (`func - 0x200`) | software expectation | [GE11.h:705](../ge11/GE11.h), [gl-commands.md](../../software/opengl/gl-commands.md) | n/a |
| Compare is made against the 12-bit iterated alpha or an 8-bit reduction; whether the comparison for equal values includes the least bit | unknown | none held | Diag alpha-blend scene against a replay; or a ramp readback with reference values around a step |

### 7. Blending

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Source and destination alpha blending with user-chosen factors; extended equations: min, max, subtract, reverse subtract, logic op as an equation; constant colour and constant alpha as factors | established | Octane report 4.4.2 p. 4-13 | n/a |
| Blend factor encodings 0x0-0xC (zero, one, dst colour, ... constant alpha), source in bits 3:0, destination in 7:4 | inferred | [PP1.h](../pp1/PP1.h) header, no binary citation there | Library blend-factor writer; diag alpha-blend test setup |
| Constant colour held in two registers (0x16B red and green, 0x16C blue and alpha); width per component | unknown | [PP1.h:76-77](../pp1/PP1.h) names them; width not placed | Library `glBlendColorEXT` token handling in the geometry microcode |
| There are more 8-bit than 12-bit internal blenders, so 12-bit components blend at a lower rate; fog uses the same blenders | established | Octane report 4.2.3 p. 4-8 | n/a |
| Which chip blends: the report says the RE4 does texture-environment, fog and alpha blending (4.2.4 p. 4-9) and the PP1 does blending (p. 4-12) | unknown (the two published statements disagree) | Octane report | A diag trace that shows which register set the alpha-blend test programs ([PP1.h](../pp1/PP1.h) places the factors in the PP1 range) |
| Multiply width, rounding of `(a * b) / 255` or `/ 4095`, and clamp; whether the blended store dithers | unknown for the multiply; the store dithers, inferred: the diagnostic's stored blend table (`alphablend_array`) holds exact half-level results (0xe5 against 0xe6, 0xb2 against 0xb3, 0x7f against 0x80) that alternate between two neighbouring values pixel by pixel, and the alpha byte alternates 0x9f and 0xa0, so the intermediate is wider than 8 bits and the 8-bit store is dithered as in section 13 | IRIX source (the diagnostic's expected array); not a model of the board | Diag alpha-blend CRC, replayed with each rounding; or a readback with source and destination values chosen to split the rounding rules |

### 8. Logic ops

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Sixteen operations in fill-mode bits 29:26 with an enable at bit 2 (0 clear, 3 copy, 5 no-op, 6 xor, 0xA invert, 0xF set, and the rest of the standard set) | software expectation | [PP1.h:140, 241-257](../pp1/PP1.h); GL op is sent as `op - 0x1500` ([gl-commands.md](../../software/opengl/gl-commands.md)) | n/a |
| Logic op is also a blend equation that applies a bitwise operation to each source and destination component | established | Octane report 4.4.2 p. 4-13 | n/a |
| Whether the op acts on the 8-bit component, the 12-bit component or the stored bits, and how it interacts with blend and the write mask | software expectation (weak): `mg_logicop` loops 16 operations by 3 inputs, sets the operation in fill-mode bits 29:26 (mask `0xc3ffffff`) and compares 48 read-back words under `0x00ffffff`, so the check covers 24 colour bits and not alpha. Its expected words are in [ide-raster-tests.md](ide-raster-tests.md#expected-arrays-of-the-small-tests): the pixels are written in 12-bit colour-index mode and read back through the colour map, and each result is the operation applied to the stored index bits (for example xor of `0x3f` on `0x5f` gives index `0x60`). So for this test the op acts on stored bits; direct-colour pixel types and the interaction with blend and write mask are unknown | Diag `0x208694fc` | A logic-op draw on an RGB window read back, with a blend and a partial write mask enabled |

### 9. Fog

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Fog is computed per pixel in hardware with 8 bits of precision and blended with the pixel colour from span iteration; linear, exponential and exponential-squared run at the same speed | established | Octane report 4.4.8 p. 4-16 | n/a |
| The texture colour tables (three 256-entry, 8-bit) are shared with the fog look-up table, so they cannot be used together | established | Octane report 4.2.3 p. 4-8 | n/a |
| Fog is looked up from a table per pixel, driven by an iterated value | inferred | [TE1.h:409-411](../te1/TE1.h) (reading of the report) | Library or microcode search for a 256-entry fog table write |
| The client sends only fog mode, density, start, end, colour and index tokens (0x068, 0x0B4-0x0B9) and the geometry engine keeps them (state 0xB42-0xB4A); there is a `fog` microcode module (index 0x043 of `mgras_geif.u`). So the factor or table is built in the geometry engine, not by the host | inferred | [HQ3.h:1036-1051](../hq3/HQ3.h), [GE11.h:294, 718-719](../ge11/GE11.h) | Decode the module 0x043 microcode with the GE11 Ghidra processor, looking for exp, exp2 and the output register |
| Fog colour sits in RE4 registers 0x144, 0x145, with the layout of the background colour (12 bits a component) | inferred | [RE4.h:143-157](../re4/RE4.h) | Library fog-colour writer |
| Whether the factor is per vertex and iterated, or per pixel from Z; the table index width and clamp; rounding of the final blend | unknown | none held | Module 0x043 trace; diag fog scene if one exists |

### 10. Texture coordinate interpolation and LOD (TE1)

| Fact | Grade | Source | Settle |
|---|---|---|---|
| The texture engine interpolates texture coordinates, does the perspective division, computes LOD and sends addresses to the TRAM | established | Octane report 4.2.4 p. 4-9 | n/a |
| Perspective correction covers 1D and 2D textures only; 3D textures are neither perspective-corrected nor mipmapped | established | Octane report 4.4.9.2 p. 4-16 | n/a |
| Iterated quantities are S/W, T/W and 1/W (R/W absent), with edge, X and Y derivatives, written as upper and lower register halves | inferred | [TE1.h:37-41, 524-552](../te1/TE1.h); [TE1.h:119](../te1/TE1.h) | Setup-write trace of one textured triangle |
| Width and fixed-point format of the S/W, T/W and 1/W iterators, and precision of the division | unknown | The diagnostic's register masks give widths (25-bit upper halves, 26-bit lower halves) in Origami's reading of the shipped diag; that reading is a lead here, not a source | Read the diag register table; trace one textured triangle's setup words |
| LOD is derived from the screen derivatives of the iterators; the client sends only a minimum LOD (times 64, six fraction bits) and a last level | inferred | [texture-path.md:218-227](../te1/texture-path.md) | n/a |
| LOD arithmetic: derivative estimate, log2 approximation, fraction bits, rounding between levels | unknown | none held | Diag LOD and magnification checksums (te1 registers.toml carries the three render checksums only); a trilinear ramp readback |
| Repeat and clamp wrap per axis; wrap addressing arithmetic is the client's description, not the board's | inferred | [texture-path.md:213-216](../te1/texture-path.md) | Texture readback at coordinates just past an edge |

### 11. Texture filtering (TRAM)

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Linear, bilinear and trilinear: four and eight texels a pixel; the TRAM fetches, filters and returns up to two filtered texels a clock | established | Octane report 4.2.4-4.2.5 pp. 4-9 to 4-10 | n/a |
| Texels are 1-4 components of 4, 8 or 12 bits; texture colour tables are three 256-entry 8-bit tables applied after filtering | established | Octane report 4.4.9.2 p. 4-17 | n/a |
| Texture environment (modulate, decal, blend, replace through modulate) is applied in the RE4, with 12-bit environment colour | software expectation | [texture-path.md:230-247](../te1/texture-path.md) | n/a |
| Filter weight width and rounding; whether trilinear is bilinear in two levels then linear; the RE4 texture-modulate multiply width | unknown | none held | Diag texture render checksums against a replay (the three values in te1 registers.toml); a trilinear ramp readback |
| How 8-bit host components reduce to a 4-bit kept format, and 16-bit halfwords to 12 bits | unknown (the client's own rounding is software expectation) | [texture-path.md:147-149, 343](../te1/texture-path.md) | Physical render of a texture whose components differ only in low bits |

### 12. Line and point rules

| Fact | Grade | Source | Settle |
|---|---|---|---|
| Antialiased point: 2 by 2 block of pixels weighted by distance in sub-pixel space | established | Octane report 4.4.3 p. 4-13; [antialiasing.md](antialiasing.md) | n/a |
| Antialiased line: two pixels wide, weights by minor-axis distance, slope correction, end-point filter along the major axis; colour-index lines replace the low four index bits with the weight | established | Octane report 4.4.4 p. 4-14; [antialiasing.md](antialiasing.md) | n/a |
| Weight direction for points, quantisation of the four-bit weight, slope-correction and end-fade shapes | unknown. The diag's only point datum is its expected array: one antialiased point at (2, 2) stored as a 2 by 2 block one row above its integer position, alpha about one half in one column and zero in the other (colour written in both), which is one point and gives no weight law | [antialiasing.md](antialiasing.md) open table; [ide-raster-tests.md](ide-raster-tests.md#expected-arrays-of-the-small-tests) | Readbacks of smoothed points at several known sub-pixel offsets |
| Smooth-line coverage across the line: a linear cross-section `255 - 4k` by distance in 1/64 pixel, blended as source alpha over a zero destination in 12 bits, reproduces all 27 pixels of the diag's one smooth line; the 32 angle entries it loads are all equal | inferred (a fit to one stored line) | Diag `mg_lines` table and coverage loader `0x2083bccc`, [ide-raster-tests.md](ide-raster-tests.md#line-draw-0x20897638) | A smooth line at other slopes and sub-pixel offsets read back |
| A float-endpoint line stops one pixel short of its second vertex, while an integer line draws both end pixels unless fill-mode bit 10 is set | inferred | the diag's stored lines, [ide-raster-tests.md](ide-raster-tests.md#line-draw-0x20897638) | Lines read back toward smaller coordinates and with bit 10 set |
| Wide antialiased lines are not done in hardware; wide antialiased points are | established | OpenGL guide p. 379; [board-facts.md](board-facts.md) fact 19 | n/a |
| Smoothed GL lines use fractional start and end registers plus a sub-pixel adjust; smooth enable at bit 0 and line width in subpixel units at bits 7:1 of the config register | inferred | [RE4.h:87-93, 456-457](../re4/RE4.h) | Library writer for `GLINECONFIG` |
| Integer lines: Bresenham with a rounding option bit in the master config (bit 4) and a skip-last-pixel option (fill mode bit 10) the X server sets for cap style | software expectation | [RE4.h:332, 353](../re4/RE4.h) | n/a |
| Diamond-exit or other pixel-ownership rule for aliased GL lines; point footprint for aliased points of size above one | unknown. The diag's plain and X points each land on their own single pixel, and its aliased lines lie on axes or one slope, so none discriminates a rule | [ide-raster-tests.md](ide-raster-tests.md#expected-arrays-of-the-small-tests) | A readback of a line crossing a diamond boundary and of points of size 2 and 3 |
| Line stipple repeats per pattern bit; polygon stipple is 32 by 32 | inferred | [RE4.h:347-351](../re4/RE4.h), [GE11.h:695, 729](../ge11/GE11.h) | Diag `mg_stip_tri` |

### 13. Dither

| Fact | Grade | Source | Settle |
|---|---|---|---|
| The pixel processor performs dithering | established | Octane report p. 4-12 | n/a |
| GL dither enable is state 0x1FC bit 0 in the geometry engine; the enable token carries 3 to enable and 0 to disable | software expectation | [GE11.h:697](../ge11/GE11.h), [HQ3.h:996](../hq3/HQ3.h), [gl-commands.md](../../software/opengl/gl-commands.md) | n/a |
| No pixel-processor fill-mode bit for dither has been found | inferred | [PP1.h:194-197](../pp1/PP1.h) (header) | Library token handler for 0x067 and the registers it writes |
| The dither pattern and size | inferred (fit to the diag's stored tables): 4 by 4 ordered, the classic Bayer matrix (rows 0 8 2 10, 12 4 14 6, 3 11 1 9, 15 7 13 5), unshifted, indexed by framebuffer row and column mod 4. The 8.4 value (`y = x - (x >> 8)` of the 12-bit iterated value, rounded to 12 bits) carries to the next level when its four fraction bits exceed the entry. All 516 channel samples of the three colour ramps and the lines table's purple column reproduce; the samples bound some cells to a few values, so the matrix is the canonical member of a small family, and an offset of minus half a 12-bit step with a not-less-than compare fits as well, so the split between bias and compare is not pinned | Diag `mg_color_tri` and `mg_lines` tables ([ide-raster-tests.md](ide-raster-tests.md)); `mg_dither` (`0x2086a15c`) and `mg_xblock` expected arrays, from IRIX source ([ide-raster-tests.md](ide-raster-tests.md#expected-arrays-of-the-small-tests)): the matrix row 0 reproduces all 14 dithered ramp columns and a strict greater-than compare reproduces the 0.5 grey checkerboard in all four matrix rows (software expectation) | A gradient readback on a board at known coordinates |
| Which pixel types the dither applies to (8-8-8-8, 12-bit, 4-4-4-4) | unknown. Only the 8-8-8-8 colour tables were fitted | Diag compare mask `0xfff0fff0` for a 4-4-4-4 style format gives no dither information | Same |

## What a model can and cannot take from this page

- Established with numbers: 8 subpixel bits, 12-bit colour iteration, 24-bit depth, 8-bit stencil, 8-bit fog
  precision, 8 versus 12 bit blenders, perspective-correct 1D and 2D textures only, trilinear filtering through
  TRAM, 2 by 2 antialiased points and 2-wide antialiased lines.
- Software expectations: the register and token encodings, the ZST word, the alpha reference format, the 16
  logic ops, the 2D inclusive block end.
- From the diagnostic's stored images ([ide-raster-tests.md](ide-raster-tests.md)): the right-edge tie is excluded, colour is
  a dithered store with a fixed Bayer 4 by 4 threshold pattern after rounding the iterated value to 12 bits, and the setup bias and colour start scale are what
  the microcode reading said. Everything else (setup snap in the GE ALU, left, top and bottom ties, blend multiply, depth and
  stencil rounding, LOD and filter weights, fog, point and line ownership) is still unknown: the diagnostic holds no board model, and
  the expected arrays for points, logic op, dither and the block test are in the test page; the polygon tests' arrays were not located.

## Questions asked about other graphics families

Several questions reached this repository that concern a board it does not cover.
IMPACT answers are in the sections above; the rest belong to the sibling repositories.

- The vertex bus with 12.8 fixed-point window coordinates and a "geometry board"
  (does 1/w cross the bus, is colour perspective-corrected, snapping rounding, Z
  clipping) is the KONA family: see [kona](https://github.com/jamesbraid/kona). IMPACT's answers are in
  section 1 (snap on a 24.8 grid, Z clipped by the geometry stage), section 3
  (colour is linear in screen space) and section 10 (S/W, T/W, 1/W iterated).
- The 0x1017 clear-select operand, the geometry-program words of the small 128 by 64
  frames and the vendor-frame blend residue come from VPro (Odyssey) command
  streams, not IMPACT: see [odsy](https://github.com/jamesbraid/odsy). This repository
  holds no IMPACT meaning for a 0x1017 select; the IMPACT blend arithmetic is in section 7.

## Open items

Listed with their settling route in [questions/README.md](../../questions/README.md), entry 21.
