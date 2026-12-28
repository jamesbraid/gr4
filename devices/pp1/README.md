# pp1

Pixel Processor 1 (PP1), Rambus RDRAM, and RAC Architecture for SGI Impact (GR4).

Also searched as: PP1, pixel processor, RSS, raster subsystem, RDRAM, Rambus, RAC, RAC control, DRB, display read buffer, DRBpointers, DRBsize, pp1fillmode, pp1winmode, current calibration, CCR, CCV, `RAC_CONTROL`, PP1 revision, XMAP revision, dither enable, main buffer select, overlay buffer select, `MainBufSel`, `OlayBufSel`, pixel placement, xy to RDRAM, `MgrasSyncREPP`, `MgrasSyncPPRDRAMs`, `MgrasInitCCR`, the diagnostic's RDRAM and RAC tests, MGRAS, IMPACT, GR4, Solid, High and Maximum Impact.

Source: driver and firmware readings.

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
| reset values | [RAC control](behaviour.md#reset-values). Unknown for every other register: no held source states a power-on value; would be settled by reading the registers on a board before the PROM writes them, or the chip description |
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

Last read at 1852844a9a6d on 2026-12-28: 7 gaps fixed, 9 hardware-only, 5 model approximations listed below.

The hardware-only gaps are the rows of [still unknown](behaviour.md#still-unknown).

- A cold reset clears the raster registers, with no power-on value in the source (QEMU `mgras.rst`, Reset).
- The model dithers shaded RGB draws into 8-8-8-8 pixels with the 4 by 4 Bayer matrix and takes fill mode bit 3, which its GL front end sets, as the 12-bit dither flag; it does not look at the [two dither enables](behaviour.md#pixel-formats-and-arithmetic) in bits 1:0 (iris `iris-mgras/src/rss.rs` at 2ae6ead2513c, the engine pinned by QEMU's `subprojects/sgi-engines.wrap`).
- One XMAP register file serves all PP1s (QEMU `mgras.rst`), while the board has an XMAP in each PP1 ([DAC and XMAP](../cmap/dac-and-xmap.md#xmap-access)).
- The model reads the raster engine to PP1 link as a fixed in-sync word (`0x10101`) and the RDRAM data port as 8 for each raster engine present, and has no RDRAM or RAC behaviour, so RDRAM start-up, calibration and the diagnostic's RDRAM and RAC tests are not exercised.
- The model's pixel memory layout is its own, not the [chip's placement](behaviour.md#pixel-placement).
