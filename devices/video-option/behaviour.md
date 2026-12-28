# Video option: reset, bring-up, ordering, revisions and wiring

Octane Digital Video option (EVO, Galileo 1.5, VGI1, `srv`, `mgv`): the facts that complete the behaviour checklist on the [video-option page](README.md). The register paths, VGI1 channel registers, interrupt cadence and CSC load are on that page and are not repeated here.

Also searched as: reset, power-up, probe order, attach order, `_srv_reset`, `srv_init_regs`, GAL direct register 3, TMI revision, CSC revision, board revision byte, hinv state word, missed-interrupt watchdog, force reset, I2C workaround, byte order, big-endian, Bridge GIO mode, slot B, flex cable.

## Sources and grades

Grades are established (what the shipped driver's or diagnostic's code does, read from its code and arguments; a statement about what the board does is then a software expectation), inferred (a reading that fits the code but is not shown by it) and unknown. Every fact below comes from the shipped 6.5.30 driver and the VL module as read in the chips repository (https://github.com/jamesbraid/chips, `devices/octane-digital-video`), plus the standalone video diagnostic's source for the same registers. No datasheet or chip manual for the board is held (the only published description indexed in `references/documents/INDEX.md` is the OCTANE Technical Report's product description, section 7.5.3.1, page 7-8, plus the flier 007-3606-001 on unsupported combinations, and a schedule file in the diagnostic tree) and no capture from a real board exists, so nothing here is hardware-measured.

## Reset values

- **Nothing is read back from a freshly reset board by the driver.** The attach path reads three revision bytes and stores them; it never tests another register against an expected power-up value. Established.
- **What the driver itself writes at reset.** GAL direct 3 = 1, a delay of 300 driver units, then GAL indirect 38 = 0, another 300, then `0x80`; the CC default table sets CC indirect 38 to `0xa0` (field-interrupt enable bits 7 and 5) and the CC1 interrupt set-up later leaves it at `0xa2`. These are values written by software, not values the chip holds on its own. Established (writes).
- **What the reset registers are.** The standalone diagnostic's header names GAL direct 2 as the revision register (Galileo, TMI and CSC), GAL direct 3 as the software reset register, direct 4 as unused, direct 5 as scaler initialisation and directs 6 and 7 as the TMI and scaler address and data pair. Its board reset writes 1 to GAL direct 3, waits, then resets the two-wire bus through GAL indirect 38 (0, then `0x80`). That settles that indirect 38 is the two-wire bus reset, not a chip reset. The CSC has its own reset register (CSC direct 2, written 1 then 0). TMI reset is GAL direct 3 value 4. Scaler reset is bit 0 and TMI hardware reset bit 2 of GAL direct 5, with bit 3 pulsing the scaler. Software expectation (diagnostic source and driver agree on the writes; the register names are the diagnostic's).
- **VGI1 reset.** The diagnostic resets the DMA engine by writing its system mode register with a video-reset bit set, waiting 300 units, rewriting it with the bit clear, waiting again, then disabling interrupts, aborting any DMA, turning the trigger off and clearing status on both channels. It then requires the interrupt bits of both status registers to read zero and reports an error if they do not. So a model should read no event bits on either channel after that sequence. Software expectation. The system mode fields the diagnostic sets are the page size, the arbitration method and a burst hold-off of 4 as well as the reset bit.
- **Power-on contents of GAL, TMI, CC, AB and CSC registers, and of VGI1's channel configuration, `hparam`, `vparam`, `stride`, `dataaddr` and `descaddr` registers.** Unknown: would be settled by a read-only capture of those registers from a real Octane with the option, taken before the driver loads. A model may return zero: the attach path ignores every read-back except the three revisions and the id byte, so zero is accepted (established).

## Bring-up sequence

The one-time order is fixed by the driver and listed in the chips page; the parts that decide whether the board attaches are:

1. The Bridge in GIO mode is claimed (widget status bit 5 clear), and four GIO slots are probed with a 32-bit read at slot offset 4 masked to seven bits. Slot 0 must give `0x11`; the others must fault or read zero. Established.
2. The graphics side must already be attached: the driver writes `0x4210` at graphics base plus `0x61000`, reads the byte at `+0x70008` and requires `0x11`. Without it the driver prints that no video board was found and stops. Established.
3. Four display-control-bus control stores (`0x1` at `+0x61070`, `0x4210` at `+0x61068`, `0x208a` at `+0x61050`, `0x1004` at `+0x61060`), plus `0` at `+0x61010` when the graphics chip revision byte is 1. Established.
4. Reset (above), with the three revision reads: GAL direct 2, TMI indirect 147 and CSC direct 3. Established for the writes and reads.
5. Register tables in this order: EDH, input standard detection, crosspoint, video in, video out, genlock, CC, AB, CSC (direct 2 = 1, delay, direct 2 = 0), TMI (with delays of 500 microseconds between three table writes), CC1 I/O, CC1 interrupts. Established for the order; the values are in the chips register map.
6. VGI1 presence (README section 2): GIO_ID test, read CHIP_ID, write SYSMODE `0x101`, write 0 to channel 1 setup. Established.
7. The two-wire (I2C) bus set-up, skipped on boards whose revision nibble is below 4. Established.
8. If installed memory exceeds 1.5 GiB the driver reserves low memory for the board's DMA. Failing that, the whole load fails. Established.
9. A user-space initialise command (ioctl `0x7664000a`) re-runs the register tables after another reset write to CC indirect 38. Established.

No firmware, microcode or FPGA image is loaded: no routine for it exists in the driver and the overlay ships no image tree. The board is fixed-function plus register-programmed. Inferred (absence of a code path, not a statement by the vendor).

## Byte order and access widths

- The guest is big-endian. VGI1 registers are 8 bytes wide and are read and written with one 8-byte access; the identification register therefore reads as the bytes `00 00 00 00 00 00 RR 11` at offsets 0 to 7, and the 32-bit read at offset 4 returns `0x0000RR11` in the guest's order. Software expectation (the driver's 8-byte load and a big-endian guest; no measurement).
- Every DCB register of the four blocks (AB, CC, GAL and CSC; TMI sits inside GAL) is a byte. The block's direct registers sit at a stride of `0x80` from offset 8 within it. 16-bit TMI values are written as two bytes through the indirect pair. The CSC table and coefficients go low byte first. Established.
- Nothing is byte-swapped by the Bridge: the driver's `srv_bridge_config` table, passed to `giobr_bridge_config` at attach, gives each configured device the attributes `0x00214000` (real-time, coherent and guaranteed-rate bits, no swap bits), so the board reads descriptors and pixels in the order they sit in memory. Established (`srv_bridge_config.o`, data section).
- The two descriptor and data-address registers hold 64-bit values; a model must not split them into 32-bit halves. Established for width. The bit layout is on the README page (section 4); the `dataaddr` units remain unknown there.

## Interrupts and DMA

[README section 4](README.md#4-vgi1-channel-registers-answers-the-8-byte-accesses-at-0x1010-0x2010-0x1200-0x2200-0x1300-0x2300) holds the channel registers, descriptor entries and status bits. [Section 6](README.md#6-interrupt-period-counters-and-the-preroll-stall) holds the interrupt period. Two facts it leaves out:

- The driver reserves its buffer pools in low memory at attach when memory is above 1.5 GiB, which implies the board's DMA reaches only low memory. Established for the driver's action, software expectation for the hardware limit.
- GIO lines 4, 6 and 7 are allocated at attach and 5 for a second VGI1 (line 4 is the DMA interrupt, 6 the CC1 field interrupt, 7 is not connected). The attach path never needs any of them raised; only a transfer does. Established for the driver.

## Error behaviour

- **Unreadable board pieces at attach.** A failed probe prints and returns; revision below 4 on GAL, TMI or CSC does not stop attach but switches off the two-wire bus step and a workaround (below); a revision past the limits logs and bails. Established for the paths, unknown for the exact limit values (the chips page marks them from stripped code).
- **No VGI1.** The attach succeeds and several later ioctls dereference the cleared state pointer, which faults the guest kernel (README section 2). Established.
- **I2C bus.** Every two-wire byte polls GAL indirect 37 bit 7 up to 1000 times with a 10-unit delay; on timeout the driver writes `0xc3` to that register and returns an error that `srv_init_regs` ignores. A model that never answers costs time, not a hang. Established.
- **Transfer errors.** An error status bit, a missed field or an out-of-order event aborts the request and re-issues it (README section 5). Established.

## Timing and ordering

- Delays in the driver are in driver units (`us_delay`): 300 after the GAL direct 3 write and after the first GAL indirect 38 write, 20 after CSC direct 2 = 1, 500 microseconds between the TMI table writes. A model that skips them is not shown to fail: the sequence has no poll in those intervals. Inferred.
- Ordering that matters: the id store `0x4210` before the id read; GAL direct 3 write before the GAL direct 2 read; AB 16-bit addresses written high byte then low byte. Established.
- A periodic 25-tick timer force-resets the chip when a transfer is active and no interrupt has arrived for about two seconds. Established for the driver ([README section 6](README.md#6-interrupt-period-counters-and-the-preroll-stall)).
- Real field-rate timing for a transfer (one vertical pulse per field, CC1 interrupt at the true field period) is README section 6.

## Pixel formats and arithmetic

- The packings the colour-space converter accepts, and their VL numbers, are in [README section 7](README.md#7-colour-space-converter-csc). The VGI1 setup word's bits 4:0 select the memory pixel format (README section 9); the format codes themselves are unknown there.
- The OCTANE Technical Report (Silicon Graphics, 1997, section 7.5.3.1, page 7-8) says the converter has a 24-bit internal data path and 15-bit coefficients, a hardware unit that keeps hue constant for extreme YUV colours going from YUV to RGB, a peak error of 0.1 percent for one pass and 4.2 percent over 100 round trips, and that the memory interface can pack 24-bit RGB. It lists the signal formats: 4:2:2 (two inputs, two outputs), 4:4:4, and RP-175 RGB, each at 8 or 10 bits, PAL or NTSC. Established for the product description.
- The arithmetic the CSC applies (coefficient scaling, rounding, clamp, range conversion) beyond that description is unknown: the driver only loads a table of up to 1024 bytes (16-bit values, low byte first) and up to nine coefficients, and no datasheet or capture gives the formula. It would be settled by a chip manual or by loading a known table and reading converted pixels on a real board.

## Revision differences

- **Board revision byte.** GAL direct 2: the low nibble is compared with 4. Below 4 clears the two-wire workaround flag and `_srv_init_i2c` is skipped. The `hinv` line prints the byte as `major.minor`; the posted line `4.2` goes with the byte `0x24` (inferred from that one pairing), so the low nibble is printed first, as the major number, and the high nibble second. That is also the nibble the driver tests. Established for the test, inferred for the printed split; a second `hinv` line with a different board revision would settle it.
- **TMI revision** (indirect 147): printed in `hinv`; 13, 14 and values above 15 make the VL module disable texturing. Established.
- **CSC revision** (direct 3 read plus 1): printed in `hinv`; below 4 disables a workaround. Established for the test.
- **VGI1 revision** (GIO_ID bits 15:8): printed at attach, never tested. Established.
- **Graphics chip revision 1** adds a store of 0 at `+0x61010` at attach and a store of `0x55` at `+0x070808` with a 500-microsecond wait inside each poll of the CSC-load busy bit ([README section 8](README.md#8-the-hq4-video-dma-that-delivers-the-csc-table)). Established.
- What changes in the silicon between revisions is unknown: would be settled by a manual or errata sheet.

## Software expectations

- IRIX 6.5 original through 6.5.30: the `srv` driver in the optional `impactvideo` subsystem, the VL module `mgv.so`, `videod` and `libvl`; the Indigo2 sibling uses a different driver (`mgv`) and is not this board. Established.
- Smoke 5.0 and Flame/Flint use the board through VL; what they wait for is in README section 6. Established.
- The `hinv` strings are `GALILEO15 Board: part 030-0931-003 rev C` from the board's one-wire part and `Digital Video: unit 1, revision 4.2, TMI: revision 2, CSC: revision 1`. Established for the format, observed in two public posts for the values.
- Linux, X.Org and OpenBSD: no driver for the option was found. The X.Org `impact` driver 0.2.0 and OpenBSD's `impact(4)` drive only the graphics board's own registers, and neither touches the video option's blocks. Observed by search of those two sources, not exhaustive.
- The stock IP30 PROM 4.17 (`IP30prom.bin`, SHA-256 `ee4722ca...9972`) does not store `0x4210` to the board's id window: the image's executable part (offsets `0` to `0x94000`, plain MIPS code, not compressed; the rest is data and zero fill) holds no immediate `0x4210` and no word `0x4210` or `0x42104210`, while the same scan finds the immediate `0xcc` in the first routines it was checked against. Inferred: a value built another way (loaded from a table, computed) is not excluded by a constant scan, and other PROM revisions are not held.

## Errata and driver workarounds

- **I2C workaround flag**: set at attach, cleared when the board revision nibble is below 4; its only consumer is `_srv_init_i2c` (GAL indirect 36 and 37 writes `0x80, 0x55, 0xa0, 0x19, 0xc1`). Established.
- **Cache workarounds**: two switches, both CPU cache maintenance that changes nothing the board sees. `srv_coherency_war` makes `srv_dma_req` write the descriptor array back from the data cache before the DMA. `srv_invalidate_war`, which `srv_attach` sets to whether the kernel's `_heart_invalidate_war` is non-zero, makes the completion path invalidate the buffer's pages before the client reads them (`_srv_dmrb_info`). Established (`srv.a` of the 6.5.30 `impactvideo` overlay, `usr/cpu/sysgen/IP30boot/srv.a`, sha256 `829bae1f9d5c5753...`, from `impactvideo_6530m.sw`, sha256 `9bc8113b...`).
- **Missed-interrupt force reset**: the 25-tick timer resets the chip after about two seconds without an interrupt (a driver recovery for lost interrupts, not documented as a chip erratum). `srv_check_for_missing_interrupt` defaults to on. Established.
- **Revision-1 graphics chip pokes** at `+0x61010` and `+0x070808` above. Established for the stores, unknown for what they cure.
- Vendor errata for any of the board's chips: unknown; none is held.

## Board wiring

- The board sits in slot B of the Octane XIO module (graphics in slot A), tied to the graphics board in slot A by flex cables, with a daughterboard on the video board. Software expectation (the OCTANE Channel Option Installation Guide 007-3546-001 puts option boards in slots B and C and, beside a single-width graphics board, D, with the graphics board in A, and installs its own option only in B; the digital video option's own installation guide is not held, so slot B for this board rests on the driver). The OCTANE Technical Report (section 7.5.3.1, page 7-8) confirms it is a one-slot XIO board; whether the flex cables carry the display control bus itself or a sideband is unknown: would be settled by a board photograph with the cable pinout or a schematic.
- The register path is the graphics board's display control bus window at `+0x70000` to `+0x73fff`; the DMA path is a Bridge widget (part `0xc002`, manufacturer 54) running in GIO mode with VGI1 as slot 0 at `0x200000` (4 MiB), a second VGI1 at `0x600000` (2 MiB, ignored by default), further slot windows at `0x700000` and `0x800000`. Established for the driver's mappings, software expectation for the hardware layout.
- GIO interrupt lines: 4 VGI1 DMA, 6 CC1 field, 5 second VGI1, 7 unused. Established for the driver's handlers, software expectation for what the chips drive.
- The crossbar port of the option's Bridge widget is not recorded by any source held. The IP30 kernel's symbol names show widgets found by probing (`xbow_widget_present`, `xwidget_register`) and no table keyed to the option; the objects were not read function by function, so a port table is not ruled out (inferred). The driver finds that widget by part number (`0xc002`), not by port, and the option's registers are in the graphics board's own window, so nothing the driver does depends on the number. The Channel Option guide 007-3546-001 puts option boards in XIO slots B, C and D without naming a widget; graphics boards in the owner captures of the [captured-values table](../mgras/board-identity.md#captured-values) sit on widgets 10, 11 and 12 ([Octane and Origin attachment](../mgras/board-identity.md#octane-and-origin-attachment)). What would settle it: an `hinv -mv` capture from an Octane with the option, which none held.
- The graphics board marks a present option in its board-config byte ([board identity](../mgras/board-identity.md)); that bit is inferred.

## Still unknown

| Unknown | Would be settled by |
|---|---|
| Power-on values of the board's registers | read-only capture from a real option before the driver loads |
| CSC arithmetic and the setup-word format codes | chip manual, or known-table load with pixel read-back |
| Which flex-cable lines carry the display control bus | schematic or board photograph with pinout |
| What the revision-1 pokes change | revision-1 board behaviour |
| Whether the PROM writes the video option at all (partly answered: a constant scan of the stock IP30 PROM 4.17 finds no store of `0x4210`, inferred, see [software expectations](#software-expectations)) | a scan of other PROM revisions, or a trace of their boot writes |
