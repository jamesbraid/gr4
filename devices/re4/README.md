# re4

Raster Engine 4 (RE4) and Raster Subsystem (RSS) Architecture for SGI Impact (GR4).

Raster engine registers of the Impact graphics subsystem.

Source: driver and traffic readings.

Also searched as: RE4, Raster Engine 4, RSS, raster subsystem, raster engine, RE, `RE4.h`, `mgras_init.o`, `0x02c578`, pixel processor feed, rasteriser.

[RE4.h](RE4.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [RE4 triangle set-up, pixel storage and the register 0x268 packet](raster-state.md)
- [RE4 pixel zoom registers and line endpoint flags](zoom-and-line-flags.md)
- [RE4 2D transactions in the public OpenBSD driver](2d-transactions.md)
- [Transfer mode register (XFRMODE, raster register 0x159)](transfer-mode.md)

## Used by

- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)
- [MGRAS pixel texture state](../../software/opengl/pixel-texture.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers); layout in [RE4.h](RE4.h); registers outside the inventory in [raster-state.md](raster-state.md#re4-registers-not-covered-elsewhere) |
| reset values | Unknown: the Reset column in [registers.md](registers.md) is unknown for every register, and the one-word packet the PROM sends ([register 0x268 packet](raster-state.md#the-one-word-packet-to-register-0x268)) resets raster state to defaults without giving values; would be settled by reads of `0x068`, `0x069` and `0x268` on a cold board, which needs an agreed proposal. Searched the OCTANE Technical Report (section 4.2, PDF pages 73 to 76) and the Octane IDE Reference Guide (chapters 7 and 8, appendix A, PDF pages 36 to 54); neither states it. |
| bring-up sequence | [What the PROM and kernel send to reset raster state](raster-state.md#the-one-word-packet-to-register-0x268) and [default video bring-up](../../software/kernel/default-video-bringup.md#1-reset-mgrasreset-0x1334-and-0x1248) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources): the board's interrupts all come from the host interface and none of the nine sources names the raster engine. Raster completion is seen by polling status ([status bits and waits](../../software/kernel/hq4-host-interface.md#status-bits-and-waits)) |
| DMA and descriptor formats | [What starts a raster DMA read](raster-state.md#what-starts-a-raster-dma-read), [the transfer mode word](transfer-mode.md#field-layout) and [host reads through the data port](raster-state.md#host-reads-through-the-data-port) |
| byte order | [HQ3 and HQ4 byte order](../hq3/byte-order.md#short-answer) for the command stream; pixel words are red-lowest ([pixel type words](raster-state.md#pixel-type-words-and-plane-masks)) |
| error behaviour | Unknown: what a write to an unimplemented register does and whether `0x2d0` to `0x3ff` exist; would be settled by writing one unnamed register and reading the host-interface error status on a board ([details](raster-state.md#the-one-word-packet-to-register-0x268)). Searched the OCTANE Technical Report (section 4.2) and the Octane IDE Reference Guide (chapters 7, 8, appendix A); neither states it. |
| timing and ordering | [What starts a raster DMA read](raster-state.md#what-starts-a-raster-dma-read) and [which engine takes which row](../mgras/two-re.md#raster-engine-select-and-rdram-access) |
| revision differences | [RE4 status word: revision in bits 7:4 and engine count](../mgras/two-re.md#raster-engine-select-and-rdram-access) |
| software expectations | [Zoom registers and line flags](zoom-and-line-flags.md#pixel-transfer-zoom-registers), [RE4 2D transactions](2d-transactions.md#sources-and-grades) and [the transfer mode word](transfer-mode.md#what-glreadpixels-sends) |
| pixel formats and arithmetic | [Pixel storage](raster-state.md#pixel-storage), [pixel type words](raster-state.md#pixel-type-words-and-plane-masks) and [dither](raster-state.md#dither) |
| algorithms | [Triangle set-up: what RE4 receives](raster-state.md#triangle-set-up-what-re4-receives) and the arithmetic reference [MGRAS raster arithmetic](../mgras/raster-reference.md#table) |
| errata and driver workarounds | Three, all from the IRIX 6.5.7 standalone diagnostic's comments and code (software expectation: the authors' words about the chip, no release note or errata sheet is held). Revisions A and C: the status check accepts revision field values 0 (A) and 2 (C) only, and the texture lookup-table RAM tests run only when an engine reads revision C or later, so revision A is expected to lack those RAMs (inferred from the skip). The register walking test writes the instruction register with 0 first, with the comment that it works round a bug in the third triangle X and top-vertex Y registers (`0x002`, `0x003`). Before a host DMA to or from the pixel processors, or a texture-RAM read, the diagnostic writes the transfer control register (`0x102`) once with both start bits clear and the device and direction bits set, commented as warning the raster side of the direction (a bug workaround); the kernel's and X server's orders for the same step are in [what starts a raster DMA read](raster-state.md#what-starts-a-raster-dma-read). Searched the OCTANE Technical Report (section 4.2) and the Octane IDE Reference Guide (chapters 7, 8, appendix A) and the diagnostic's design notes; no further erratum, and no IRIX graphics release notes are held in the Library (what would settle more: an errata sheet or the release notes for the graphics software). |
| board wiring | [Engines per board and pixel processors per engine](../mgras/two-re.md#counts); no pin or GPIO assignment is visible to software |

Checklist: complete

## Cold read

Last read at 8aed2e6e94b3 on 2026-12-28: 2 gaps fixed (the scales of the texture iterator words, and the client routines behind zoom, pixel transfer and copy), 9 hardware-only, 1 open to further analysis, 5 model approximations listed below. The model is QEMU's `sgi-mgras.c` with the engine crate at iris `2ae6ead2513c`.

Hardware-only:

- Register reset values, what a write to an unimplemented register does, and whether `0x2d0` to `0x3ff` exist.
- How many bits of each texture iterator word the chip keeps.
- The rounding RE4 applies to fixed-point values.
- The dither pattern and its enable bits.
- Component placement in the 12-bit, 4,4,4,4 and 15-bit layouts, and whether the background colour's high nibble is expanded.
- What the board does with a flagged line end, and with the zoom words under each mode.
- How the window-mode words combine overlapping screen masks.
- What starts a raster DMA, and what transfer mode bits 17, 18 and 21 do.
- Whether the board can copy frame buffer to frame buffer.

Open to analysis: how the geometry engine's program rounds its triangle set-up. That is the GE11 instruction arithmetic, needed by a model that runs the program and not by one of RE4.

Model approximations:

- Drawing rules not fitted to the diagnostic's stored tables (depth, points, blends, logic operations) are the model's own.
- The model's pixel memory layout is its own.
- A data-port read of one-byte colour-index pixels returns them in the high end of the first word, then zero.
- The model dithers with thresholds fitted to the diagnostic's three colour tables.
- The model reads all nine texture iterator pairs at 2^32, including the 1/W edge and x steps, so a perspective triangle written register by register, as the diagnostic writes one, gets those two steps 4096 times too large.
