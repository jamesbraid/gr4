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

Last read at f22f1c83f8e7 on 2026-12-24: 12 gaps fixed, 13 hardware-only, 9 model approximations listed below.

- Retrace: one retrace per pass of the table for interlaced and stereo tables alike, and fields stay at one. Partial: whether a two-field format raises one retrace per frame or one per field.
- Retrace is a message at each retrace with no acknowledge, and its period and phase are approximate. Partial: which VC3 output is the retrace interrupt and on which edge.
- SRAM is 0x8000 halfwords in the model, against SRAM_END 0x2000 inferred here. Partial: whether SRAM holds 8192 or 16384 entries.
- Display-ID run lists end at column 0x7ff and frame tables at 0xffff. Partial: whether column 0x7ff alone ends a hardware line.
- Only bits 0 and 2 of register 0x1e act (retrace and display). Partial: whether blackout (bit 1) blanks the picture.
- Every board reads VC3 revision 0 (A) and ignores writes to the field. Partial: revisions other than A.
- Before a timing loads the model shows the stock 1280x1024 screen, and its table pointers read 0 until written. Partial: the power-on values of the VC3 registers and SRAM.
- The line counter (register 0x0b) advances 1 us per read, wraps at 1066 before a timing is loaded, and holds a written value until display is re-enabled. Partial: whether a bus read takes that long, and whether the hardware counter takes writes.
- Bit-2 timings: the engine halves the pixel clock from a 33 MHz reference, which four shipped timing files contradict. Partial: the pixel clock of the 72 Hz formats.
