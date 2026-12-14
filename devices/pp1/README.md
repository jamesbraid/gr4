# pp1

Pixel Processor 1 (PP1), Rambus RDRAM, and RAC Architecture for SGI Impact (GR4).

Display read buffer registers of the Impact graphics subsystem.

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
