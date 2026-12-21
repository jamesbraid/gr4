# MGRAS antialiased points and lines

What the published Octane graphics description says the board does to draw
antialiased points and lines, what it leaves open, and what would settle it.
The smoothing enable bits sit in the RE4 `aaline_config` register in
[devices/re4/registers.toml](../re4/registers.toml), graded inferred. The GL enable tokens are in
[gl-commands.md](../../software/opengl/gl-commands.md). This page is the prose and the open
questions.

Grades follow [AGENTS.md](../../AGENTS.md). Established means a published document
states it directly. Inferred means the evidence supports it and another reading
survives. Unknown means nothing held settles it.

## Sources

- OCTANE Technical Report, [octane-technical-report.pdf](../../references/documents/octane-technical-report.pdf),
  sections 4.4.1 to 4.4.4.2, printed pages 4-13 and 4-14. Stored unmodified; its
  SHA-256 is in the [sources index](../../references/documents/INDEX.md).
- OpenGL on Silicon Graphics Systems 007-2392-002, p. 379, as recorded in
  [board-facts.md](board-facts.md), fact 19. A different publication
  about IMPACT, not Octane.

## Points

- **Established.** An antialiased point is drawn over a 2 by 2 block of pixels.
  Each of the four pixels gets a blend weight from its distance to the point's
  position in sub-pixel space, measured from the pixel centre (4.4.3).
- **Unknown, the direction of the weight.** The report says the weights are
  "proportional to the distance" from the pixel centres. Read literally, the pixel
  farthest from the point gets the most weight, which is the reverse of the line
  rule in 4.4.4. The wording is probably loose. The filter shape and the weight
  table are not given.
- **Established.** Vertices keep 8 bits of fraction after projection (4.4.1), so the
  sub-pixel position the weights depend on is kept. The RE4's 8-bit subpixel
  precision is in [board-facts.md](board-facts.md), fact 27.

## Lines

- **Established.** An antialiased line is drawn two pixels wide. Pixels nearer the
  line in the minor axis get higher weights than the outer pixel (4.4.4).
- **Established.** RGB antialiased lines are blended by those weights. The report
  names the source-alpha, one-minus-source-alpha blend as the method for
  antialiased lines (4.4.2).
- **Established.** A colour-index antialiased line gets no blend weight. The
  hardware replaces the low four bits of the colour index with the weight, and the
  new index selects a ramp in the colour look-up tables (4.4.4).
- **Unknown.** How a weight is quantised into those four bits: the number of levels
  and the rounding. The report does not say.
- **Established.** Slope correction: pixel intensity is adjusted so a line looks
  equally bright at every angle (4.4.4.1). The method is not given.
- **Established.** End-point filtering: the weight is also adjusted along the major
  axis, using the sub-pixel position, so an endpoint fades from one pixel to the
  next rather than popping (4.4.4.2). The shape of the fade is not given. The
  diagnostic sets the instruction register's two line-endpoint flags exactly when it
  smooths a line, so they mark the ends for this handling (inferred; the bit positions are
  not placed, [zoom and line flags](../re4/zoom-and-line-flags.md#line-endpoint-flags)).
- **Inferred.** The diagnostic's smooth-line test loads a coverage table of 64
  weights counting down from 255 in steps of 4, twice, and 32 angle entries that are all
  equal. Read as a linear cross-section by distance in 1/64 pixel, weight `255 - 4k`,
  it reproduces all 27 stored pixels of its one smooth line; the stored line does not
  depend on angle. How the index rounds between 1/64 steps and what the second
  half of the table is for are unknown ([line draw](ide-raster-tests.md#line-draw-0x20897638)). This is one line at one
  slope, not the board's whole filter.

## Colour-index points

- **Unknown.** The report describes the four-bit substitution for lines only. It
  does not say whether a colour-index point substitutes the same bits.

## What the client library sends for smoothed points and lines

**Software expectation** (disassembly of the IRIX 6.4 `IP27GR532` `libGLcore.so` from patch 2379 and of the IRIX 6.5.30 `IP27GR532` `libGLcore.so`; neither binary is held in this repository, so these readings cannot be re-checked here). The held June 1998 base `IP28GR432` `libGLcore.so` agrees where it can be checked: its `__glMgrim_PointSize` (36 instructions, read in full) raises GL invalid operation when a context flag is 1 and GL invalid value for a size at or below its limit and otherwise stores the token `0x4d04` and the float size to the board's command window at `0x74080`, with no test of the smoothing state, and its strings carry `SOFT_WIDE_AA_LINES` and `SOFT_AA_POLYS` but not `SOFT_WIDE_AA_POINTS` (software expectation for that build). The client sends the point size to the board as token `0x4d04` whatever the smoothing state (`__glMgrim_PointSize`, 6.5.30 at `0xd9603f0`). The only host-side path for a smoothed primitive is switched on by an environment variable read when the context is created:

- `SOFT_WIDE_AA_LINES`: `__glMgrim_LineWidth` (`0xd9601f0`) and the `GL_LINE_SMOOTH` case of `__glMgrim_Enable` draw a smoothed line wider than one pixel on the host. This is the same in 6.4 and 6.5.30.
- `SOFT_WIDE_AA_POINTS` (6.5.30 only in the reading): when it is set, the size is over a threshold and `GL_POINT_SMOOTH` is enabled, `__glMgrim_PointSize` draws the point on the host, sends no `0x4d04` and sets a flag.
- `SOFT_AA_POLYS`: read at context creation; what it changes is unknown. Settled by finding where the context flag it sets is tested in the client's polygon and enable routines.

All three are unset by default, so a stock guest sends the board every smoothed point size and line width, and the board draws them. How it draws a size or width above one is **unknown**; would be settled by a framebuffer readback of a smoothed point and a smoothed diagonal line of width 1 and 3, or by a description of the board's wide-primitive handling. This bears on the width conflict below.

## Conflicts and gaps

- The Octane report says nothing about point size or line width beyond the 2 by 2
  block and the two-pixel line. Fact 19 in board-facts says wide antialiased
  lines are not done in hardware and wide antialiased points are, but it comes from
  a different publication about IMPACT. Neither settles the width behaviour of MGRAS
  boards. Reconcile by product before relying on either for a width.
- The RE4 fill-mode antialias enables are not placed. The
  [devices/re4/registers.toml](../re4/registers.toml) `fill_mode` entry says so, and this page adds no
  register.

## Open questions

| Question | What would settle it |
| --- | --- |
| Direction and shape of point weights, and of line weights beyond the diagnostic's one stored line | A readback of a smoothed point and a smoothed diagonal line on a board, compared with the 2 by 2 block and two-pixel line |
| Behaviour at point sizes and line widths other than 1 | A readback of smoothed points and lines at widths 1 and 3 on each board |
| Quantisation of colour-index weights, and whether points use them | A readback of a colour-index smoothed point and line against a known colour ramp |
| Shape of slope correction and end-point fade | Readbacks of lines at several angles, with endpoints at known sub-pixel positions |
| Interaction with line stipple | A readback of a stippled smoothed line |
