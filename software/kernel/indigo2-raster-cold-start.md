# Indigo2 IMPACT raster back end from cold: RDRAM sync, current calibration, raster state

What `MgrasSyncPPRDRAMs`, `MgrasInitCCR` and `MgrasInitRSS` write to an Indigo2 IMPACT board, in order, with every
wait. They are three of the calls `MgrasInitRasterBackend` makes after the DAC set-up and before and after the video
timing ([default video bring-up](default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets) lists
the whole chain for the Origin and Octane objects). `MgrasSyncREPPs`, which runs just before the first of them, is
included at the end because the RDRAM sync assumes it has run.

## Sources and grades

- `mgras_init.o` and `mgras_ccv.o` from `usr/cpu/sysgen/IP28boot/mgras.a` of IRIX 6.5.0 (archive SHA-256
  `38b49485dc9faf44...`; `mgras_init.o` `8369b6d4a250d395...`, `mgras_ccv.o` `267749da7176ee06...`). Disassembled with
  the mips64 `objdump`, relocations on. Addresses below are text offsets in these objects: `MgrasSyncPPRDRAMs` is
  `mgras_init.o` `0x2bc8`, `MgrasInitRSS` `0x31d8`, `MgrasSyncREPP` `0x2744`; `MgrasInitCCR` is `mgras_ccv.o` `0x54c`.
- The 6.5.22 IP28 archive (`ce4cd9a23f54e9af...`) holds different builds of the same routines (`mgras_init.o`
  `9ca66340...`, `mgras_ccv.o` `2bc85f73...`). Run through the interpreter below on the same inputs, `MgrasSyncPPRDRAMs`,
  `MgrasSyncREPP` and `MgrasInitRSS` gave store and delay sequences identical to the 6.5.0 ones, and `MgrasInitCCR` the
  same number of stores to each port. The 6.5.30 IP30
  `mgras_init.o` carries every literal quoted here in its literal pool; its routines were not traced.
- The literal-pool loads (`ld rX, n(gp)` against `.lit8`) were resolved from the object's `.lit8` bytes, and the stored
  values of `MgrasInitRSS` (a shadow built by mask arithmetic) were computed by running the code in a small MIPS
  interpreter with every wait answering "ready". The three branchy parts (`MgrasSyncPPRDRAMs` and the two loops of
  `MgrasInitCCR`) were also read by hand against the interpreter's trace. No IRIX source was read for this page.
  Register and field names come from this repository's [HQ3](../../devices/hq3/registers.md),
  [RE4](../../devices/re4/registers.md) and [PP1](../../devices/pp1/PP1.h) pages; what each store means for the chip is
  taken from [PP1 behaviour](../../devices/pp1/behaviour.md), which describes the same sequence from the PROM library.
- **Established** is a store, load, constant or branch at the named address. **Inferred** is a role or reading that
  follows from a name, a neighbouring routine or arithmetic. **Unknown** is not derived. Nothing here was observed on a
  board.

## Ports and notation

Offsets are from the board base `B` of an Indigo2 board. All stores are as wide as stated; none of these routines
reads or writes anything but the ports below.

| Offset | Port | What the routine does with it |
|---|---|---|
| `B+0x070000` | `status` ([HQ3](../../devices/hq3/registers.md)) | read, bit 1 (idle) tested; the Indigo2 client and kernel use the same bit ([host startup](indigo2-host-startup.md#idle-wait-after-glfinish)) |
| `B+0x070004` | `fifo_status` | read; "FIFO empty" below means `(word & 0x7f) == 0` |
| `B+0x070080` | `cfifo_user` | 64-bit packet store; `reg:value` below is the high word `0x00180004 \| reg << 8` and the low word `value` ([framing](indigo2-host-startup.md#command-port-and-packet-framing)); an execute adds `0x00040000` to the high word |
| `B+0x070100` | bus status (`gio_status` in the HQ3 list) | read; "room < N" below means `(word & 0x1f) < N`; "bus idle" means `(word & 0x1f) == 0` |
| `B+0x07c574` | raster register `0x15d` (`device_data`), read | the read that returns the target of the last `device_addr` store |
| `B+0x061c08`, `0x061c88`, `0x061d00`, `0x061d08`, `0x061f00`, `0x061f80` | XMAP and PP1-link window, one display-bus device | byte (`sb`) or word (`sw`) stores as marked; the Origin and Octane offsets are `+0x10000` |
| `B+0x06801c` | display-bus control word of device 7 | word store |

**Established** for every offset, width and test. The Origin and Octane counterparts are **inferred** from the same
routine shape and the same literals; the XMAP names are in
[two-re.md](../../devices/mgras/two-re.md#selecting-a-pixel-processor).

Every wait is a spin on a read with no time limit and no delay. Delays are `us_delay(n)`, microseconds. Two raster
registers carry the device space used for everything RDRAM-related: `device_addr` (`0x15c`) selects a target and
`device_data` (`0x15d`) is written to it, or read back through `B+0x07c574`. Target layout, as
[PP1 behaviour](../../devices/pp1/behaviour.md#where-the-chip-sits-and-how-it-is-reached) has it (**inferred**): bits 31:28
pick the pixel processor (0 first, 1 second, 2 both), `0x08000000` is a pixel processor's RAC control register,
`n << 24` with `n` 0 to 2 is RDRAM `n`'s own register file (`0x03000000` broadcasts to all three), `(4 + n) << 24` is
RDRAM `n`'s memory and `0x07000000` addresses all of it. The engine's own RAC control sits at `0x40000000` and
`0x50000000`.

## Where the routines sit

`MgrasInitRasterBackend` (`mgras_init.o` `0x10f8`) takes the board record's engine count (byte `+0x2c`). If it is zero
or negative it returns -1 and writes nothing. Otherwise it calls, in order: `MgrasInitDac`, `MgrasSyncREPPs`,
`MgrasSyncPPRDRAMs`, `MgrasSetTiming`, `MgrasInitVC3`, `MgrasInitXMAP`, `MgrasInitCCR(B, record, 100)`, `MgrasInitRSS(B,
record)`, `MgrasInitCMAP`, `MgrasBlankScreen(0)`. If either synchronisation routine returns nonzero, the backend returns
that value at once and none of the later calls run (**established**, `0x1140` and `0x1178`). Nothing here depends on the
timing record except that `MgrasInitRSS` reads the screen size halfwords at record `+0x20` and `+0x22`, which
`MgrasSetTiming` stores before it runs.

## 1. `MgrasSyncPPRDRAMs` (`mgras_init.o` 0x2bc8)

Arguments: board base, board record. The only record field read is the engine count `N` (byte `+0x2c`). The only
callee that touches hardware is `us_delay`. **Established** for every row unless a role is given.

| # | Address | Action |
|---|---|---|
| 1 | `0x2bd8` | wait FIFO empty |
| 2 | `0x2c00` | wait `status` bit 1 set |
| 3 | `0x2c58`-`0x2c78` | nine packets: `0x112:4`, then `device_addr:0x28000000`, `device_data:0x244`, then `0x160:0`, `0x161:0x6300`, `0x17b:0`, `0x16f:0`, `0x16d:0`, `0x16e:0x31e` |
| 4 | `0x2c7c` | wait room < 4 |
| 5 | `0x2cbc`-`0x2ccc` | `B+0x061c08` = 1 (byte), `B+0x061c88` = `0x1c` (byte), `B+0x061f00` = `0x653` (word) |
| 6 | `0x2cd0` | wait FIFO empty, then `us_delay(200)`, `us_delay(3)` |
| 7 | `0x2d18`-`0x2d2c` | `device_addr:0x28000000` before each of `device_data:0x344`, `0x244`, `0x80244`; wait FIFO empty; `us_delay(288)` |
| 8 | `0x2d60`-`0x2d6c` | `0x28000000` with `0x244`, then `0x40244`; wait FIFO empty; `us_delay(66)`, `us_delay(3)` |
| 9 | `0x2dac`-`0x2e14` | `0x28000000` with `0x40344`, `0x40244`; `device_addr:0x23000008` with `0x800`; `0x28000000` with `0x344`, `0x244`; `0x23000008` with `0x08183828`; `0x28000000` with `0x344`, `0x244`; `0x23000004` with `0`; `0x28000000` with `0x344`, `0x244` |
| 10 | `0x2e18` | wait FIFO empty |
| 11 | `0x2e5c`-`0x2e78` | 64 times: `device_addr:0x2300000c`, `device_data:0x4000c0c2`, then `us_delay(1000)` (the data store sits in the call's delay slot, so it lands before the delay) |
| 12 | `0x2e80` | wait FIFO empty |
| 13 | `0x2ee4`... | for engine `e` = 0 to `N`-1: the engine loop below |
| 14 | `0x30dc` | the closing sequence below; returns 0 |

Rows 3 and 7 to 11 are a RAC control sequence of the shape [PP1 behaviour](../../devices/pp1/behaviour.md#initialising-the-rdrams)
gives for the PROM library: control word written with a load bit raised and dropped (`0x344` then `0x244`), forced
byte enables (`0x80244`), a pre-initialisation bit (`0x40244`), the two RDRAM delay-register values (`0x800` then
`0x08183828`), device ID 0 to every RDRAM, then the 64-fold mode-register write. The kernel's order and the
library's agree step for step, so the numeric values in rows 3 to 11 are the ones the library names without giving
(**inferred**: the match is by order and by the count of 64 writes with a millisecond between). That answers the
open question in [PP1 behaviour](../../devices/pp1/behaviour.md#still-unknown) for the Indigo2 kernel. The delays total
`200 + 3 + 288 + 66 + 3 + 64 x 1000 = 64,560` microseconds, and all of it comes from `us_delay`.

**Engine loop (row 13).** For `e` = 0 to `N`-1:

1. packet `0x112:e` (select engine `e`).
2. for pixel processor `j` = 0, 1 (`j << 28` is 0 or `0x10000000`):
   1. wait room < 5; `B+0x061c88` = 4 (byte); read `B+0x061d00` and keep bits 2:0 (the PP1 revision, byte 4 of the
      XMAP window; [PP1 behaviour](../../devices/pp1/behaviour.md#revision-differences)). The first value seen is kept;
      any later value that differs ends the routine with **-1** (`0x31b4`).
   2. for RDRAM `k` = 0 to 2, with `t` = `(k << 24) | (j << 28)`:
      - `device_addr:0x08000000 | (j << 28)` with `device_data:0x344`, then the same address with `0x244`;
      - `device_addr:t | 0x24`, then read `B+0x07c574` (a 32-bit word whose bits 31:16 are compared with 5 below;
        the library calls this the manufacturer register);
      - `device_addr:t | 0x00`, then read `B+0x07c574`; bit 0 is kept. The first value seen is kept; any later value
        that differs ends the routine with **-2** (`0x3084`);
      - one more store pair, `device_addr:t | 0x18` with `device_data:` **`0x00001808`** when the bit-0 value is 1 and
        the PP1 revision is nonzero, otherwise **`0x040a1c10`** when bits 31:16 of the manufacturer word equal 5,
        otherwise **`0x04120c08`** (`0x2f84`, `0x30bc`, `0x3030`).

**Closing sequence (row 14).** If the first bit-0 value was 0, or the PP1 revision was 0: packet `0x112:4`,
`device_addr:0x28000000` with `device_data:0x00030244`. Otherwise: `0x112:4`, `0x28000000` with `0x00010244`, wait
room < 4, `B+0x061c08` = 1, `B+0x061c88` = `0x1c`, `B+0x061f00` = `0x422`. Either way it then writes
`device_addr:0x27000000 + 0x800 * i` for `i` = 0 to 7, each followed by a read of `B+0x07c574` whose value is thrown
away (`0x3158`-`0x3178`), and returns 0.

**Grades.** The addresses, values, orders, delays, polls and the two error returns are **established**. That
`0x244`/`0x344`/`0x80244`/`0x40244` are RAC-control values, that `0x18` is the RDRAM RAS-interval register, that `5`
is one vendor's code and that the final eight reads start the RDRAM cores are **inferred** from
[PP1 behaviour](../../devices/pp1/behaviour.md), which takes them from the library's names. What the RDRAM register 0 bit 0 test
distinguishes, and what the extra bits in `0x10244` and `0x30244` do, are **unknown**: the library sequence has no such test and no final control word. The write count for `N` = 1 is 234
stores, 20 reads of the data port and 69 delays; for `N` = 2, 285 stores and 32 reads.

## 2. `MgrasInitCCR` (`mgras_ccv.o` 0x54c)

Arguments: board base, board record, a percentage (the backend passes 100). The routine calibrates the RDRAM
drive-current code of every RDRAM and writes the result to that RDRAM's mode register. It makes no `us_delay` call; it
takes a lock and raises the interrupt level around the work (`splhi`, `mutex_lock`), which does not touch the board.

1. packet `0x161:0x00004300` (`0x5b0`).
2. for engine `e` = 0 to `N`-1 (`N` = byte `+0x2c`): packet `0x112:e` (`0x61c`). Then for pixel processor `j` = 0, 1
   and RDRAM `r` = 0 to 2, with `g` = `j << 28`:
   1. wait bus idle (`(B+0x070100 & 0x1f) == 0`), then wait FIFO empty (`0x6a0`-`0x6e4`);
   2. the calibration target is `mem = ((4 + r) << 24) | g | 2` (a word of RDRAM `r`'s memory) and the mode register
      `mode = (r << 24) | g | 0xc`;
   3. `readData`: `device_addr:mem`, read `B+0x07c574`, keep the word;
   4. `CCInit(51, percent)`; if it returns a negative value, `writeCC(25, 1)` (the fixed code `0x19`);
   5. `writeData`: `device_addr:mem`, `device_data:` the kept word (restores the memory word).
3. after the loops: packet `0x112:4` (`0x734`), unlock and return.

**Helpers**, all of them stores of the form `device_addr` then `device_data`, and reads of the data port:

| Routine (`mgras_ccv.o`) | Address | Stores and reads |
|---|---|---|
| `writeCC(x, m)` | `0x0` | `device_addr:mode`, `device_data:` `(bit5 of y << 15) \| (bit4 << 23) \| (bit3 << 31) \| (bit2 << 14) \| (bit1 << 22) \| (bit0 << 30)` OR `0xc2` when `m` is 1, `0x42` otherwise, where `y = x ^ 0x3f` |
| `readCC` | `0x98` | `device_addr:mode`, read the data port, undo the scatter above |
| `writeData(v)` | `0x128` | `device_addr:mem`, `device_data:v` |
| `readData` | `0x160` | `device_addr:mem`, read the data port |
| `PhaseOne` | `0x1d0` | for code `i` = 0 to 63: `writeCC(i, 2)`, then 10 times `writeData(0xffffffff)` and `readData`, adding the number of set bits in the low byte of each read; stops when the running total reaches 80 and returns `43 *` (the sum over codes of code x rise in the total) `- 1720`, or -1 if code 63 is passed |
| `PhaseTwo(v)` | `0x2ac` | for code `i` = 0 to 63: `writeCC(i, 1)`, `readCC`; stops once `1600 *` the decoded code reaches `v`, remembering the code whose product was nearest; returns the average of that code and the last code tried, or -2 if no code stopped it |
| `CCInit(n, percent)` | `0x470` | `n` times `PhaseTwo(PhaseOne())` into an array, then the median, scaled by `percent / 100`, written with `writeCC(result, 1)`; returns the scaled value, or -1 if the array cannot be allocated |

The fallback `writeCC(25, 1)` stores `0x0040c0c2`. The fixed word the sync routine writes 64 times, `0x4000c0c2`, is
`writeCC(0x1a, 1)`, one code from the fallback. The shape of one calibration is **established**; its
purpose (finding the drive current at which a written all-ones pattern reads back clean) is **inferred** from the
loop structure and from [PP1 behaviour](../../devices/pp1/behaviour.md), which records "current calibration" as a
bring-up step and 25 as the last-ditch value.

The number of stores depends on what the RDRAM answers. The upper bound per RDRAM is 51 trials of at most 64 x
(2 + 10 x 3) = 2,048 stores for `PhaseOne` and 64 x 3 = 192 for `PhaseTwo`, 114,240 in all, plus 5, which times six
RDRAMs per engine is about 685,000 stores an engine. Running the code against a model whose memory reads back clean
from code 20 up gave 206,583 stores for one engine (**inferred** as one possible count, not a measurement).

## 3. `MgrasInitRSS` (`mgras_init.o` 0x31d8)

Arguments: board base, board record. It zeroes a 1,728-byte stack block with `bzero`, which serves as a shadow of the
raster registers indexed by register number times four (`1096($sp)` is register `0x112`), edits it by masks, and sends
109 packets in five groups. Every wait is "FIFO empty" and sits before a group: `0x320c`, `0x3558`, `0x38cc`, `0x3968`,
`0x3ad4`. No delays, no other calls. Values below are from running the code with the record fields it reads: screen
width `W` (halfword `+0x20`) and height `H` (halfword `+0x22`), and byte `+0x2e` (texture memory path 0 population,
[board identity](../../devices/mgras/board-identity.md)). **Established** as the stored words; names follow
[PP1.h](../../devices/pp1/PP1.h) and [RE4](../../devices/re4/registers.md) and are **inferred** where those pages grade
them so.

**Group A** (`0x3280`-`0x3554`, 24 packets), repeated without the first packet as group A' (`0x39a0`-`0x3ad0`):

| Register | Name | Value |
|---|---|---|
| `0x112` | `config` | `4` (A only; engine select "all", bits 12:3 clear) |
| `0x160` | pixel command | `0` |
| `0x162`, `0x163`, `0x164` | colour masks MSB, LSB A, LSB B | `0`, `0xffffffff`, `0xffffffff` |
| `0x165` | blend factor | `0x58840000` |
| `0x166`, `0x167` | stencil mode, stencil mask | `7`, `0x0000ffff` |
| `0x168` | Z mode | `0x0ffffff1` |
| `0x169` | alpha-test mode | `7` |
| `0x16a` | accumulation mode | `0` |
| `0x16f` | tag mode | `0` |
| `0x170`-`0x174` | tag data R, G, B, A, Z | `0x00081a19`, `0x0008807f`, `0x0008807f`, `0xff`, `0` |
| `0x176`-`0x179` | pixel colour R, G, B, A | `0x01a08190`, `0x000807f8`, `0x000807f8`, `0xfff00ff0` |
| `0x17b` | window mode | `0` |
| `0x068`, `0x069` | depth high, low | `0`, `0` |

**Group B** (`0x3620`-`0x38c8`, 23 packets), repeated as group B' (`0x3b08`-`0x3c78`, 24 packets, which opens with `0x112:4`):

| Register | Name | Value |
|---|---|---|
| `0x111` | texture mode first | `0x00040400`, or `0x00040440` when byte `+0x2e` is 4 |
| `0x113`, `0x114`, `0x115` | scissor x, y, window origin | `0xffffffff`, `0xffffffff`, `0` |
| `0x142`-`0x145` | texture-environment and fog colours | all `0` |
| `0x147`, `0x149`, `0x14b`, `0x14d` | screen masks 1 to 4, x | `W - 1` |
| `0x148`, `0x14a`, `0x14c`, `0x14e` | screen masks 1 to 4, y | `H - 1` |
| `0x14f` | window mode | `0` |
| `0x156`, `0x157` | transfer mask low, high | `0xffffffff`, `0xffffffff` |
| `0x159` | transfer mode | `0x00040000` |
| `0x15a`, `0x15b` | line stipple pattern, repeat | `0xffffffff`, `0x000f0000` |
| `0x268` | no name in this repository | `0` |

**Group C** (`0x3900`-`0x3964`, 15 packets), a full-screen block fill between the two copies of A and B:

1. `0x176`-`0x178` = `0x00100000`, `0x179` = `0xfff00ff0`; `0x170` = `0x100`, `0x171`-`0x173` = `0xff`;
2. `0x110` (`fill_mode`) = `0x00100000`; `0x161` (PP1 fill mode) = `0x00004203`;
3. `0x046` (`block_xy_start`) = `0`; `0x047` (`block_xy_end`) = `0x04ff03ff`, a constant, not taken from `W` and `H`;
4. `0x045` (`instr_alias`) execute with value `0x18`, the block primitive;
5. `0x110` = `0x00005000`; `0x161` = `0x0c004203`.

That is a clear of 1280 x 1024 pixels in the front buffer A (PP1 fill mode bits 10:8 = 2 is RGBA 8:8:8:8 and bit 14 the
front buffer A, **inferred** from PP1.h), painting equal red, green and blue words, so a grey level. Which level, and
whether the execute uses the direct-pixel words of step 1 or the tag words, is **unknown**: no packet of this routine
sets a block colour register (`0x05b`-`0x05f`). The routine stores nothing to the draw buffer pointer or size registers
(`0x16d`, `0x16e`); `MgrasSetRSSTiming` does ([timing readback](timing-readback-and-derivation.md#what-the-two-64-bit-stores-of-mgrassetrsstiming-program)).

## 4. `MgrasSyncREPP` (`mgras_init.o` 0x2744), the call before

`MgrasSyncREPPs` (`0x2b24`) calls it for each engine `e` and pixel processor `j` (arguments board, `N`, `e`, `j`) and
stops at the first nonzero return. It never returns nonzero in the code read. **Established** for the stores:

| Step | Stores |
|---|---|
| select | wait room < 6; `B+0x061c08` = `((e << 1) \| j) << 1` |
| XMAP | wait room < 3; `B+0x061c88` = 1, `B+0x061d08` = 8, `B+0x061c88` = 0, `B+0x061d00` = `0x0008073f \| (((N - 1) & 3) << 20)` |
| link | wait room < 3; `B+0x061c88` = 0, `B+0x061f80` = `0x50214`; `B+0x061c88` = `0x1c`, `B+0x061f80` = `0x653` |
| engine RAC | wait FIFO empty; `0x112:4`; `device_addr:0x40000000` (j = 0) or `0x50000000` (j = 1) with `device_data:0x74140` |
| test loop | wait room < 5; `B+0x061c88` = 1, `B+0x061d08` = 0; wait room < 6; `B+0x061c88` = 7, `B+0x06801c` = `0x1010`; wait room < 6; read `B+0x061f80`; `B+0x06801c` = `0x318c`; wait room < 3; `B+0x061c88` = 1, `B+0x061d08` = 8, `B+0x061c88` = 0, `B+0x061d00` as above |
| check | take bits 3:0, bits 11:8 and bits 19:16 of the read; done when the first two are equal and 1, or differ and the third is 1 |
| retry | wait room < 5; `B+0x061c88` = 0; `B+0x061f80` = `0x70214`; `us_delay(5000)`; wait room < 5; `B+0x061c88` = 0; `B+0x061f80` = `0x50214`; back to the test loop |
| finish | wait room < 5; `device_addr:` the engine RAC address with `device_data:0x54140`; `B+0x061c88` = 0, `B+0x061f80` = `0x10214`; wait room < 6; `B+0x061c08` = 1 |

The retry loop has no bound. That `0x061f80` is the PP1 link register and `0x50214` and `0x70214` are its normal and
shifted settings follows [PP1 behaviour](../../devices/pp1/behaviour.md#synchronising-the-raster-engine-and-the-pixel-processor)
and is **inferred**; the signature rule is the one that page describes (**established** here as code).

## Can solid fills draw without them?

Not shown either way. No shipped code draws before these routines have run: the kernel stops the whole bring-up if
either synchronisation fails, and the public OpenBSD driver relies on the PROM having done the same work
([PP1 behaviour](../../devices/pp1/behaviour.md#software-expectations)). So any answer is an expectation:

- `MgrasSyncPPRDRAMs` is the one a fill cannot do without (**inferred**). It is what resets the RDRAM channels, gives
  every RDRAM its delay values, device ID and drive current, and sets the pixel processors' own control words. A fill
  writes pixels into that memory, and no shipped code draws before this has run. `MgrasSyncREPPs` is a precondition
  for the same reason.
- `MgrasInitCCR` is the most skippable (**inferred**). `MgrasSyncPPRDRAMs` already leaves each RDRAM's mode register
  at drive code `0x1a`, and the kernel itself falls back to code `0x19` without further checks when calibration
  fails, so it runs with an uncalibrated code in the failure path. Whether fills are reliable at the uncalibrated code
  is **unknown**.
- `MgrasInitRSS` can be replaced by sending its 109 packets (**established**: they need nothing from the board except
  empty-FIFO waits) and cannot be dropped without knowing the reset value of each register it sets. A block fill reads
  the scissor and screen masks, the fill modes, the colour masks and the Z, stencil and alpha-test modes among them;
  the reset values of all of these are **unknown**.

## Unknown

| Item | What would settle it |
|---|---|
| Reset value of any register these routines write | a read of the board before any software touches it, or the chip description |
| Whether a block fill draws with only `MgrasSyncREPPs` and `MgrasSyncPPRDRAMs` run | a fill on a board after those two calls alone |
| Whether calibration changes the drive code from `0x1a` on a working board, and what it settles on | a read of an RDRAM mode register after `MgrasInitCCR` |
| What bit 0 of RDRAM register 0 selects, what the extra bits in `0x10244` and `0x30244` do, and that vendor code 5 is NEC | the RDRAM and PP1 data sheets, or a read-back on a board |
| What the XMAP-window word `0x653` at `B+0x061f00` and `0x422` mean | the PP1 chip description |
| The grey level of the clear in `MgrasInitRSS`, and which colour words the block execute uses | a board run reading the screen after the routine, or the RE4 and PP1 chip descriptions |
| Time the hardware needs where the code only waits on a status bit | measured on a board; the delays above are the only fixed times |
