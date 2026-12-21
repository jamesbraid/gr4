# Indigo2 host-interface start-up, flow control and the context-switch trigger

What the IRIX kernel, the Indigo2 PROM and the OpenGL client do to bring up and drive the host interface (HQ3) of an IMPACT board on the GIO64 bus of an Indigo2 (IP22 and IP28): the reset and configuration words, the high-water level, the command port and its framing, the context-switch trigger, the idle wait after `glFinish`, and where the board revision comes from. The Octane and Origin counterpart is [the HQ4 host interface](hq4-host-interface.md); the register group side by side is in [the Indigo2 group against the Octane group](interrupts-and-hq3-group.md#the-indigo2-hq3-group-against-the-octane-hq4-group).

## Sources and grades

- 6.5.22 `IP22boot/mgras.a` (SHA-256 `188ae643e521661ee30735f44964ddb99d0dcb083280368422ef1c289b9c4b63`) and `IP28boot/mgras.a` (`ce4cd9a23f54e9af91093875acb232ed5207b739078d128f5ef80692bb8384a9`), members `mgras_init.o`, `mgras.o`, `mgras_retrace.o` and `mgras_tex_io.o`, read as disassembly. Offsets are text offsets in the named member. The 6.5.30 Octane `IP30boot/mgras.a` (`32a535dc595727594b6ddf50897d87fced83202f5f78d271d22d97ab330f4614`) is the comparison.
- The Indigo2 client, `libGLcore.so` for `IP28GR432` of IRIX 6.5.0 (`eca0027567a5ae885ca2a996349ef838c07364c6c2e7535ba65076eb359a5c2e`), by virtual address.
- The IP22 PROM 5.3 Rev E (`7b3eb33889bcc40c3dadc7093c06d3e221b6e2a5073acc556f62932b08b6cd8a`, loaded at `0xbfc00000`).

Grades: **software expectation** is a store, load or constant read in the code at the address given, and what the software therefore assumes of the board, which is not a measurement; **inferred** is reasoned from those; **unknown** says what would settle it. Nothing here comes from a board. No IRIX source was opened.

## Summary

| Item | Answer | Grade |
|---|---|---|
| High-water level | `0x050020` is written `36 - 2*A` on an IP22 (R4x00) kernel and `32 - 2*A` on an IP28 (R10000) kernel, where `A` is the kernel global `ip22_bufpio_adjustment` when it is above 0, otherwise `A` counts as 0. The PROM writes the IP22 form, reading `A` from a word of its own image that holds 3 (level 30). The level written is read back, in the FIFO status word, as the limit that host writes are throttled against. | software expectation for the stores and the formula; `A` is 0 except on an IP22 processor above 240 MHz with Config.EC = 2 (software expectation, 6.5.22 miniroot kernels); the throttle role is inferred |
| Trigger `0x050050` | The value `0x4fc`, written once per switch after the host-interface program is idle and flag-19 is the only enabled interrupt; the kernel then sleeps until that interrupt. Full sequence [below](#the-context-switch-trigger-0x050050). | software expectation for the sequence; what `0x4fc` is on the board is inferred (see below) |
| Endian bits | Every shipped write sets all three bits and no shipped code clears one. Whether a little-endian host must clear them is unknown. | software expectation (writes); unknown (effect) |
| Packet framing | The same words as on an Octane, stored 32 bits at a time to one port; a 64-bit packet is a header word at the doubleword address and the payload word at `+4`. | software expectation (addresses and widths); inferred (that the port accepts either half) |
| Board revision | Bits 15:8 of the word at the board base, stored in byte 55 of the board record by `MgrasGatherInfo`. That the word is the GIO product-identification word is inferred. | software expectation (bit position and store); inferred (the word's name) |
| Idle wait after `glFinish` | The word at `+0x070000`, bit 1, set when idle, polled with no limit. | software expectation |

## Reset and configuration words

The kernel's `MgrasReset` (IP22 `mgras_init.o` `0xef8`; IP28 the same routine) and the PROM (`0xbfc16c70`) do the same thing:

1. Clear the board's reset line in `PORT_CONFIG` (the byte at `0x1fbd901f`): bit `0x02` for the board in the graphics slot, `0x04` for a second board; wait 10 microseconds; set it again.
2. Write `0x7e8d` (kernel; `0x8d` in the PROM) to `+0x050000`, the host-interface configuration word, and `0x765b900f` to `+0x050114`, the GIO configuration word.

`MgrasInitHQ` (IP22 `mgras_init.o` `0xfb4`, IP28 `0x1048`) then writes, in this order: `+0x050000` = `argument | 0x7e8c` (the argument is the engine-count bit; the stall bit 3 is set), `+0x050114` = `0x765b900f`, and the FIFO levels of the next section, and ends by clearing the interrupt and flag state: `+0x05000c` and `+0x050014` = all ones, `+0x050010` = `0x0011000f`, `+0x05001c` = all ones, then `MgrasInitDMA` and `MgrasInitDCBctrl`. The PROM's version (`0xbfc16d2c`) differs in three values: configuration `argument | 0x8c` without bits 14:9, data-FIFO delay `0x64` where the kernel writes `0xfff`, and it then clears `+0x050008`, `+0x050010` and `+0x050018`. **Software expectation.**

**Endian bits.** Bits 1:0 of `+0x050114` are named for GIO and display-bus big-endian ([byte-order notes](../../devices/hq3/byte-order.md)); bit 2 of `+0x050000` is named big-endian. The writers above, `MgrasGatherInfo` and the GE download (which reads the word, sets bit 6 and restores the saved value) all store values with the three bits set, and the context switch saves and restores the word as read. No store in the four IP22 and IP28 members, and none in the PROM, clears one of the bits. **Software expectation** for those stores; the effect of a clear bit, and whether the GIO bus's own little-endian bit overrides the two, is **unknown**: the specifications held say the bus treats the two modes alike and the endian bit is for the devices ([questions](../../questions/README.md#indigo2-host-interface-open-items)).

## FIFO levels and the high-water level

`MgrasInitHQ` writes these words of the group (the PROM's values match unless noted):

| Word | Offset | Value | Role |
|---|---|---|---|
| command FIFO high-water | `0x050020` | `36 - 2*A` (IP22), `32 - 2*A` (IP28) | below |
| command FIFO low-water | `0x050024` | `0x14` | software expectation |
| command FIFO delay | `0x050028` | `0x64` | software expectation |
| data FIFO high, low, delay | `0x05002c`, `0x050030`, `0x050034` | `0x28`, `0x14`, `0xfff` (PROM `0x64`) | software expectation |
| buffer FIFO low, high, delay | `0x05010c`, `0x050108`, `0x050110` | 2, 6, `0x8c` | software expectation |

`A` is `ip22_bufpio_adjustment`, a global the kernel's machine code defines; the graphics objects only read it. **Read from the held 6.5.22 miniroot kernels (software expectation; other releases not read):** the word is 0 in the kernel's data image; the IP28 kernel stores 0 to it once during start-up and nothing else writes it, so `A` is 0 and the level is 32. The IP22 kernel writes it in one place only: it stores 3 when the processor clock, computed in whole MHz from the kernel's timer calibration, is above 240 and CP0 Config bits 30:28 (the `EC` field) equal 2, and otherwise leaves it 0. So every IP22 processor at or below 240 MHz gets level 36 and only a faster part with that clock-divide field gets 3 (level 30), which is the constant the PROM always uses. The stores show the shape: when `A` is not above 0 the level is 36 or 32, otherwise two less per unit. The PROM reads the word at `0x9fc6d3a4`, which is in its own flash image (file offset `0x6d3a4`) and holds 3, so the PROM programs 30. **Software expectation** for the arithmetic; the PROM's constant is a software expectation for the fast-processor case only.

Role, **inferred**: the FIFO status word (`+0x070004`) shows the programmed mark in bits 28:22 and the occupied depth in bits 6:0. Before every 32-bit store of the context-switch image the kernel waits until depth is at most the mark minus 2 (`MgrasCtxsw`, IP22 `mgras.o` `0x6dc8` to `0x6e24`). Interrupt line 0 (`MgrasFIFOInterrupt`, `mgras.o` `0x6fe4`) serves the high-water source (enable bit 27) and, when it fires with status bit 4 set, swaps the enable to the low-water source (bit 26). The same handler pairs data-FIFO bits 31 and 30 with status bit 8. What each bit of the status word means in hardware is not known.

## Command port and packet framing

- **Kernel.** Header words and payloads go to the doubleword `+0x070080`. A 64-bit packet is one `sd` of `header << 32 | payload` to `+0x070080` (`MgrasInitHQ` sends `0x000c0004_00000e00`, the formatter mode command with its default `0x0e00`; the PROM sends the same two words as two `sw`, header at `+0x070080`, payload at `+0x070084`). A header-only command (`0x00003700` buffer swap, `0x0000f400` after switching to the kernel's own context) and every word of the context image is a 32-bit `sw` to `+0x070084`. **Software expectation** for the addresses and widths.
- **Client.** The IP28 client stores every header and payload word as a 32-bit `sw` to the one address `+0x074080` (`lui 7; ori 0x4080` throughout, for example `__glMgrim_Flush` at `0xda7beb0`, `__Mgr_ReturnMode` at `0xdaae884`). Header-only commands such as flush `0x3600`, clear `0x1500`, `0x4a00` and `0x4c00` are one store. **Software expectation.**
- **Frame.** A header word carries the payload byte count in bits 7:0 and the command in bits 20:8; the payload follows in whole words; an inline block is `0x80000000 | length`. This is the framing of [the command stream](../opengl/gl-commands.md#word-framing), and nothing the Indigo2 builds store differs from the Octane's except the port address. So for an Indigo2 host there is no second frame format. **Software expectation** for what the code stores. **Inferred** that the port takes the next word whichever half of the doubleword the address names (the kernel uses `+0x70080` and `+0x70084`, the client `+0x74080`); no shipped code tells the halves apart.
- **Status the client reads.** The words the Indigo2 code uses, with the Octane word each pairs with: user status `+0x070000` (`+0x020000`), user flags `+0x070008` (`+0x020010`), flag clear `+0x07000c` (`+0x020018`; `__Mgr_ReturnMode` writes `0x20000` there before a query) and display-bus room `+0x070100` (`+0x020100`). **Software expectation** for the Indigo2 offsets the code uses; the pairing is the one in [the group table](interrupts-and-hq3-group.md#the-indigo2-hq3-group-against-the-octane-hq4-group).

## The context-switch trigger `0x050050`

`MgrasCtxsw(board, incoming, outgoing)` (IP22 `mgras.o` `0x6aec`) takes two board semaphores and arms a 100-tick watchdog (reported as a context-switch timeout), then, in order. Offsets are from the board base.

1. Save the outgoing record: `+0x050000`, `+0x050114`, `+0x050018` and `+0x050010` into offsets 20, 24, 32 and 28 of the outgoing context's kernel record. If the board has a geometry engine, write `+0x050000` back with bits `0x88` cleared (the stall bit 3 and bit 7).
2. If user flag bit 16 (`+0x070008`) is clear, wait for the host-interface program to go idle: read `+0x070104` until bit 9 reads set (a master DMA running) or both bit 9 and bits 2:0 read clear. If bit 9 was set, enable only interrupt bit 16 (`+0x050018` = `0x10000`, `+0x05001c` = `0xfffeffff`) and sleep on the semaphore its handler releases. If the outgoing context is the one already loaded, also read `+0x070104` up to six times until bit 9 is clear.
3. Enable only interrupt bit 19 (`+0x050018` = `0x80000`, `+0x05001c` = `0xfff7ffff`), write **`0x4fc` to `+0x050050`**, and sleep on the semaphore the bit 19 handler releases (the context is saved when it fires). A switch already in progress is an error.
4. Enable only interrupt bit 6 (`+0x050018` = `0x40`, `+0x05001c` = `0xffffffbf`), write the incoming GIO configuration word (image word at `+24`) to `+0x050114`, and store the incoming image's 63 words, in order, as 32-bit `sw` to `+0x070084`, each after the FIFO check of the previous section. Clear image word 1 bits 26, 29, 30 and 31 (not for the default context) and bit 27 (always).
5. Sleep on the semaphore the bit 6 handler releases (the context is loaded). Then: save `+0x050008` bit 5 into the outgoing record, write `0xf0` to `+0x05000c`, restore `+0x050000`, write all ones to `+0x05001c`, restore `+0x050018` (the incoming record's value in the low 26 bits, the board's own top six bits kept), write all ones to `+0x050014`, restore `+0x050010`, and if the incoming context is the kernel's own, store `0x0000f400` to `+0x070084`.

**Software expectation** for every store and wait above. `0x4fc` is, **inferred**, the host-interface program word address of the context-save routine: the Octane kernel writes the same value to its trigger `+0x130500` after the same kind of wait, and its program's `hq3ctxsw` module holds the switch code ([the transaction on the Octane](hq4-host-interface.md#context-switch-transaction)). The Octane differences are the semaphore bit for the second handshake (28 there, 6 here) and the idle test. Nothing was written to `+0x050050` by any other shipped path in the four members read.

## Board revision

`MgrasGatherInfo` (IP22 `mgras_init.o` `0x884`, the shift and store at `0x8e8` to `0x8ec`; IP28 `0x8e8` to `0x90c`) loads the word at the board base, shifts it right 8 and stores the low byte at byte 55 of the board record. So the revision byte is **bits 15:8 of the word at the board base** (software expectation). That this word is the GIO product-identification word of the GIO specification's layout is **inferred**, as is the example that an identification word of `0x00050190`, the value the held header records, would give a revision byte of `0x01` ([registers.toml](../../devices/mgras/registers.toml) grades `GIO_ID` inferred). The Octane build takes byte 55 from bits 31:28 of the same word instead (6.5.30 IP30 `mgras_init.o` `0xbf8`: shift right 28). The record is the 204-byte reply of the board-information request, so the byte reaches user programs. Nothing in the IP22 and IP28 members reads it back; on the Octane `MgrasPrivate` (6.5.30 IP30 `mgras.o` `0x6e38`) compares it with 1 to choose between two log messages. The kernel's own choices (microcode image, engine counts) use the product field and the geometry-engine revision read at `+0x028004`. `MgrasProbe` (IP22 `0x774`) reads only the identification word's product code, size and ROM bits and the two words at `+0x050000` and `+0x050114`, each through a bus-error-protected read (the order on [the second-board page](../../devices/mgras/indigo2-second-board.md#probe-as-the-prom-and-the-kernel-make-it) is the 6.5.0 reading). This 6.5.22 build does not import the memory controller's revision in the probe: `mc_rev_level` is used only as an argument of the geometry-engine download (`MgrasGatherInfo`, `0xc04`). **Software expectation** for the loads, shifts and stores; the word's name and the example above are inferred.

Unknown: which board revisions exist and what the byte's values mean. A captured `gfxinfo` listing of an Indigo2 board would show it.

## Idle wait after `glFinish`

On the Indigo2 client, `__glMgrim_Finish` (`0xda7bf30`, 120 bytes) first calls one routine through the global offset table with the argument `0x0bd0` (the committed listing labels it `__glMgrim_GetBooleanv`; the listing's labels for such calls can be wrong), then reads the word at the mapped board base plus `0x070000`, tests bit 1 (`andi 2`), and returns if it is set. If it is clear it re-reads and re-tests in a loop with no delay, no counter and no timeout. **Software expectation.** The kernel's `MgrasWaitForRSSIdle` (IP22 `mgras_tex_io.o` `0xfc4`, same in IP28) reads the same word, returns at once when bit 1 is set, and otherwise polls it once per microsecond for 3,000,000 passes and then logs an error through `cmn_err` and returns. **Software expectation.** On an Octane the word is `+0x020000` and the sense is the same ([status waits](hq4-host-interface.md#status-bits-and-waits)). Bit 1 set means idle is a **software expectation** (both loops treat set as done); the bit's name (`pipe_idle`) is [inferred](../../devices/hq3/registers.toml). What that first call does on the board is not shown: its target was not identified for this page, so a driver that must match `glFinish` can rely on the poll of bit 1 alone.

## Still unknown

| Unknown | Routes tried | What would settle it |
|---|---|---|
| Value of `ip22_bufpio_adjustment` on a running IP22 or IP28 kernel | Read every graphics member that names it (two readers, both `MgrasInitHQ`); the PROM's own constant (3) | Answered for the 6.5.22 miniroot kernels (see the paragraph above); a 6.5.30 IP22 or IP28 kernel is not read, and a read of `+0x050020` after boot on a real machine would confirm the level |
| Whether a clear endian bit changes the byte lanes of the host's accesses | Every store in the four members and the PROM; the bus and memory-controller specifications | A little-endian host run against a board, or the chip description |
| What `0x4fc` selects, and what interrupt bits 6, 16 and 19 are | The Octane trigger and the switch code in the host-interface listing, undecoded | The program's switch module read with its instruction set |
| Which half of the command port's doubleword the board decodes | Addresses and widths of the shipped stores | A bus trace of one header-only command |
