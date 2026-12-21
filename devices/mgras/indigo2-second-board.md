# A second IMPACT board in the Indigo2's second GIO slot

What changes when a Solid IMPACT board is the second graphics board of an Indigo2 (IP22 or IP28): the one that sits in logical GIO slot 1 (connectors C and D), beside the primary board in logical slot 0 (connectors A and B). The board is the same board; everything that differs is the address window it answers in and the host-side wiring of its slot. The host-side facts (the slot map, interrupt demultiplexing, the memory-controller arbitration word) are in the chips repository, the chips repository's page on the Indigo2 GIO graphics slots (`platforms/ip22/gio-graphics-slots.md`); this page keeps the board side and the software that drives it.

## Sources and grades

Grades follow the legend in [AGENTS.md](../../AGENTS.md#7-published-documents).

- IRIX 6.5.7 source tree, own words: the PROM graphics library's init module (board table, probe, reset, interrupt registration), the diagnostic's board-info module (slot selection), the IP22 system header, the HPC3 header, and the GIO header (slot map comment), and the IP22 and IP28 machine-level kernel modules (`setgiovector` and the three fan-out handlers). The IRIX kernel's own MGRAS driver source is not in the tree, so kernel behaviour is from the shipped objects.
- Shipped objects, June 1998 IRIX 6.5 base media: `usr/cpu/sysgen/IP22boot/mgras.a` (sha256 `28674c261d4ffa28a255dfd752931da002c0b5516614a6f49e922975da3b165f`, member `mgras_init.o` sha256 `aeda17c1bbcffcfb9943acca8bffe4d126ebe95e58c56c0beb23d4bc088a57e9`) and `usr/cpu/sysgen/IP28boot/mgras.a` (sha256 `38b49485dc9faf441e362e22385ac6c4dbdf751dafc5d497d58dc1c456f4477f`, member `mgras_init.o` sha256 `8369b6d4a250d395123793a8dd339bfa0f158caa32cbf218fdb76a904725c9d7`). Offsets below are `.text` or `.data` offsets in those members. The 6.5.22 IP22 and IP28 archives are read on [the Indigo2 host start-up page](../../software/kernel/indigo2-host-startup.md); its reading of 6.5.22 `MgrasProbe` lists the product code, size and ROM bits and the two protected reads, and does not mention the identification word's bits 31:18, so this page's probe order is the 6.5.0 reading. No 6.5.30 IP22 or IP28 build was read.
- Shipped PROMs, loaded at `0xbfc00000` (image offset is the address minus that): IP22 5.3 Rev E (sha256 `7b3eb33889bcc40c3dadc7093c06d3e221b6e2a5073acc556f62932b08b6cd8a`) and IP28 6.2 Rev A, part 070-1477-002 (sha256 `a2c1cf6a8fcfe8e0bb8a82c77a0f3e4cb9b640fa995ee8a957069c993ede9246`). The IP26 board has no IMPACT driver: its 6.5 boot set carries only the stub object.
- Published: Indigo2 IMPACT Dual Head Installation Guide `007-3301-001`, printed p. 8 (Table 1-1, Figure 1-9 and the note under it) and p. 59; MC chip specification (revision 1.15, via the held Indy MC document) printed p. 22 (CPU memory map) and pp. 30 to 31 (`GIO64_ARB`); GIO bus specification v1.1 draft, printed pp. 2-12 and 2-13.

## Naming: three numberings for one slot

| Where | The primary board | The second board |
|---|---|---|
| Owner's and dual-head guides | GIO logical slot 0 (connectors A and B) | GIO logical slot 1 (connectors C and D); a Solid board goes in D |
| MGRAS driver and diagnostic | board 0, "slot 0" in the diagnostic's `mg_setboard 0` | board 1, "slot 1" in `mg_setboard 1` |
| IRIX interrupt layer and the IP22 system header | `GIO_SLOT_GFX` (value 2) | `GIO_SLOT_0` (value 0) |
| Memory controller | graphics slot (GRX) | expansion slot 0 (EXP0) |

The pairing of the guide's logical slot 1 with the memory controller's expansion slot 0 is **inferred**: the guide gives no addresses. It states that board 0 is the primary head and board 1 the second head (p. 59), and the driver's board 1 is the one at `0x1f400000`; that this is the slot wired to connectors C and D follows from there being only two IMPACT-capable logical slots, and nothing contradicts it. A third memory-controller slot (EXP1, `0x1f600000`) exists on some base boards and has no IMPACT code path: the driver's board table has two entries (`MGRAS_MAXBOARDS` is 2).

## What differs for board 1

| Item | Board 0 (primary) | Board 1 (second) | Grade, source |
|---|---|---|---|
| Base physical address | `0x1f000000` | `0x1f400000` | software expectation: board table in the driver's initialised data, IP22 `mgras_init.o` `.data+0x00` holds `0xbf000000` and `.data+0x24` holds `0xbf400000` (kseg1 forms); IP28 holds `0x900000001f000000` at `.data+0x00` and `0x900000001f400000` at `.data+0x30`. The PROM carries the same pair (IP22 PROM table at image offset `0x6d350`, entries 28 bytes apart; IP28 PROM table at `0x5b898`) |
| Slot window | 4 MB, `0x1f000000` to `0x1f3fffff` | 2 MB, `0x1f400000` to `0x1f5fffff` | established: MC specification p. 22; GIO specification p. 2-13; the GIO header's slot comment |
| Board aperture used | first 1 MB (`0x100000`) | first 1 MB (`0x100000`) | software expectation: the library sizes its map as the register structure (`MGRAS_MAPSIZE`, `MGRAS_TOP_OFFSET`); the kernel's attach routine maps a `0x100000`-byte region (`mgras.o`, see [its reading](readings/mgras.a-mgras.o.md)). Whether the board decodes more than 1 MB, or mirrors it, is unknown |
| All register offsets | as in [registers.toml](registers.toml) | the same offsets from the new base | inferred: the driver routines take the board base as an argument and `mgras_baseindex` turns a base back into the board number by comparing it with the two table entries (software expectation); no board-number-dependent register offset was seen in the routines read, which were the probe, reset, interrupt, retrace and DMA objects, not every routine |
| Product ID word read at base+0 | passes the probe | passes the probe | software expectation: the probe tests the same word at either base; no slot strap or head number is in it (below) |
| Slot index in the interrupt layer | `GIO_SLOT_GFX` | `GIO_SLOT_0` | software expectation: board-table field at entry offset `0x18` (IP22, 36-byte entries: 2 for board 0 at `.data+0x18`, 0 for board 1 at `.data+0x3c`) and `0x24` (IP28, 48-byte entries: 2 at `.data+0x24`, 0 at `.data+0x54`) |
| Reset line, `PORT_CONFIG` bit | `0x02` | `0x04` | software expectation: `MgrasReset` (IP22 `mgras_init.o` `0xe74`, IP28 `0xee8`) picks `2` when the table slot is the graphics slot and `4` otherwise, clears it in the byte at `0x1fbd901f`, waits 10 microseconds and sets it again; the IP22 PROM does the same at `0xbfc16c70`. The source names them `PCON_SG_RESET_N` and `PCON_S0_RESET_N` |
| Retrace acknowledge bit, `PORT_CONFIG` | `0x08` | `0x10` | software expectation: board-table field at entry offset `0x1c` (IP22) or `0x28` (IP28) holds 8 for board 0 and `0x10` for board 1; `MgrasRetraceInterrupt` (`mgras_retrace.o`, IP22 `0x120`, IP28 `0x130`) runs the board's retrace handler, then clears and re-sets that bit in the same byte |
| Interrupt lines it raises | GIO lines 0, 1 and 2 of the graphics slot | GIO lines 0, 1 and 2 of expansion slot 0 | software expectation: see below |
| Memory-controller arbitration bits | graphics slot: 64-bit size (`0x2`) and master (`0x800`) | expansion slot 0: 64-bit size (`0x4`) and master (`0x1000`) | software expectation: see below |

## Probe, as the PROM and the kernel make it

All four implementations agree on the order (IP22 PROM `0xbfc16868`; IP28 PROM `0xbfc0a8bc` to `0xbfc0a9ac`; IP22 and IP28 kernel `MgrasProbe`, `mgras_init.o` `0x770`; source: the PROM graphics library's init module, `MgrasProbe`). Software expectation.

1. A bus-error-protected 4-byte read at the base. A bus error means no board, so a missing board 1 is just a failed probe of `0x1f400000`.
2. The word read at the base must have bits 6:0 equal to `0x10` (the IMPACT product code), bit 16 set (a 64-bit GIO interface), bit 17 clear (no ROM) and bits 31:18 equal to 1. The held MGRAS.h value is `0x00050190`. The layout is the GIO specification's product identification word (pp. 2-12, 2-13). No bit of it depends on the slot.
3. Protected reads at base+`0x50000` (`hq_config`) and base+`0x50114` (`gio_config`).
4. The probe then ORs `0x802 << board` into the software copy of `GIO64_ARB` and stores it to the memory controller: `0x802` for board 0, `0x1004` for board 1 (kernels in IP22 and IP28, and the IP28 PROM). The IP22 PROM 5.3 Rev E ORs only `2 << board` (the size bit, not the master bit) at `0xbfc168b0`; the only other stores to that PROM's software copy are the base default (`0xbfc0cb74`) and another graphics probe (`0xbfc1ba10`) that sets or clears `2 << board` alone. So under that PROM an IMPACT in either slot is a 64-bit slave until the kernel's own probe sets the master bit. The IP22 PROM 5.3 Rev E is the only image with this difference; the 6.5.7 source it was built from sets both.
5. The board is marked found in the table. The kernel's per-board data, texture and resource allocators are indexed by the board number that `mgras_baseindex` recovers from the base.

The diagnostic ties the slot to the board number the same way: `mg_setboard 0` uses base `0x1f000000` and `mg_setboard 1` uses base `0x1f400000`, and the dual-GE script reports "Found boards in slot 1" for the second.

After the probe the bring-up is the same for either board: reset through `PORT_CONFIG` as above, then `hq_config` (`0x50000`) is written `0x7e8d` and `gio_config` (`0x50114`) is written `0x765b900f` (IP22 `MgrasReset` at `0xe74`, the IP22 PROM at `0xbfc16c70`, both software expectation). Neither value depends on the slot.

## Interrupts

The driver registers three vectors per found board, with the board number as the argument (`MgrasSetGioVectors`, IP22 `mgras_init.o` `0x410`; source: the PROM graphics library's init module): GIO interrupt line 0 to `MgrasFIFOInterrupt`, line 1 to `MgrasGeneralInterrupt`, line 2 to `MgrasRetraceInterrupt`, each in the slot taken from the board's table entry. So board 1's interrupts are registered at `GIO_SLOT_0`, using the same three line numbers as board 0 in its own slot. The lines and how the kernel tells the slots apart are on the chips repository's Indigo2 GIO graphics slots page (section "Interrupts"). Software expectation.

What the GIO specification says about use: its interrupt section reserves lines 0 and 2 for graphics boards and tells option-slot devices to use line 1 only (p. 2-12). The IMPACT driver uses all three lines in expansion slot 0 anyway, and the Indigo2 kernel provides slot 0 status bits for all three (`EXTIO_S0_IRQ_2`, `EXTIO_S0_IRQ_1` and `EXTIO_S0_RETRACE`). Software expectation for the driver and header; that the board's HQ3 really drives all three pins in slot 0 follows from the dual-head product working and is inferred.

## DMA

Nothing in the MGRAS objects touches the memory controller's graphics-DMA registers (`0x1fa02xxx`) or the DMA-sync select bit of `PORT_CONFIG`; the only absolute addresses the IP22 members form are `CPUCTRL0`, `GIO64_ARB` and `PORT_CONFIG` and the margin word at `0x1fbd9878`, and the board's DMA module (`mgras_dma.o`) does not refer to a board number or slot at all (software expectation by search of the IP22 and IP28 disassembly). The board moves data as a GIO bus master through its own host-interface engine, which is why the memory controller must be told the slot can be master (`EXP0_MST`, `0x1000`, for board 1). Whether the memory controller's byte-order setting for expansion slot 0 (`CPUCTRL1` bits `EXP0_FX` and `EXP0_LITTLE`) matters to the board's DMA is unknown: the graphics slot has no such pair, and no shipped Indigo2 kernel or PROM writes the EXP0 pair (checked in the source tree). What would settle it: a DMA capture of the second board on a little-endian host, or the MC specification's description of the DMA path, which is silent on it.

## Head identification

There is no slot or head number in the board. The first word (`GIO_ID`) and the identity words (`HQ_REVISION`, `BDVERS1`, `BDVERS2`, see [board-identity.md](board-identity.md)) are the same for a board in either slot, and the host takes the head number from the slot the board answers in: `gfxinfo` prints board 0 (primary head) and board 1 (the second head) in the order of the driver's table (dual-head guide p. 59). Inferred for the objects (the probe and bring-up read the same words at either base; the other routines were not all read); the identity words of a board in slot 1 are not captured anywhere held. What would settle that: a `gfxinfo -v` capture of a two-board Indigo2.

## Open items

- Unknown: whether a board in slot 1 mirrors its 1 MB aperture inside the 2 MB window. Settled by the board's address decode, which no held document gives.
- Unknown: the meaning of the extra word in the PROM board table that reads 0 for board 0 and 1 for board 1 (IP22 PROM table `+0x14`, IP28 PROM table `+0x20`). Nothing the PROM does with it was traced; the PROM routines that index the table by that field would settle it.
- Unknown: the request code `0x6d670020` in `MgrasPrivate` pulses the memory controller's single graphics reset bit (`CPUCTRL0` bit 10) for 5 microseconds and waits 30 ms, for a caller whose credential field at +8 is zero (inferred superuser). Which slot's board the pulse resets is not selected by the call; whether it is the graphics slot only is inferred, not read. The request handler's code (does it take a board argument) or a pulse on a two-board machine would settle it.
- The 6.5.22 board table, reset, interrupt and retrace routines and any 6.5.30 IP22 or IP28 archive were not read for this page; reading them would show whether any row above changed.
