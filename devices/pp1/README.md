# pp1

Pixel Processor 1 (PP1), Rambus RDRAM, and RAC Architecture for SGI Impact (GR4).

Also searched as: PP1, pixel processor, RSS, raster subsystem, RDRAM, Rambus, RAC, RAC control, DRB, display read buffer, DRBpointers, DRBsize, pp1fillmode, pp1winmode, current calibration, CCR, CCV, `MgrasSyncREPP`, `MgrasSyncPPRDRAMs`, `MgrasInitCCR`, the diagnostic's RDRAM and RAC tests, MGRAS, IMPACT, GR4, Solid, High and Maximum Impact.

Source: driver readings.

[PP1.h](PP1.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [PP1 behaviour](behaviour.md): how the chip is reached, the synchronisation and RDRAM start-up, current calibration, errors and workarounds.

## Used by

- [MGRAS two-engine boards](../mgras/two-re.md)
- [MGRAS PROM handoff](../mgras/prom-handoff.md)
- [MGRAS draw buffer pointers](../mgras/draw-buffer-pointers.md)
- [Default video bring-up](../../software/kernel/default-video-bringup.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers) |
| reset values | Unknown: no source states a power-on value, and the only default seen, the RAC control value the diagnostic restores, is a value software writes; would be settled by reading the registers on a board before the PROM writes them, or the chip description |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | [Interrupts and DMA](behaviour.md#interrupts-and-dma) |
| DMA and descriptor formats | [Interrupts and DMA](behaviour.md#interrupts-and-dma) |
| byte order | [Byte order and word layout](behaviour.md#byte-order-and-word-layout) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Timing and ordering](behaviour.md#timing-and-ordering) |
| revision differences | [Revision differences](behaviour.md#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | [Pixel formats and arithmetic](behaviour.md#pixel-formats-and-arithmetic) |
| algorithms | [Current calibration](behaviour.md#current-calibration) |
| errata and driver workarounds | [Errata and driver workarounds](behaviour.md#errata-and-driver-workarounds) |
| board wiring | [Board wiring](behaviour.md#board-wiring) |

Checklist: complete

## Cold read

Last read at f22f1c83f8e7 on 2026-12-24: 6 gaps fixed, 6 hardware-only, 5 model approximations listed below.

- A cold reset clears the raster registers, with no power-on value in the source (QEMU `mgras.rst`, Reset). Partial: whether the raster state survives a warm reset.
- The model dithers shaded RGB draws into 8-8-8-8 pixels with the 4 by 4 Bayer matrix whatever GL_DITHER says, and dithers 12-bit pixel pairs only under a fill-mode bit of its own that its GL front end sets (iris `iris-mgras/src/rss.rs` at 9cfac1c725a9, the engine pinned by QEMU's `subprojects/sgi-engines.wrap`). Partial: whether 12-bit and 4-4-4-4 pixels dither on a board.
- One XMAP register file serves all PP1s (QEMU `mgras.rst`), while the board has an XMAP in each PP1 ([DAC and XMAP](../cmap/dac-and-xmap.md#xmap-access)).
- The board table reports PP1 revision 0, 4 or 7 (QEMU `sgi-mgras.c`); this page leaves the XMAP revision read's 0-or-1 against bits 2:0 conflict open. Partial: that conflict.
- The model reads the raster engine to PP1 link as a fixed in-sync word (`0x10101`) and the RDRAM data port as 8 for each raster engine present (QEMU `mgras.rst`), and has no RDRAM or RAC behaviour, so RDRAM start-up and calibration are not exercised. Partial: the RAC bit names, and whether `0x17e` and `0x17f` exist.
