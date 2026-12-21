# MGRAS visual buffers

What the published Octane graphics report says about the frame buffer building
blocks, the visuals built from them, and the stereo modes. These are the
report's tables, not measurements of a board. The sections after the report's
tables record what the stock IRIX client and X server did when run against the
model (software expectations), and the colour chain and the 10-bit question.

## Sources and grades

The source is the OCTANE Graphics Architecture technical report, copyright 1997
Silicon Graphics, stored unmodified as [octane-technical-report.pdf](../../references/documents/octane-technical-report.pdf).
Page citations use the printed page numbers, with PDF page numbers in brackets.
Each fact is graded **established** as a published statement. Where the report
only says what a model offers, that is all the fact claims.

## Building blocks

The frame buffer is built from two kinds of block: 36-bit buffers and 9-bit
buffers (section 4.4.14, p. 4-20 [PDF 87]). Every visual is some combination of
them. **Established.**

Each 36-bit buffer can take one of these identities (p. 4-20 [PDF 87]):

- 12/12/12 RGB, single buffer
- 8/8/8/8 RGBA, single buffer
- 5/5/5/1 RGBA, double buffer
- 4/4/4/4 RGBA, double buffer
- 12-bit colour index, double buffer
- 24-bit depth and 8-bit stencil (ZST)

The 9-bit buffer is used only for an 8-bit colour-index overlay (p. 4-21 [PDF 88]).

The bits that a buffer's identity does not use are spare. The report says they
identify screen regions that need special interpretation at scan-out, and they
carry tagged fast clears. It does not give their register encoding or their
physical layout. **Established** for the uses; the encoding is unknown.

A 12/12/12 buffer uses all 36 bits for colour. It gets none of the spare-bit
features and clears more slowly. A double-buffered 12/12/12 visual at 1280 by
1024 leaves no spare bits at all. Buffers that the visuals do not use can serve
as pbuffers (pp. 4-20 and 4-21 [PDF 87 and 88]).

## Visuals at 1280 by 1024

Table 4.3 (p. 4-22 [PDF 89]) lists the visuals each model offers at each
resolution. These are the 1280 by 1024 rows with double buffering or depth and
stencil of interest here. Every row in this table has refresh rates of 50, 60,
72 and 76 Hz, and no stereo. **Established.**

| Printed model | Colour R/G/B/A | Depth / stencil | Double buffer |
| --- | --- | --- | --- |
| SI/SSI | CI 12 | 24 / 8 | yes |
| SI/SSI | 4/4/4/4 | 24 / 8 | yes |
| SI/SSI | 5/5/5/1 | 24 / 8 | yes |
| SI/SSI | 12/12/12/0 | 24 / 8 | no |
| SSI | 12/12/12/0 | 24 / 8 | yes |
| SI/SSI, footnote 2 | 8/8/8/8 | 24 / 8 | no |
| SI | 8/8/8/8 | 0 / 0 | yes |
| SSI | 8/8/8/8 | 24 / 8 | yes |
| SI, footnote 2 | 8/8/8/0 | 0 / 8 | yes |

At this size the double-buffered 12/12/12 visual is listed for SSI only. The
SI/SSI row for it is printed as "No".

Two footnotes qualify rows (p. 4-22 [PDF 89] and p. 4-23 [PDF 90]):

- Footnote 1, on rows marked with superscript 1 at 1024 by 768 and 1600 by 1200:
  available in patch 1105 for IRIX 5.3 and IRIX 6.2. **Software expectation.**
- Footnote 2, on rows marked with superscript 2 at 1280 by 1024: these visuals
  "can only be accessed by using `setmon 1280x1024_xx_32db`". **Software expectation.**
  The video format file that setmon selects, and where the second 32-bit colour buffer of the 8/8/8/8 double-buffered
  visual sits on a one-engine board, are in [draw-buffer pointers](draw-buffer-pointers.md).

## Stereo

- Window stereo at 1024 by 768 and 96 Hz, on the CI 12, 4/4/4/4 and 5/5/5/1
  double-buffer rows for SI/SSI (p. 4-22 [PDF 89]). **Established.**
- Full-screen stereo at 1280 by 492 and 120 Hz. The RGBA rows at that size list
  it, including single-buffered ones. Which colour formats fit depends on the
  frame buffer storage left (p. 4-23 [PDF 90]). The CI 12 rows at that size
  have no stereo. **Established.**

## Other published feature statements

- Pixel texturing (section 4.4.16, p. 4-24 [PDF 91]): each RGBA pixel of the
  pixel path is the STRQ coordinate of a lookup into a four-dimensional texture.
  The report advertises the feature. It gives no upload, filter or
  fourth-coordinate encoding. **Established** as advertised only.

## Limits and open conflicts

- A table row says what a model offers at a resolution. It does not say that the
  visual renders correctly on a board. **Established** as a limit of the source.
- The report gives no differences for the ESI, ESI+T, ESSI or EMXI revisions.
  It does not say that an Octane visual table carries over to Origin 2000 or
  Onyx2. **Established** as an absence.
- The overview feature list (section 4.1, p. 4-1 [PDF 68]) says 1600 by 1200
  and HDTV resolution are supported only on the Maximum Impact (MXI)
  configuration. Table 4.3 lists rows at those sizes for SI1, SSI1 and SSI, with
  footnote 1. The report does not resolve this. Do not add those rows to any
  board description without release-specific evidence. **Unresolved.**

## What the stock client offered and selected

Source: a stock IRIX 6.5.30 client (GLX probe, direct rendering) run against an emulated board on an Origin 2000 and on an
Octane. These are what IRIX software chose and wrote, given the identity words the model presented; they are **software
expectations**, not board measurements, and they say nothing about a board's own buffer routing.

| Request | One-RE SI-T (Origin 2000 XIO) and one-RE SI (Octane, widget 11) | SSI (Origin 2000 XIO) |
| --- | --- | --- |
| Default or RGB12 single | `0x30`, X depth 24, RGB12, no alpha | `0x3a`, RGB12 single |
| Double buffer | `0x2c`, X depth 15, RGB5 alpha1, double | `0x38`, RGB12 double (also chosen for a deep double request) |
| RGB8 and alpha8 single | `0x2e`, X depth 24 | `0x36`, RGBA8 single |
| RGBA8 double | unavailable (the probe saw error 77) | `0x34`, RGBA8 double |
| RGB12 double | unavailable | `0x38` as above |
| Stereo single | unavailable | unavailable |
| Stereo double | unavailable | `0x32`, RGB5/alpha1 stereo double |

The renderer string read `IMPACT/1/1/4` on the Origin one-RE SI-T, `IMPACT/1/1/0` on the Octane SI and `IMPACT/2/2/0` on
the SSI; GL version `1.1 Irix 6.5`. The visual numbers are the X server's own assignments. One-RE offerings do not say
what a two-RE board offers beyond what the SSI column shows for this one configuration. On the SSI the 1280 by 1024
timing file was absent in the guest and a 640 by 480 timing was used, so this column does not establish SSI at 1280 by 1024.

### Read-buffer selection words the client writes

Immediately after the probe's explicit read-buffer calls, the client wrote token `0x440c` with these triples
(**observed**; a different triple from the library decode for an 8-bit-green double-buffered visual in
[draw-buffer pointers](draw-buffer-pointers.md), which is the other branch of the same routine):

| Selected target | Visual | State pair | Triple after `0x440c` |
| --- | --- | --- | --- |
| Front-left | RGB8/alpha8 single | `0xc16`, `0x400` | `0, 0, 0x404` |
| Front-left | RGB5/alpha1 double | `0xc16`, `0x400` | `0, 1, 0x404` |
| Back-left | RGB5/alpha1 double | `0xc16`, `0x402` | `1, 0, 0x405` |

The double-buffer triples repeat after the swap call. What the individual bits mean on the board is **unknown**; **settled
by** the library routine's branch table (the 5-bit green case) or a board capture of the same selects.

### Display-ID and frame-table setup the client leaves

For an eight-by-eight window at screen columns and top rows 256 to 263 the client's context carried origin word `0x02f80100`,
clip word `0x11` and row-bounds word `0x02f802ff`. The same client run then wrote VC3 SRAM run words `0x0001`, `0x200f`,
`0x2101`, `0xffe0` at pointer `0x29c9` (after selecting pointer `0x29c1`), put pointer `0x29c9` into frame-table entries
`0x600` to `0x607`, and selected XMAP index byte `0x3c` with mode `0x404`. Read against the run-list layout in [video and
sync hooks](video-sync.md), that gives display ID 15 inside the window's rectangle and ID 1 outside, with ID 15 selecting
XMAP entry 15 (**inferred**: the run-list reading is the repository's, and these words were not read back from a board).
Boot-time VC3 writes on the same profile selected frame-table base `0x500` through the packed index and data port
`0x072038` with value `0x04050000` (four writes) and set register 5 to `0x901` once; that base `0x500` is a **software
expectation** on this profile and does not explain how the board resolves a displayed pixel.

### Drawable reads of the visuals

Reads through GL returned the cleared red (and green on the back buffer) in both the 24-bit and the 15-bit double-buffered
visuals, before and after the swap, in this client. XImage reads of the drawable returned zero for one-by-one regions in
both visuals and returned red, the blue point inside red, then red again for two-by-two and four-by-four regions in the
24-bit visual; in the 15-bit visual the larger regions came back unchanged across the phases. The probe's GL and X
vertical origins are opposite (GL (4, 4) is X (4, 3) in an eight-row window). These are what the model returned to the
client, so they describe the model, not a board. The XImage read path is in
[the pixel-read page](../../software/opengl/client-pixel-read.md#ximage-reads-the-x-servers-path).

### Further client-visible facts on visuals

- On the Octane (widget 11, stock 6.5.30) the offered visual numbers and queried component sizes matched the one-RE
  Origin table above; RGB12 double, RGBA8 double and both stereo requests were unavailable (probe status 77). The
  renderer string was `IMPACT/1/1/0`, direct GLX (**software expectation**: what the client selected given the
  identity words presented).
- An Origin 2000 ESI with texture option (XIO) was reported by the stock kernel as `Graphics board: ESI with texture
  option`; the X server started and offered the same one-RE visual set (**software expectation**; a model run, not a
  board).
- The last buffer-select writes before the visual probe's clear set entries 0 and 4 to zero, and the draw-buffer triple
  `1, 1, 0` for a front-left clear; the display setup and context words are in the next subsection.
- A read of the accumulation buffer's source, in the stock client's staged load and return, is preceded by unbracketed
  read kicks of width 8, height 1 with mode `0x00400083`, pitch 128 and 128 bytes per row (**observed** software words,
  eight of them, context 2). No accumulation token was identified; the board's accumulation storage and arithmetic are
  **unknown**, settled by a board trace of `glAccum` `LOAD` and `RETURN` on a visual that advertises accumulation bits
  (a client on the SI-T one-RE profile advertised 16 bits per accumulation channel with RGB8/alpha8).
- Public GL arithmetic the client probes check (OpenGL 1.2.1, 14 October 1998, not board arithmetic): colour masks cover
  RGBA and apply to clears (sections 4.2.2 to 4.2.3 and 4.3.2, printed pages 152 to 154 and 159); blending with
  `GL_DST_ALPHA` and `GL_ONE_MINUS_DST_ALPHA` gives each component `(source x A_dst + destination x (255 - A_dst)) / 255`
  rounded to nearest (printed pages 146 to 149), and accumulation `LOAD`, `ACCUM`, `MULT`, `ADD` and `RETURN` follow
  printed pages 153 to 156. Whether the board's alpha width, blend rounding and accumulation precision match is
  **unknown**.

### Alpha behaviour the client expects

The public GL rules the client follows: the colour mask covers RGBA and applies to clears, a colour read uses the selected
read buffer, and an RGBA read from a framebuffer with no alpha returns alpha one; the last does not apply to a visual that
reports alpha bits. The client's probes with alpha8 and alpha1 visuals cleared alpha to zero and read it back; endpoints
only. How a board holds alpha for the RGB5/alpha1 and RGBA8 visuals, and the quantisation between zero and one, is
**unknown**; the probe's labels name the client visual, not a physical 36-bit arrangement. **Settled by** a board readback
of an alpha1 visual cleared to intermediate alpha.

## Colour chain: depth, colour map, gamma and DAC (MGRAS / IMPACT, Octane and Indigo2)

One place for the numbers the colour path uses, for a model of the board. Each
row says where it comes from.

| Stage | Value | Grade | Source |
|---|---|---|---|
| Framebuffer component depth | 36-bit buffers (12 bits per component RGB), 32-bit buffers (8 bits per component RGBA), 12-bit and 8-bit colour index, 24-bit depth, 8-bit stencil, 8-bit overlay | established | Octane report section 4.1 (p. 4-1) and 4.4.14 (p. 4-20); the X server's visual table adds 4/4/4/4 and 5/5/5/1 (below) |
| Colour map (CMAP0 and CMAP1) | 8192 entries each of 24-bit colour, used for colour-index and overlay pixels | software expectation for 8192 (diagnostic range), inferred for the 24-bit width | [CMAP registers](../cmap/registers.md); [board facts](board-facts.md) fact 23 |
| Gamma table | 256 entries per colour in the DAC, 10 bits each, after the colour map and the window (XMAP) stage; the board is initialised with a linear ramp, entry value = index x 4 + 2 | software expectation (PROM and kernel initialiser) | [PROM hand-off](prom-handoff.md) table; the ramp is loaded with a three-write sequence per entry |
| DAC | Triple 10-bit DAC with a PLL; 4:1 pixel multiplexing. The ID register the software requires (0x79) is the ADV7162's in the ADV7160/7162 data sheet, which is the one held | software expectation for 10 bits and 4:1 mux (initialiser); the ADV7162 identification is inferred from the ID match, with no part marking held ([video and sync hooks](video-sync.md#6-dac-access-screen-blanking-and-the-identity-checks)) | [AGENTS.md](../../AGENTS.md#2-hardware-subsystems--asics) and [PROM hand-off](prom-handoff.md) |
| Gamma loader in IRIX | the X server's 8-bit and 16-bit gamma loaders send the per-screen table request (`0x6d670003`) | inferred | [ioctl requests](../../software/kernel/ioctl-requests.md) |
| Default gamma exponent the X server loads | **Unknown**: only the PROM's linear ramp is read from source. Would be settled by decoding the caller of the server's 8-bit gamma loader, or a readback of the ramp on a booted board | unknown | none held |

The other boards in the question (VPro, KONA, RAD4, R300, Newport, GR2 and GBE)
are covered by their own repositories: [odsy](https://github.com/jamesbraid/odsy)
for VPro, [kona](https://github.com/jamesbraid/kona) for KONA,
[gr2](https://github.com/jamesbraid/gr2) for GR2 and Newport; this page covers
IMPACT only.

## No 10-bit visual (10/10/10/2, RGB10_A2, IRIX 6.7.5)

Software expectation for the table contents: `mgrasAllVisuals` (29 records) and `mgrasAllCapabilityInfo` in the X server's `impact.so`, `impactsr.so` and `impactpc.so` (6.5 base 0x5e85b390 and 0x5e85b9f0; 6.5.30 `impact.so` 0x58acc0 and 0x589830) decode identically in both releases. Component sizes present are 4/4/4/4, 5/5/5/1, 8/8/8/8, 8/8/8 and 12/12/12, and the visual record table also holds one 3/3/2 visual (below); nothing at 10 bits, so IMPACT offers no 10/10/10/2 framebuffer visual.

IRIX 6.7.5 and later releases are outside the 6.5 binaries held here. Which other
boards offer 10/10/10/2 visuals, and whether the framebuffer or only video out
carries them, is for the repositories of those boards ([odsy](https://github.com/jamesbraid/odsy),
[kona](https://github.com/jamesbraid/kona)); on IMPACT the 6.5 tables hold no 10-bit
framebuffer visual (software expectation), and the Octane report lists 10-bit paths only
for the video option's CCIR-601 streams (inferred to be video out only).

The visual records (36 bytes each, 6.5.30 `impact.so` 0x58acc0) carry packed masks. Record 2 (0x58ad08) is the only 3/3/2 visual: class 2, 8 planes, red mask 0x07, green 0x38, blue 0xc0, bit offsets 0, 3 and 6. Records 11 to 14 are 4/4/4 (12 planes, masks 0x00f, 0x0f0, 0xf00), 15 to 18 are 5/5/5 (15 planes, masks 0x1f, 0x3e0, 0x7c00), 19 to 27 are 8/8/8 TrueColor (24 planes, masks 0xff, 0xff00, 0xff0000) and record 28 is the DirectColor form of the same masks; records 0 to 1, 3 to 10 are colour-index visuals with no masks. Software expectation (read from the table).
