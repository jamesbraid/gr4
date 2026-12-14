# vc3

Video Controller 3 (VC3), Video Timing, Cursor, and DID Frame Composition for SGI Impact (GR4).

Also searched as: VC3, VC2 (the earlier video controller it descends from), video controller, video timing generator, VTG, hardware cursor, DID, display ID, window ID, line table, frame table, VID_EP, retrace, `VINT_N`, genlock, `MgrasInitVC3`, `MgrasSetVC3Timing`, `MgrasInitCursor`, the diagnostic's vc3 tests, MGRAS, IMPACT, GR4.

[VC3.h](VC3.h) is the commented C description of the chip.

[registers.md](registers.md) is the graded register map, generated from `registers.toml`.

## More in this directory

- [VC3 behaviour](behaviour.md): access, reset, bring-up, configuration register, interrupts, errors, ordering and wiring.
- [VC3 cursor, display-ID tables and window IDs](cursor-and-did.md)

## Used by

- [MGRAS display timing](../../software/kernel/display-timing.md)
- [MGRAS default video format](../../software/xsgi/default-video-format.md)
- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)
- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers) |
| reset values | Unknown: no source states a power-on value of any register or SRAM word and software always writes before use; would be settled by reading the registers on a board before the PROM writes them, or the chip description |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | [Interrupts](behaviour.md#interrupts) |
| DMA and descriptor formats | [DMA](behaviour.md#dma) |
| byte order | [Access and byte order](behaviour.md#access-and-byte-order) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Timing and ordering](behaviour.md#timing-and-ordering) |
| revision differences | Unknown: what differs between VC3 revisions, since only revision A appears in any held capture and the diagnostic accepts two values; would be settled by config-register reads from boards of other revisions ([Revision differences](behaviour.md#revision-differences)) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | [Cursor](cursor-and-did.md#cursor) |
| algorithms | Unknown: the relation between the VC3 clock and the pixel clock for the ten timing files that set control bit 2, and the crystal behind the 33 MHz figure; would be settled by measuring the pixel and VC3 clocks on a board with one such format ([Clocks](../../software/kernel/display-timing.md#clocks)) |
| errata and driver workarounds | [Errata and driver workarounds](behaviour.md#errata-and-driver-workarounds) |
| board wiring | [Board wiring](behaviour.md#board-wiring) |

Checklist: complete
