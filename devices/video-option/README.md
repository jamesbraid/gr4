# video-option

Octane Digital Video option (also OctaneVideo, IMPACT video, EVO, Galileo 1.5, GALILEO15 board, VGI1, srv, mgv, CSC): what an XIO-side model must give the shipped driver.

Also called: the digital video option for the OCTANE, the IMPACT video board, `mgv` (VL module and `/dev/mgv` node), `srv` (the kernel driver), "SpeedRacer Pro Video". Chips on the board, by the driver's own names: VGI1 (two-channel scatter-gather DMA engine on the GIO side), CC1 (crosspoint and field timing), CSC (colour-space converter), AB (alpha blender), TMI (video-to-texture interface), GAL (the control block that holds the revision byte and the indirect pairs). This page answers the questions about its registers, DMA, interrupts, identity, colour-space converter and the playback and capture timing. The register-by-register map, the Discreet application reading and the full start-up trace are in the sibling repository [chips](https://github.com/jamesbraid/chips), `devices/octane-digital-video/` (README and `srv-register-map.md`); this page carries the answers a graphics-side reader needs and the facts the IRIX diagnostic source adds.

Also searched as: Galileo15, GALILEO15 Board, SpeedRacer Pro Video, `srv_`, VGI1 GIO_ID, CC1, TMI, GAL, GIO slot 0, Bridge GIO mode, 0x11 board id, 0x4210, `/hw/srv`, video option reset and bring-up.

Source: the shipped video driver (`srv.a` of the 6.5.30 `impactvideo` overlay and the original 6.5 image), the VL module `mgv.so`, `videod`, `libvl`, and Smoke 5.0, read by disassembly in chips; IRIX 6.5.7 source of the standalone video board diagnostic (register names, offsets, protocols), written here in our own words. No board was read. Grades: established (read in shipped code or in IRIX source), inferred, unknown.

## More in this directory

- [Video option behaviour](behaviour.md): reset, bring-up order, byte order, revisions, workarounds and board wiring.

## 1. Two register paths, and what must answer

| Path | What | Grade |
|---|---|---|
| Display control bus window of the graphics board | Byte registers at graphics base plus `0x70000` to `0x73fff`: board id byte `+0x70008` (must read `0x11`), AB `+0x72800`, CC `+0x73000`, GAL and TMI `+0x73400`, CSC `+0x73800`. Before the id read the driver stores `0x4210` at `+0x61000`. A direct register n of a block is the byte at `block + (n & 7) * 0x80 + 8` | established (driver) |
| GIO window behind a Bridge in GIO mode | VGI1: a 4 MiB window in GIO slot 0 (a second VGI1, 2 MiB in slot 1, is ignored by default), 8-byte accesses; DMA and the interrupts (GIO lines 4, 6 and 5) | established (driver) |

The graphics board therefore must already work: the video driver cannot attach unless the IMPACT driver has attached and registered the board ([video and sync hooks](../mgras/video-sync.md), section 3, for the graphics-side entries it calls).

Indirect register pairs, from the driver and confirmed by the diagnostic's CSC macros: GAL and CSC use direct 0 as the index and direct 1 as the data; CC uses direct 1 and 2; TMI (inside the GAL block) uses GAL direct 6 and 7; AB takes a 16-bit address (high byte to direct 4, low byte to direct 3) then data at direct 1 (registers 0 to 38) or direct 2 (registers 0 to 3). GAL direct 2 is a plain read-only byte: the low nibble is the board revision and the high nibble the CSC and TMI revision, and the diagnostic treats a high nibble of `0xf` as "CSC and TMI absent". Established.

## 2. Identity and presence (the VGI1 identification register)

- **Register.** VGI1 GIO_ID is a 64-bit register at slot-0 window offset `0x00`, read with one 8-byte load. The driver tests only `(value & 0x7f) == 0x11`; bits 15:8 are kept as the VGI1 revision and printed. Established (driver); the diagnostic does the same test with a mask and a constant for the same register (the constants are in a header that is not in the source tree).
- **Byte layout.** The guest is big-endian, so the bytes at offsets 0 to 7 are `00 00 00 00 00 00 RR 11`. The Bridge slot probe reads the 32-bit word at slot offset `+4` and masks seven bits: it is the low half of the same register, so a device that answers the 4-byte read at `+4` but returns zero for the 8-byte read at `+0` fails the presence test ("No VGI1 present"). Established.
- **What else presence needs.** After the test the driver reads CHIP_ID (8 bytes at `+0x20`, unchecked), writes SYSMODE at `+0x10` with `0x101` (16 KiB page code in bits 9:8, bit 0 set), and writes 0 to channel 1 setup at `+0x1000`. It polls nothing and takes no interrupt here. The diagnostic's own initialisation is the same register, with different settings: it selects 4 KiB pages, VGI1 arbitration, a burst hold-off of 4 and pulses a video-reset bit (set, wait, clear, wait) before disabling both channels' interrupts, aborting any DMA, writing all-ones to each status register and polling each until it reads zero. Established; it shows that writing the status mask clears it and that after reset every status bit must read 0.
- **Without VGI1** several driver paths dereference a cleared state pointer (the MSC and UST read, register read and write ioctls, trigger setup, forced reset, the line-4 interrupt handler) and fault the guest kernel; enumeration, `hinv` and the open path do not need VGI1. Established.
- **Driver-side identity.** The driver registers for the Bridge part `0xc002` in GIO mode (widget status bit 5 clear) and probes four GIO slots at `0x200000`, `0x600000`, `0x700000`, `0x800000` for the same product id `0x11`. `hinv` prints `GALILEO15 Board: part 030-0931-003` and `Digital Video: unit 1, revision 4.2, TMI 2, CSC 1` (revisions from GAL direct 2, TMI indirect 147 and CSC direct 3). Established.

## 3. Coverage for a model that IRIX's drivers accept

The registers on the display control bus, the VGI1 channel registers, the interrupt lines, the identity reads and the set of ioctls are all read from the driver and listed in chips. The facts a model needs and what is still unknown:

| Area | State | Grade |
|---|---|---|
| Identity, attach, ioctls `0x76640001`, `0x76640002`, `0x7664000a` (the three the VL module's open needs) | complete | established |
| Playback DMA (channel registers, status bits, descriptor, cadence, interrupts) | sections 4 to 6 | established, with gaps below |
| Capture direction | setup-word bit 0 clear selects it; interrupt base `0x211`; same vertical cadence | inferred (no capture trace) |
| Register meaning inside CC, AB, GAL, TMI (most fields) | names only for some | unknown |
| Hardware behaviour of any register on a real board | no capture exists | unknown: would be settled by a read-only capture from a real Octane with the option |

## 4. VGI1 channel registers (answers the 8-byte accesses at 0x1010, 0x2010, 0x1200, 0x2200, 0x1300, 0x2300)

Byte offset in the slot-0 window is `c * 0x1000 + offset`, c = 1 or 2; all accesses are 8 bytes. Names and offsets are the diagnostic's own and agree with the driver. Established.

| Offset | Name | Use |
|---|---|---|
| `0x000`, `0x010`, `0x020` (global) | GIO_ID, SYS_MODE, CHIP_ID | section 2 |
| `+0x000` | setup | channel configuration (pixel format, direction, field mask, video source, rounding and expansion options); the driver keeps a shadow and never reads it |
| `+0x010` | intenab | interrupt enable |
| `+0x020` | hparam | horizontal start and width, in clocks |
| `+0x030` | vparam | vertical first line and line count per field |
| `+0x040` | stride | 16-bit line stride |
| `+0x100` | debug | read only after an error |
| `+0x200` | trig | two writable bits: 1 arms a triggered transfer, 2 then 0 aborts, 0 disables |
| `+0x210` | dataaddr | start of the data: the driver writes the offset within the first page; the diagnostic writes the bus address of its page-aligned buffer, so the unit is not settled (inferred) |
| `+0x220` | descaddr | bus address of the descriptor page (bits 39:0), flag bits above; written after dataaddr |
| `+0x300` | status | event bits; cleared by writing the read value back |

The writes the question lists are therefore: at `+0x1010` and `+0x2010` the value `0x10` is intenab (the driver's initial abort and every later abort); at `+0x1200` and `+0x2200` the pair 2 then 0 is a trigger abort; at `+0x1300` and `+0x2300` the driver reads status, clears bit 4 and writes it back. The same abort is done for each channel by the diagnostic. Established.

**Programming order, both driver and diagnostic:** setup, stride (diagnostic also hparam and vparam), clear status with the mask it is about to enable, write intenab, then dataaddr, descaddr, and last trig. Established. The driver's playback masks are `0x2f0b` (setup word bit 0 set, playback) and `0x211` (bit 0 clear, capture, and channel types 2 and 4), with intenab ORed with `0x10`. Inferred for capture.

**Descriptor.** An array of 64-bit entries, one per page of the buffer: the low bits hold the page's address shifted right by the page-size bits (12 for 4 KiB or 14 for 16 KiB). The last entry also carries `0xf` in bits 35:32. The diagnostic can omit that marker (the "unused last descriptor" error) and can supply too few entries (the "insufficient descriptors" error). Established (diagnostic builds it; the driver builds 16 KiB entries in the same form).

**Status and error bits.** Established from the driver: bit 0 vertical pulse; bit 1 descriptor consumed; bit 3 request complete (end of DMA); bit 4 trigger event; bit 5 start-of-frame marker; bits 15:8 errors; bits 26:16 line counter; bit 32 field parity; bits 47:33 free-running 15-bit field counter. Bit 2's role is not decoded (unknown: would be settled by tracing `_srv_vgi1_sw_rate`'s caller or a capture). The diagnostic names six interrupt causes that a test can provoke on a channel (vertical, bad horizontal length, bad vertical length, bad FIFO, unused last descriptor, insufficient descriptors); which bit of 15:8 each is, is not in the source tree (unknown: the hardware header is not published).

**Interrupt delivery.** GIO line 4 is the DMA interrupt (the diagnostic reads the Bridge's interrupt status bit 4 for it). Line 6 is CC1 (field), line 5 the second VGI1; line 7 is allocated and not connected. The handler reads both channels' status and writes each value back to clear it. Established.

## 5. What the driver checks before it treats a request as done (and why it aborts)

The check is a small state machine over status bits 0, 1, 3 and 5, plus the field counter and the error bits. It does not look at the descriptor, a done flag in the entry, the `0xf` marker, a TMI register or the other channel (the paired channel is only aborted alongside). Per request the channel must produce, in order: a vertical carrying bit 5 (`0x21`); a plain vertical (`0x01`); then a separate end-of-DMA interrupt (`0x08`) before the next vertical. Established (every combination of those bits was executed).

Aborts (`trig` 2 then 0, status given the synthetic bit `0x8000`, intenab `0x11`, status `0x2f0b` written, request reissued) follow: end of DMA with no start seen; end of DMA at the same time as a vertical; a vertical while a request is in flight; an interrupt in flight without end of DMA; bit 1 alone in flight; a field-counter step of 2 or more (synthetic status `0x4000`); any of bits 15:8. A model that signals start with bit 1 and completion with bit 3 but never sets bit 5, or raises bit 3 together with a vertical, aborts after every request. Established.

## 6. Interrupt period, counters and the preroll stall

- **Period.** One vertical pulse per field. The driver's constants: field 16,683,350 ns and line 63,556 ns for the 525-line standard (selected when the standard byte is 0, inferred), 20,000,000 ns and 64,000 ns for 625-line. A frame request spans two fields, so 29.97 requests per second are needed. The driver never compares the time between interrupts with the period; its only time check is a 2-second no-interrupt watchdog that resets the chip. Established; progressive standards do not appear (unknown: would be settled by a trace of the capture-type values in the shipped header).
- **Counters.** Start state: MSC, UST and next-MSC all-ones with a first-interrupt flag; on the first vertical MSC is 0 when status bit 32 is 0 and 1 otherwise. After that MSC advances by the change in the field counter (mode 1), half of it (modes 2 and 3) or half plus one (modes 0 and 4 unless the field-order flag is 1). UST is the interrupt time minus the status line counter times the line period; zero in the line counter is accepted (UST is up to a field out), so setting it only at end-of-DMA is not a cause. A field-counter step of 2 or more is a missed field. Established.
- **The CC1 path is time-sensitive.** Its field interrupt (GIO line 6) acknowledges through CC indirect 38 bit 0, writes 1 to CC indirect 39, reads CC indirect 44 bit 0 and 45 as a 9-bit line count, and adds the elapsed UST divided by the field period (rounded) plus 1 to the field count. A stretched interval therefore reads as missed fields. Established.
- **Event ioctls.** `0x6d67000b` (trigger wait) takes no argument, sleeps and returns 0 when the CC1 field interrupt wakes it, which needs GAL indirect 25 bit 0 set and the driver's wait flag. `0x6d670013` sets a 64-bit event select mask and a line number (0 to 263, or 0 to 625), and `0x6d670014` copies in 24 bytes (requested count at +12) and returns the mask at +0, the line at +8, the count at +12 and that many 8-byte events from +16, each `(type << 56) | data`, queued only if mask bit `type` is set (queue of 1024; overflow sets mask bit 36). Event types: 10 and 11 CC1 field; 12 and 13 VGI1 vertical with status bit 32 clear (channel 0 and 1), 14 and 15 with it set, data = MSC, posted only when the MSC changed; 31 external trigger; 32 and 33 VGI1 error. The prefix `0x6d67` is shared with the graphics driver, so `0x6d67000b` on the graphics file descriptor is not the video driver's. Established.
- **What Smoke waits for.** Its frame wait selects on the VL event descriptor with a 50 ms timeout and counts event 11 as the frame tick; any other event aborts with "failed due to event"; a timeout retries. Putting a frame needs a free ring buffer. The video-out code never asks for UST and MSC pairs or the frontier MSC, so there is no MSC or UST target to miss; preroll runs on event-11 ticks and freed ring buffers. Unknown: the value the always-on frame-reference callback must return to leave preroll, would be settled by a runtime trace of that callback in a guest, or by finishing the static trace of the stored callback.
- **Likely cause of a stall at the real field period.** 25 requests per second against the 29.97 needed: each late request lets a field pass without data, the field counter steps by 2, and the driver aborts and requeues. Inferred; counting error events (types 32 and 33) and logging the field-counter step per request would settle it.
- **A real-time model.** Per field the model must give VGI1 status bit 0, bit 32 alternating, bits 47:33 plus one exactly, the line count, bit 5 on the vertical that starts a request, and a separate end-of-DMA; and the CC1 interrupt at the true field period with CC 38, 39, 44 and 45 working. Established.

## 7. Colour-space converter (CSC)

- **The `vlSetControl` range check.** There is no numeric range test in the driver or the VL module. For an enumerated control (the CSC input and output packing, the input and output range) the video daemon looks the value up in the node's static item list; a value not in the list is replaced by the list's first entry and the call returns VL error 25. The VL module still applies the replacement and still issues the CSC ioctls. Packing list (value): `rgba_8` 1, `yuv422_8` 5, `yuva4444_8` 19, `yuva4444_10` 21, `abgr_8` 22, `auyv4444_8` 23, `yuva4224_10` 26, `yuv422_10` 27, `auyv4444_10` 28, `rgba_10` 29, `abgr_10` 30. Range list: `rgb_full` 2, `yuv_full` 5, `yuv_ccir` 8, `rgb_rp175` 13. Established.
- **The `bgr_8_p` (32) rejection is expected on real hardware.** Smoke sends 32 for the CSC input packing on playback (and output packing on capture) whenever its HD-camera input flag is off, which is the default; with the flag on it sends 27. The choice reads nothing from the board, so the model does not influence it. The failing control is `csc_in_packing` on playback (log line 373) and `csc_out_packing` on capture (line 377); input range 2 and output range 8 are in the list and pass. The rejection is non-fatal: Smoke goes on to the later controls. Established (the lists are identical in the original 6.5 and 6.5.30 overlays; the 6.5.13 overlay was not read). Unknown: whether the memory node's control 7 accepts 32 (the module holds a 15-entry list that includes it but its owner node is not identified); a `vlinfo` control dump of that node on a guest or real board would settle it.
- **Table and coefficient load sequence** (driver). Strobe: CSC direct 2 = 0, then 4. Address: CSC indirect 2 = low byte and indirect 3 = high byte of `(block number << 10) + offset`; then direct 0 = 4 selects the table data port. The up to 1024-byte table (16-bit values, low byte first) is not written by registers but by an HQ4 video DMA (below). Coefficients (up to 9 values): indirect 2 = 0, indirect 3 = 0, direct 0 = 5, then each value as two writes to direct 1, low then high. End: direct 2 = 0, then 8. Established.
- **Does a CSC load need a status read?** No. The driver's load has no CSC status read or read-back; neither does the diagnostic's table and coefficient load, which only reads back to verify when run as a test. The only wait is the HQ4 busy poll below. Established. The diagnostic uses a different register numbering for the same job (indirect 1 as a mode and table-select register with a 2-bit mode, 3-bit table, 1-bit auto-increment reset and 2-bit output-table select; indirect 2 as the write port); the two numberings are not reconciled (unknown: which applies to which CSC revision would be settled by reading CSC direct 3 and a load on real boards).
- **Does the register polling mean a CSC busy bit exists?** No CSC register is polled. The video-option path polls only: the HQ4 status bit below; GAL indirect 37 bit 7 (the two-wire bus status, up to 1000 reads per call); TMI indirect 129 bit 1 (wait for a texture-transfer start, up to 50,000 iterations at the default timeout); and VGI1 status in the interrupt handler. Established.

## 8. The HQ4 video DMA that delivers the CSC table

- **Sequence** (graphics base offsets, 32-bit stores except the descriptor): `+0x011028` = `0x02000000` (clear interrupt pending); `+0x060018` = a control word; `+0x081018` = a mode word with `0xc` in the low nibble; `+0x081000` = a 64-bit descriptor (flag bits above the buffer's physical address in the low 48 bits); `+0x081010` = the kick word (bits 0 and 4); then the wait. The driver-side page list is private to the driver. Established; see also [the HQ4 video DMA block](../mgras/video-sync.md) and [HQ3](../hq3/README.md).
- **Busy poll.** The wait reads the 32-bit word at graphics `+0x020000` up to 200 times and tests bit 12 (clear is done); revision 1 boards also write `0x55` to `+0x070808` and wait 500 microseconds between polls. Established. This is the only busy or idle status the video-option path polls for the CSC load. What sets and clears it: bit 12 of the busy register is the host-address-generator DMA busy bit (the diagnostic's name for it; bit 9 is the master DMA and bit 11 the raster interface DMA), so it is set while the HQ4 is moving the descriptor's data and clear when that finishes; that the Octane `+0x20000` word is the same register as the Indigo2 group's busy register at `+0x070104` is inferred. Unknown: what raises it relative to the kick store on an Octane board, would be settled by a read of `+0x20000` before and after a kick on real hardware.
- **Must it complete? Is anything read back?** The data does not have to move: the driver needs bit 12 to read clear within the 200 polls and checks nothing else. Nothing is read back (no table read, no DMA status or counter); the driver frees the buffer after the wait. On timeout it sets bit 1 of the word at `+0x081010`, logs, and the CSC load returns error 5. The table matters only if a model applies the CSC to the pixels. Established.

## 9. Options a model cannot skip, and the black-frame checks

Black frames reaching the sink are not caused by the CSC control failure alone: the CSC is still programmed (input `rgba_8`, `rgb_full`, output `yuv422_8`, `yuv_ccir`) and a wrong packing gives wrong colours, not zeros. Candidates (inferred, none observed): the source clip is black; the model reads the wrong memory (descriptor and `dataaddr` units); the CSC table never arrives because the model clears busy without delivering the bytes; the setup word selects a format the sink does not unpack. Checks: the first DMA buffer's bytes before conversion (non-zero means the problem is downstream) and the table buffer at the `+0x081000` descriptor. Setup-word bits 4:0 are the pixel format; bits 43:32 are set to `0xfff` with bit 44; the rest, including bit 47, are not decoded (unknown: would be settled by a capture of the setup word across formats).

## Where this is also referred to

- [MGRAS video and sync hooks](../mgras/video-sync.md): the graphics side of the video-texture request and the line counter.
- [HQ3](../hq3/README.md): the video DMA wait and the HQ4 busy bit.
- [MGRAS board identity](../mgras/board-identity.md): bit 7 of the HQ4 byte at `+0x71708` is clear when a video option board is present (inferred).

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Two register paths, and what must answer](#1-two-register-paths-and-what-must-answer) |
| reset values | Unknown: the power-on contents of the board's registers are not known, only what the driver writes at reset ([Reset values](behaviour.md#reset-values)); would be settled by a read-only capture of those registers from a real Octane with the option before the driver loads |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | [Interrupt period, counters and the preroll stall](#6-interrupt-period-counters-and-the-preroll-stall) |
| DMA and descriptor formats | [Interrupts and DMA](behaviour.md#interrupts-and-dma) |
| byte order | [Byte order and access widths](behaviour.md#byte-order-and-access-widths) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Timing and ordering](behaviour.md#timing-and-ordering) |
| revision differences | Unknown: what changes in the silicon between revisions of the Galileo, TMI, CSC and VGI1 parts beyond the driver's tests; would be settled by a manual or errata sheet for the board, none held ([Revision differences](behaviour.md#revision-differences)) |
| software expectations (IRIX, PROM, Linux) | Unknown: whether the PROM touches the board; would be settled by a firmware call-graph search for the `0x4210` id store. IRIX use is in [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | Unknown: the VGI1 setup word's pixel format codes and the converter's rounding, scaling and clamp rules; would be settled by a chip manual, or by loading a known table and reading converted pixels on a board ([Pixel formats and arithmetic](behaviour.md#pixel-formats-and-arithmetic)) |
| algorithms | [Interrupt period, counters and the preroll stall](#6-interrupt-period-counters-and-the-preroll-stall) |
| errata and driver workarounds | Unknown: what the two cache switches and the revision-1 graphics-chip pokes change, and any vendor errata; would be settled by tracing the driver's completion path and by an errata sheet, none held ([Errata and driver workarounds](behaviour.md#errata-and-driver-workarounds)) |
| board wiring | Unknown: whether the flex cables carry the display control bus or a sideband, and their pinout; would be settled by a schematic or a board photograph with the cable pinout ([Board wiring](behaviour.md#board-wiring)) |

Checklist: complete
