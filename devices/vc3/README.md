# vc3

Video Controller 3 (VC3), Video Timing, Cursor, and DID Frame Composition for SGI Impact (GR4).

Also searched as: VC3, VC2 (the earlier video controller it descends from), video controller, video timing generator, VTG, hardware cursor, DID, display ID, window ID, line table, frame table, VID_EP, retrace, `VINT_N`, genlock, `MgrasInitVC3`, `MgrasSetVC3Timing`, `MgrasInitCursor`, `MgrasPositionCursor`, `vc3LoadDIDTable`, VC3 SRAM, clip ID, CID, pixel clock, blackout, the diagnostic's vc3 tests, MGRAS, IMPACT, GR4.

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
| reset values | Unknown: no source states a power-on value of any register or SRAM word and software always writes before use; no held document settles it; would be settled by the VC3 chip description, which is not in the Library |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | [Interrupts](behaviour.md#interrupts) |
| DMA and descriptor formats | [DMA](behaviour.md#dma) |
| byte order | [Access and byte order](behaviour.md#access-and-byte-order) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Timing and ordering](behaviour.md#timing-and-ordering) |
| revision differences | [Revision differences](behaviour.md#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | [Cursor](cursor-and-did.md#cursor) |
| algorithms | [Clocks](../../software/kernel/display-timing.md#clocks) |
| errata and driver workarounds | [Errata and driver workarounds](behaviour.md#errata-and-driver-workarounds) |
| board wiring | Unknown: which VC3 output reaches which interrupt pin on each board, and the `VINT_N` pin; would be settled by a board schematic or the VC3 and host interface descriptions, none held. The rest is at [Board wiring](behaviour.md#board-wiring) |

Checklist: complete

## Cold read

Last read at 141b8deec13d on 2026-12-28: 4 gaps fixed (SRAM is 32768 entries, one retrace per frame for two-field formats, about 130 MHz for the 72 Hz timings, column `0x7ff` ends a line), 12 hardware-only and 6 model approximations listed below. The QEMU model is the `sgi-mgras` device with its engine at the pinned `jamesbraid/iris` commit `2ae6ead2513c`.

Hardware-only:

- Partial: which VC3 output is the retrace interrupt, and on which edge (the line table's vertical-interrupt signal is inferred).
- Partial: the power-on values of the registers and SRAM.
- Partial: whether a write of register `0x1f` clears the underflow flags, and which polarity bit 1 has.
- Partial: what display control bits 1 (cleared), 3, 4 and 7 do inside the chip.
- Partial: whether bits 5 and 6 (genlock) have a status counterpart.
- Partial: revisions of the chip other than A.
- Partial: how long a read of the line counter takes and whether the counter takes writes.
- Partial: when a newly written cursor X shows in register `0x0e` (the diagnostic allows two frames).
- Partial: which glyph plane is the low bit of the cursor colour.
- Partial: whether the chip limits the entries on one display-ID line.
- Partial: whether tables may be rewritten while the timing runs.
- Partial: the reference frequency the low-resolution formats select, which four shipped timing files need.

Model approximations:

- The line counter advances 1 us per read, wraps at 1066 before a timing is loaded, and holds a written value until display is enabled.
- A new cursor X reaches register `0x0e` at the next frame.
- A display-ID line stops after 64 entries.
- Before a timing loads the screen is the stock 1280x1024, and fields stay at one.
- Only bits 0 and 2 of register `0x1e` act (retrace and display).
- The cursor colour is plane 0 plus twice plane 1, and control bit 2 of the DAC PLL halves the pixel clock.
