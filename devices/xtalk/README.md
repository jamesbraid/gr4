# xtalk

Crosstalk widget block of the MGRAS (Impact) graphics board on an Octane or Origin host: the identity, status, error and link registers that sit in the first 0x58 bytes of the board's widget window.

Other names it goes by: crosstalk widget registers, XIO widget core, the widget registers, `xwidget`, the HQ4 widget (the board's host interface chip is HQ4), the board's link registers.

Source: the diagnostic program's defaults table, plus the crosstalk widget header, the standalone graphics library and the diagnostic's probe and register tests in the IRIX kernel and standalone sources (own words throughout).

The values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md). The board's own registers, which start at `0x11000` in the same window, are in the [mgras register page](../mgras/registers.md); this page covers only the widget words below `0x58`.

Grades follow the rest of the repository. The register offsets and field positions are established: the crosstalk widget header in the IRIX kernel sources and the published Linux MIPS copy of it (`arch/mips/include/asm/xtalk/xwidget.h`) give the same layout. What the board does with a word, and every expected value, is a software expectation: it is what the library or the diagnostic assumes or compares against, not a measurement on a board.

## Register map

The widget layout is the generic crosstalk widget layout. Offsets are into the board's window; each word is 32 bits, and a big-endian processor reaches a 32-bit register at `+4` of its doubleword address in the generic layout (see [software expectations](#software-expectations)).

The offsets in the table are the 32-bit register addresses, slot plus 4. The widget header lays the block out as eight-byte slots at `0x00`, `0x08`, `0x10` and so on, each holding its register in the second word; so `WIDGET_ID` is the slot at `0x00`, `WIDGET_CONTROL` the slot at `0x20`, `LLP_CONFIG` the slot at `0x48`, so a model that keeps slot offsets puts the register at slot plus 4 (established for the header's layout; the board's own conformance to it is a software expectation).

| Offset | Name | Access in the diagnostic | Fields (established from the widget header) |
|---|---|---|---|
| `0x04` | `WIDGET_ID` | read only | revision 31:28, part number 27:12, manufacturer 11:1 |
| `0x0c` | `WIDGET_STATUS` | read only | link receive count 31:24, link transmit count 23:16, pending requests 4:0 |
| `0x14` | error address, upper | read only | address bits 47:32 in 15:0 |
| `0x1c` | error address, lower | read only | address bits 31:0 |
| `0x24` | `WIDGET_CONTROL` | read/write | force bad packet 16, crossbar credit 15:12, clear receive count 11, clear transmit count 10, system endian 9, maximum transactions 8:4, widget number 3:0 |
| `0x2c` | request timeout | read/write | 20-bit timeout |
| `0x34` | `WIDGET_INTDEST_UPPER` | read/write | vector 31:24, target widget 19:16, address bits 47:32 in 15:0 (the widget header's layout; the HQ4's own destination register at `0x011060` packs the target widget in bits 27:24, inferred, see [the MGRAS registers](../mgras/registers.md)) |
| `0x3c` | interrupt destination, lower | read/write | address bits 31:0 |
| `0x44` | `WIDGET_ERR_CMD` | read/write | destination id 31:28, source id 27:24, packet type 23:20, transaction number 19:15, coherent 14, data size 13:12, bandwidth reservation 11, valid-byte-per-message 10, error 9, barrier 8 |
| `0x4c` | `LLP_CONFIG` | read/write | retry limit 25:16, null timeout 15:10, maximum burst 9:0 |
| `0x54` | target flush | read only | no fields; the diagnostic only reads it |

The kernel's identity reads ([MGRAS board identity](../mgras/board-identity.md#the-identity-reads-in-the-order-irix-makes-them), a software expectation from the IRIX kernel's reads) take the HQ revision from bits 31:28 of a 32-bit read at `0x000000`, while the generic layout puts `WIDGET_ID` at `0x04`. The library's board probe, as compiled into the 6.5.30 Octane diagnostic, takes revision, part and manufacturer from a 32-bit load at `0x04` (at `0xa8000000208a8f74`, established for that binary), so software reads the word at both offsets. Whether the board returns the same word at both is unknown; a capture of 32-bit reads at `0x00` and `0x04` from one board would settle it.

Sources: the widget header gives every offset and field; the diagnostic's register table gives the access column (it marks the words the board hardware owns read only and the configuration words read/write). The HQ4 store of the interrupt destination uses `0x30` and `0x38`, four bytes below the generic words; see the [errata section](#errata-and-driver-workarounds).

## Power-up values

The diagnostic's defaults table expects these values at power-up (established as what the diagnostic expects; not measured, and a register read taken after the PROM has run is not a reset value):

| Word | Expected value | Notes |
|---|---|---|
| `WIDGET_ID` | `0x0e001d55` | see the [errata section](#errata-and-driver-workarounds): the value does not decode to the part and manufacturer the probe matches |
| `WIDGET_STATUS` | 0 | |
| error address upper and lower | 0 | |
| `WIDGET_CONTROL` | `0x32f` | widget number 15, maximum transactions 18, system endian set, crossbar credit 0 |
| request timeout | `0xfffff` | all 20 bits set |
| interrupt destination upper and lower | 0 | |
| error command | 0 | |
| `LLP_CONFIG` | `0x3ff1810` | retry limit `0x3ff`, null timeout 6, maximum burst 16 |
| target flush | 0 | |

The Octane Technical Report (section 4.2.1, HQ4 bus interface ASIC) describes the HQ4's role and gives no widget register values, so nothing held states a hardware reset value (searched the Library for HQ4, crosstalk widget and reset). The constants are in [registers.toml](registers.toml). The control word is the one value software relies on: the standalone library saves what it reads from `WIDGET_CONTROL` the first time it finds the board and writes that copy back at every reset, so what is restored is whatever the PROM left, not the table value. See also [default video bring-up](../../software/kernel/default-video-bringup.md).

## Bring-up sequence

Read from the standalone graphics library's board probe and the diagnostic's probe (software expectation: this is what that code does, not a board measurement):

1. Walk the crossbar ports from the top (port `0xf`, or `0xe` in the Octane IDE guide's sample) down to `0x9`. For each, require that the crossbar link is alive and that a widget is present.
2. Match the widget ID's manufacturer number (`0x2aa`) and part number (`0xc003`) by field extraction, not by comparing the whole word. A revision of 1 or lower prints a prototype-HQ4 warning.
3. On the first board found, write 3 into the link credit field, bits 22:18 of the crossbar's link control word for that port (established, the 6.5.30 Octane diagnostic at `0xa8000000208a8ff8`).
4. Save the control word, read at offset `0x20` (at `0xa8000000208a8fd0` in the same binary), to be written back by every later reset.
5. Reset the link once if the diagnostic asks: the link-reset routine pulses reset for four core clocks (one shot).
6. Program the interrupt destinations; see [interrupts](#interrupts).

The library skips the probe on a host where HEART reports a direct connection (no crossbar in the path); the Octane case is the crossbar case. The crossbar is the generic crosstalk switch; its register layout is not in this repository.

## DMA and transfers

The widget block holds no descriptors and no transfer registers: it carries the link and the interrupt destination. Three of its words shape transfers on the link. `WIDGET_CONTROL` limits outstanding transactions (maximum transactions, expected 18) and `WIDGET_STATUS` reports how many are pending. The request timeout is named for a request that gets no response (inferred from the name; the header does not describe it). The error command word names a failed packet's type, transaction number, data size, coherent flag, bandwidth reservation and valid-byte-per-message flags, all fields from the widget header. The Octane Technical Report (section 4.2.1) says the HQ4 handles DMA of display lists and texture data and the pixel transfers between host, geometry engines and raster engines. The board's descriptor and table formats and the kick sequences are in [the image-write sequence](../../software/kernel/hq4-image-write.md#host-to-board-image-write-the-sequence) and [the transfer tables](../../software/kernel/host-transfer-tables.md#the-kick-byte-im_dma_cntl_stat). The packet around those fields belongs to the link, not to the widget's registers: the Crossbow specification's introduction describes a command word, an optional 48-bit address, a 16-bit remote map field and 8, 32 or 128 bytes of data, carried as micropackets with sideband, check and sequence bits (established for the Crossbow). Its introductory command-word table puts the transaction number in bits 23:19; its error-register table and the Bridge specification agree with the fields above.

## Interrupts

The widget block holds the interrupt destination words the kernel programs once per board: vector, target widget and address, as in the register map. The packing, what the kernel writes for HEART (widget 8, widget-space offset `0x80`) and for an Origin Hub, which words are the board's own and which are the widget's, are in [the HQ4 host interface page](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go). The handler order and vector words are in [interrupts and the HQ3 group](../../software/kernel/interrupts-and-hq3-group.md).

Two routines in the kernel's board object program these words, in the 6.5.22 and 6.5.30 objects for IP27 and IP30 alike:

- `MgrasSetHQ4IntrVectors` (`IP30boot/mgras.a` `0x7a8`) builds five interrupt words on its first call for a board slot and caches them, taking the target widget and address from the general handler's crosstalk handle. It packs the vector bytes, sets bit 29 of the upper control word for the retrace interrupt and bit 20 of the upper window word for the address error. Every call then stores the cached words to `0x011070`, `0x011060`, `0x011068`, `0x30` and `0x38`, so a later call restores the same destinations without asking the interrupt allocator again. In the IP30 build the cache test is the branch at address 0x7ec. Established, read in full.
- `MgrasSetHQ4IntrVectors` (`IP27boot/mgras.a` `0x8d8`) is the Origin build of the same routine: it caches the same five words, sets the same two bits and stores them to the same five offsets, with the window pair stored at 0x950 and 0x95c. Only the offsets into the board record differ. Established, read in full against the Octane build.
- `MgrasInitXtalkIntrVectors` (6.5.30, IP30 `0x924`, IP27 `0xa54`) only calls `MgrasSetHQ4IntrVectors` with its own argument. The board's initialise ioctl handler calls it after the board reset and host-interface set-up (IP30 makes the call at `0x1cc4`) and then writes 0 to `0x011050` and `0x3008a200` to `0x011040`, so the destinations are back before any interrupt is enabled. Established, read from the call and the stores around it.

## Byte order

`WIDGET_CONTROL` bit 9 is named system endian in the widget header. The board's interpretation is **inferred**: the header gives the bit's name and the diagnostic expects it set at power-up; no source states what the HQ4 does when it is clear. Unknown beyond that: **Unknown: whether clearing the bit swaps the board's own register or data path; would be settled by a capture with the bit cleared or the HQ4 chip documentation**. The generic widget layout holds a 32-bit register in the low half of its doubleword, so a big-endian host reaches it at `+4` of the doubleword address; whether the HQ4 follows that for its widget words is open (see the errata).

## Error behaviour

- The error address (upper at `0x14`, lower at `0x1c`) and the error command word (`0x44`) hold the first packet that failed; the command word names destination, source, packet type, transaction number and an error flag (all from the widget header, established). The diagnostic expects all of them zero at power-up.
- `WIDGET_CONTROL` bit 16 forces bad packets; bits 11 and 10 clear the link receive and transmit counters that `WIDGET_STATUS` reports (same sources).
- The diagnostic provokes a register-access error from the crossbar by writing to the read-only widget ID word through the crossbar and then reads the crossbar's error bit; this is the way the standalone code tests the error path (established as what the diagnostic does).
- The interrupt the kernel enables for the board's crosstalk error is the address-error interrupt only; the response-error enable is compiled out in the library source. See the [interrupt page](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go) for the full account.
- What an error packet does to the board beyond setting these words: **Unknown: what the HQ4 does after a failed packet (drop, retry or stall); would be settled by the HQ4 chip documentation or a fault-injection capture**.

## Timing and ordering

- Request timeout `0xfffff` expected at power-up: a 20-bit reload value for the response timer. The Bridge specification (SGI *Bridge ASIC Specification*, revision 4.0 for revision D silicon, 26 April 1998, 178 pages, SHA-256 `8b30514b718f9259aa28dc95552fcbc7114cceeeb54fcb8330fd69aff377e01a`; see the note on these documents below) gives the same register at the same offset, the same 20 bits and the same `0xfffff` reset, with the timer counting every 960 nanoseconds (32 PCI clocks); the unit for the HQ4's own timer is not stated, and equal reset values give the same tick only if its clock is the Bridge's (inferred, by the matching register).
- Link layer: null-packet timeout 6, retry limit `0x3ff`, maximum burst 16 (the diagnostic's constants and the widget header's field positions). The Crossbow specification (SGI *Crossbow ASIC Specification*, revision 12.0, 134 pages, SHA-256 `899b7dcf35733a069b1336056e47548dab6502381b6f1ec31c02c0adea50ec94`; link control register) defines the null timeout as the idle time in core clocks before a null micropacket is sent, minimum 3, default 6, and the maximum burst as micropackets sent before a null cycle, default 16; the Bridge specification gives the same defaults. The Crossbow core clock is 100 MHz; the HQ4's link clock is not stated, so the null timeout's wall-clock length for the board is unknown (established for the Crossbow and Bridge, inferred for the board by the matching defaults).
- Both specifications are third-party mirror copies of SGI documents that mark themselves proprietary and confidential; they are held in the Origami Library, not published, and are cited here only as a source of matching register layouts and defaults for the widget header, not as a description of the HQ4.
- The diagnostic's register test is meant to put a read of the widget ID between a write and its read-back, so that another transaction crosses the link between them, and to walk ones and zeros on the request timeout (20 bits) and the two interrupt destination words (32 bits). Its 10-bit flow-control timeout is the board's own register at `0x040078` (mask `0x3ff`), not a widget word; see [flow-control words](../../software/kernel/hq4-host-interface.md#flow-control-words). In the 6.5.30 Octane diagnostic the test (at `0xa800000020886740`) loads offsets `0x28`, `0x30`, `0x38` and `0x040078` but holds no store to them, and its checking routine (at `0xa800000020886540`) returns success whatever was read (established for that binary), so a passing run shows neither that the words take writes nor that they hold any bit.
- **Unknown: the clock the HQ4's request timer and null timeout run from; would be settled by the HQ4 or crosstalk widget specification, or by timing a request that gets no response.**

## Revision differences

The widget revision is the top nibble of `WIDGET_ID`. The probe treats revision 1 and below as a prototype HQ4 and warns but continues (software expectation, from the diagnostic's probe). What changes between HQ4 revisions beyond that: **Unknown: the behavioural differences between HQ4 revisions; would be settled by the HQ4 chip documentation or `WIDGET_ID` captures from boards of different dates**. The graphics-board revision codes are in [MGRAS board identity](../mgras/board-identity.md#revision-codes).

## Software expectations

- The kernel and the standalone library locate the board by part and manufacturer number, not by comparing the whole ID word. Only the diagnostic's defaults table holds a whole-word value, and its compare never fails.
- The diagnostic's compare routine prints a line when a register differs from its table value but never counts it as a failure, so a passing diagnostic run does not show the register matched (read from the diagnostic's code: it cannot fail on a value mismatch).
- The library's reset writes back the control word saved at first probe, so software expects the PROM to have left it correct. Both accesses are at offset `0x20` (see the errata).
- The kernel stores the HQ4's interrupt window pair at `0x30` and `0x38` rather than the generic `0x34` and `0x3c`; see the errata.
- The record names the probe accepts in the board's serial-number record are GM10, GM20, MOT10 and MOT20 (see [Octane and Origin attachment](../mgras/board-identity.md#octane-and-origin-attachment)).

## Errata and driver workarounds

- **The expected ID word does not decode to the probe's constants.** The diagnostic's identity default is built by a macro that packs the revision, part `0xc003` and manufacturer `0x2aa` in a layout that gives `0x0e001d55`. Decoded with the widget header's layout (manufacturer 11:1, part 27:12), that word reads manufacturer `0x6aa` and part `0xe001`, not `0x2aa` and `0xc003`; the same three fields packed by the header's layout give `0x0c003554` at revision 0 and `0x1c003554` at revision 1 (the diagnostic's macro uses revision 1, and its word also sets bit 0). The probe extracts the fields with the header's macros and does match `0xc003` and `0x2aa`, and the compare routine never fails, so the table value was never checked against a real board by this software. Which value a real HQ4 returns is **unknown**; **would be settled by a capture of the widget ID word from a real board (the first read after the first word is the one to log)**. The header-layout word is the better-grounded choice for a model until such a capture exists; the macro's value is the only source for the other one.
- **Control word accessed at `0x20`.** The kernel restores the control word with a 32-bit store at offset `0x20` (IP30 `0x129c`, IP27 `0x1388` in the 6.5.30 `mgras_init.o`), and the value is the one the probe read there; the generic layout puts the register at `0x24` (established for the accesses). Whether the board decodes `0x20` as the control word is **unknown**; would be settled by a capture of 32-bit reads at `0x20` and `0x24`. IRIX only writes back what it read, so a model that returns 0 at `0x20` and drops the store does a guest no visible harm.
- **Interrupt window at `0x30` and `0x38`.** The kernel's stores for the board's window copy of the destination pair use offsets four bytes below the generic words at `0x34` and `0x3c`. The stores are 32-bit (`sw`) in the 6.5.30 kernel objects for both IP27 and IP30 (`MgrasSetHQ4IntrVectors`; the 6.5.22 objects carry identical code), so they land at `0x30` and `0x38` and a 32-bit store at those offsets reaches the high half of a big-endian doubleword there, not `0x34` or `0x3c` (established for the stores). Whether the board decodes those four bytes as its register, or as the upper half of the doubleword whose low half is `0x34`, remains **unknown**; see [the interrupt page](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go). The words stored follow the `0x34` layout above: vector in bits 31:24, target widget in 19:16 and address bits 47:32 below, plus bit 20, then address bits 31:0 (established, see [interrupts](#interrupts)). For a model: the register position of record is slot plus 4 (`0x34` and `0x3c`), where the widget header and the Linux copy of it put it (the Bridge specification lists the same registers at the doubleword addresses `0x30` and `0x38`, register in the low half); a 32-bit store at `0x30` or `0x38` does not reach that register by the header's layout, so a model should log it as an access to the slot's other half and not alias it onto `0x34` or `0x3c`. The error interrupt it was meant to program is never observed to fire, so nothing in a guest depends on the choice. What would settle it: a read-back of the window words after the kernel's stores, or a capture of the board raising its error interrupt.
- **Response-error interrupt left disabled.** The library source compiles out the line that would enable it, under a flag whose name says it does not work (read from the library source).

## Board wiring

The board sits at a crosstalk widget number between `0x9` and `0xf` on the Octane crossbar. The captured records show widgets 10, 11 and 12 in use; the double-slot MXI and EMXI boards use one widget. The variant-to-record table and the PCI module's quadrant-to-widget mapping are in [Octane and Origin attachment](../mgras/board-identity.md#octane-and-origin-attachment). On an Origin the widget's master is a Hub, not HEART.

## Used by

- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Register map](#register-map) |
| reset values | [Power-up values](#power-up-values) |
| bring-up sequence | [Bring-up sequence](#bring-up-sequence) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [DMA and transfers](#dma-and-transfers) |
| byte order | Unknown: whether clearing the system endian bit swaps the board's own register or data path; would be settled by a capture with the bit cleared or the HQ4 chip documentation ([Byte order](#byte-order)) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | Unknown: what changes between HQ4 revisions beyond the prototype warning; would be settled by the HQ4 chip documentation or widget ID captures from boards of different dates ([Revision differences](#revision-differences)) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](#software-expectations) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Not applicable (algorithms, pixel formats and arithmetic): the widget block is a set of plain registers with no pixel data, no arithmetic and no algorithm.

Checklist: complete

## Cold read

Last read at 5b671f4b7707 on 2026-12-28 against the QEMU model: 3 gaps fixed (the offset software uses for the control word, the two interrupt-programming routines, the link credit value), 9 hardware-only listed below with what the model does.

- WIDGET_ID bit 0 is set in the QEMU model (`0x0c003555`); the page's header-layout word has no bit 0 (`0x0c003554`). Partial: whether bit 0 of WIDGET_ID is set on a board.
- The model answers an ID word at both `0x00` (`0x2c003555`) and `0x04` (`0x0c003555`). Partial: whether a board returns the same word at both.
- The model's word at `0x04` carries revision 0, a placeholder, while its word at `0x00` carries 2, the HQ rev B that the [captured boards](../mgras/board-identity.md#captured-values) print. Partial: the revision a read at `0x04` returns on a board.
- The model reads `0x20` as 0 and drops writes to it, keeping the control word at `0x24`, so the word IRIX saves and restores is not stored. Partial: whether the board decodes `0x20` as the control word.
- The model aliases `0x30` onto `0x34` and `0x38` onto `0x3c`; the page advises logging the other half instead. Partial: whether the board decodes `0x30` and `0x38` as registers.
- The model resets WIDGET_CONTROL to 0; the page's 0x32f is the diagnostic's expectation only. Partial: the power-up value of WIDGET_CONTROL.
- The model has no widget words at `0x0c`, `0x14`, `0x1c`, `0x2c`, `0x44`, `0x4c` or `0x54`: reads return 0, writes are dropped, and both latch the board's widget error. Partial: reset values of the request timeout, LLP_CONFIG, WIDGET_ERR_CMD and target flush.
- WIDGET_CONTROL bits 16 (force bad packet), 11 and 10 (clear counters) and 9 (system endian) are stored with no effect. Partial: what forcing a bad packet and clearing the counters do on a board, and what clearing system endian changes.
- The model ignores a write to these words that is not 32 bits wide. Partial: what a board does with other access widths.
