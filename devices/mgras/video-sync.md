# MGRAS video and sync hooks

What the IMPACT graphics side offers for swap and sync, external status, video into the framebuffer, and what the shipped
diagnostic checks. It is written for someone modelling the board so that SGI's own diagnostic and the shipped drivers run.
Everything here is a **software expectation** (what shipped code writes, reads, waits for or prints) unless a line says
otherwise; no board was read. Grades are the repository's: established, software expectation, inferred, unknown. The video
board side (VGI1, the TMI and CSC paths, the Digital Video driver) is on [the video option page](../video-option/README.md)
and in chips `devices/octane-digital-video/`, and is referred to, not repeated.

## Sources

| Short name | Object | Where it is held (not committed) | sha256 |
|---|---|---|---|
| kernel objects | `mgras.o`, `mgras_init.o`, `mgras_tex.o`, `mgras_retrace.o` in `usr/cpu/sysgen/IP30boot/mgras.a`, and `rrm.o` beside it | the `6.5-base` tree of the extracted "IRIX 6.4 for Origin, Onyx2 and OCTANE" disc image | archive `6b6c19b5db366331489e36f461a5fbd03211ad96deed89957564f44b990772bc`; `mgras_init.o` `a8be0178ab325dd7...`, `mgras.o` `0381500045ddfe73...`, `mgras_tex.o` `326954dc91f36cef...`, `mgras_retrace.o` `21699d9d22c3cb56...`, `rrm.o` `46c7d2bfd0c46e57...` |
| diagnostic | `usr/stand/ide`, IP30 build of Feb 5, 1997 | same tree | `43237354b4ad84ab9a8328d8b2109b1fccd115c9b00d8f6b5e0f8a10e747659e` (addresses are the low 32 bits of the ELF's virtual addresses; file offset = `0x107000 + address - 0x20917000` for data, `address - 0x20800000` for text) |
| X server | `usr/lib/X11/dyDDX/impactpc.so`, `glx.so` | same tree | `impactpc.so` `1170547ecffb6c5246192c3e0e46dd2d2abaf64cb6f5888e1d0ef920a16985af`, `glx.so` `e66d346c787a5a1d62392fbc21e60050ca8404ed2993e55aa0596f2cecb5d3aa` |
| diagnostic, 6.5.30 | `ide.IP30` (`ide.CPUBOARD-IP30` on the 6.5.30 install media), the program section 6 reads | same install media | `19d7a194cb417330475df9a187379404d413c72433cfc97fc9e238f0fe170d69` |
| video driver | `srv.a` of the 6.5.30 `impactvideo` overlay (`IP30boot/srv.a`) | `owner-media/irix-6.5.30-ovl2/impactvideo_6530m` | `829bae1f9d5c57535068db5196960c641387792439cdfea764f9f2854d6f59fe` |

Kernel object addresses are text offsets within the named object. The paths and hashes above identify the images. The older gr4 pages cite the IP27 and IP28
builds of the same objects; the routines read here agree with them where both were read.

## 1. Swap and sync

### 1.1 What exists

| Feature | Present on IMPACT? | Grade | Basis |
|---|---|---|---|
| Swap at retrace | yes, by software ordering plus the XMAP buffer select | established | gr4 [HQ4 host interface](../../software/kernel/hq4-host-interface.md#buffer-swap-command) and [retrace](../../software/kernel/hq4-host-interface.md#retrace-interrupt) |
| A hardware swap-ready line or swap barrier | no sign of one | inferred | `glxQueryMaxSwapBarriersSGIX` (`glx.so` `0x5feebf78`) compares four characters of a name in the screen record with `kona` (the compare routine is called through the GOT and was not identified, so a string compare is inferred) and reports one barrier on a match, zero otherwise; no MGRAS routine reads or writes a swap-ready status |
| Swap groups | software only, in the X server's double-buffer layer | inferred | `glx.so` advertises `GLX_SGIX_swap_group`; `impactpc.so` imports `dbcNoticeSwapInitiated` and `dbcDelayedSwapBufferDone` from the server core (the call sites were not read); no routine of the driver names a group |
| Video sync counter (`GLX_SGI_video_sync`) | yes, served from the retrace handler | software expectation | `rrm.o` `RRM_WaitVideoSync` and `rrmWaitVideoSync` queue a waiter with a count and a remainder; `rrmValidateVideoSync` wakes it, and `MgrasRetraceHandler` (`mgras_retrace.o` `0xc4`) calls it from both of its validation paths (`0x4ec`, `0x638`) |
| Genlock (slave to an external reference) and sync output | yes, one request | established | below |
| Framelock across boards | only the same request, driven by the X video-channel extension | inferred | below |
| External sync input status (locked or not) | no readable status found | unknown | below |

### 1.2 The genlock request

- **Request number.** `0x6d670014`. The X server names it in an error string, `MGRAS_SET_GENLOCK Failed %d`, in
  `mgrasSetScrnGlock` (`impactpc.so` `0x5e2c3534`). Established: the kernel's request switch compares against it and
  branches to a handler that copies in eight bytes (`mgras.o` `0x6170` to `0x6198`) and calls `MgrasSetGenlock`
  (`mgras.o` `0x6d38`) under the board mutex (id `0x19`).
- **Argument record.** Two words. The first is 1 when the caller's second argument is not -1 and 0 otherwise; the second is
  the screen's "framelock source" and must be 0 or 1, otherwise the X server logs `Illegal framelock_source specified` and
  sends nothing (`impactpc.so` `0x5e2c3570` to `0x5e2c3590`, `0x5e2c35d8`). The source value is held in the video-channel
  private record of the screen and is set through a pair of get and set entries for parameter 0 (`mgrasSetPltParam` and
  `mgrasQryPltParam`, 8-byte records). Which Xvc request reaches them is not read here. Software expectation. Settled by the request table of the X server's video-control extension module, mapping request numbers to these handlers.
- **Kernel meaning.** `MgrasSetGenlock(board, a1, a2)` (`mgras_init.o` `0x6c24`): `a1` nonzero sets bit 5 of the kernel's
  16-bit shadow of VC3 register `0x1e`, zero clears it; `a2` does the same for bit 6. It waits for display-bus room
  (`0x020100` bits 4:0, the `(n + 1) >> 1 < 8` test the other VC3 writers use), writes the shadow to the VC3 register through
  the index-data port at `0x072038` as `0x1e000000 | (shadow << 8)`, then, again after room, writes the board configuration
  word at `0x072408`: `0x64000000` when `a1` is nonzero, `0x60000000` when it is zero. Established as the routine's words.
  So the first word of the record is the sync-output side (VC3 bit 5) and the second is the genlock-slave side (VC3 bit 6).
  What the X server's value 1 for the second word means on the wire (lock to the external input) follows from that and is
  inferred.
- **Names of the two VC3 bits.** [VC3.h](../vc3/VC3.h) calls bit 5 `GENSYNC` and bit 6 `GENLOCK`. The diagnostic prints
  those two names when it reads the bits back (below), which makes the names a software expectation rather than only a header
  reading; what the bits do inside the chip is unknown.

### 1.3 VC3 display control, as the software uses it

All writes are 32-bit stores of `0x1e000000 | (value << 8)` to `0x072038` (index in the top byte, the 16-bit value in bits
23:8; the same port the retrace enable uses, `HQ_VC3_RETRACE_OFFSET`). The kernel keeps the value in a global shadow and
never reads the register back (it reads only index `0x0b`, section 4); the diagnostic reads it back with a byte write of `0x1e` to `0x072008` and a 16-bit read of `0x0720b0`.

| Bit | Value | Who sets it | Notes | Grade |
|---|---|---|---|---|
| 0 | `0x01` | `MgrasEnableRetraceInterrupts` (`mgras_init.o` `0x6a98`, called from attach, `mgras.o` `0x2b6c`, and from a request handler at `0x6704`) | skipped when the kernel variable `SuppressRetraceIntr` is nonzero; [VC3.h](../vc3/VC3.h) calls it the retrace interrupt bit; that it gates a once-per-frame message is inferred in the HQ4 page | software expectation |
| 1 | `0x02` | `MgrasBlackoutTiming(board, flag)` (`0x6b18`) sets it for a nonzero flag and clears it for zero; the diagnostic's start-timing sets it with bits 4:2 | the routine's name says blackout; the diagnostic's start-timing sets the same bit with the other timing bits, so the polarity of the name is **unknown** | software expectation (writer), unknown (polarity) |
| 4:1 | `0x1e` | diagnostic start-timing (`ide` `0x20846050`) writes the whole nibble; stop-timing (`0x208460e0`) clears it with the mask `0xffe1` | with `0x1d000000` (cursor control 0) written last in both | software expectation |
| 5 | `0x20` | `MgrasSetGenlock` (`a1`); diagnostic genlock helper `0x208cbe40` (its second argument) | read back and printed `VC3 GENSYNC is set` | software expectation |
| 6 | `0x40` | `MgrasSetGenlock` (`a2`); diagnostic helper (its third argument) | read back and printed `VC3 GENLOCK is set` | software expectation |
| all | `0x00` | `MgrasEnableVideoTiming(board, 0)` (`0x6b94`) writes zero; a nonzero flag writes the shadow | called from `MgrasSetTiming` and `MgrasSetRSSTiming` (`mgras_init.o` `0x1630`, `0x1de8`, `0x1f28`) | software expectation |

VC3 index `0x1f` takes `0x0100`-form writes too: the diagnostic's PLL setup ends with `0x1f000100` and prints `VC3 Config
register is set to 1`, bit 0 being the unreset bit of [VC3.h](../vc3/VC3.h) (`ide` `0x208621ac`). Index `0x0b` is the vertical line
counter (section 4).

### 1.4 The board configuration word at `0x072408`

The word read for the product ID (see [board identity](board-identity.md)) also takes writes; the diagnostic's own command
`mg_cfg_wr -v[value]` stores `value << 24` there (`ide` `0x2084af4c`), and its string table calls the routine
`mgras_brdcfg_write`. Writers seen:

| Writer | Values (top byte shown) | Role | Grade |
|---|---|---|---|
| kernel timing set-up | `0xc8`, then `0xe8` or `0xe9` | display-clock set-up, see [display timing](../../software/kernel/display-timing.md) | established as words |
| kernel `MgrasSetGenlock` | `0x64` or `0x60` | after the VC3 bit write | established as words |
| diagnostic genlock helper (`ide` `0x208cbf30` to `0x208cbf44`) | `0x20` when its genlock argument is nonzero, `0x24` when zero | after the VC3 bit write | established as words |
| diagnostic pixel-clock programming (`ide` `0x20864270` and neighbours) | `0x62` then `0x60`, each followed by a short delay call (argument 50) | strobes bit 25 around serial writes to the pixel-clock doubler | inferred |

The word is board control register 1 in IRIX source, and its bit names are **established** from the constants the diagnostic
and the PROM library use, the numbers from where those constants are combined:

| Bit (top byte) | Name in source | Evidence | Grade |
|---|---|---|---|
| 0 | pixel-clock oscillator select | the NTSC/PAL token path writes it with bit 3 (value `0x09`) | established name, role of the two oscillators unknown |
| 1 | force DCB status | every GE11 diagnostic read writes the running value with this bit ORed in, then the running value alone (`0x62`, `0x60`); the same pair of values is the strobe in the pixel-clock programming row above, so one bit serves both | established |
| 2 | select generated sync | the library's genlock routine ORs it in when genlock source is off, with bit 5; the diagnostic's `0x24` is that pair | inferred from the value match (the constant's number is not in the tree) |
| 3 | digital sync output | the constant is the bit position 3, and the diagnostic prints `DGTL_SYNC_OUT pulled up` for it | established |
| 5 | VC3 reset | the constant is the bit position 5; timing set-up writes the running value with this bit XORed out to hold the VC3 in reset | established |
| 6 (and 7) | RE/PP reset, and the running default | `0x40` alone is the first write of reset (RE and PP released) and the running default is `0x60`; the constants for these are not numbered in the tree | inferred |

The IRIX PROM library's genlock routine (the one the diagnostic's helper calls, enable first, then source) sets or clears the VC3
gensync bit from its first argument and the VC3 genlock bit from its second, then writes the board word from the **second**
(source) argument: `0x20` (VC3 reset alone) when the source is on, `0x24` (VC3 reset and generated-sync select) when off. That
matches the diagnostic's two values exactly, so the diagnostic writes what the 6.5.7 library writes. The shipped kernel's
`0x64`/`0x60` differ in two ways: they keep the running default bit 6, and they key on the sync-output argument with the
opposite sense. The library source cannot say which build the board was designed against; see the open question on bit 2 below.

**Comparing the writers' values bit by bit** (top byte; every other byte of the word is zero in all writes seen):

| Value | Bits set | Who, when |
|---|---|---|
| `0x40` | 6 | kernel, start of timing set-up (`mgras_init.o` `0x1540`) and in `MgrasInitHQ` (`0x111c`) |
| `0xc8`, `0xe8`, `0xe9` | 7 6 3 / 7 6 5 3 / 7 6 5 3 0 | timing writes of the 6.5.22 and 6.5.30 builds, IP27 and IP30 alike (see [display timing](../../software/kernel/display-timing.md)); not in the older IP30 archive read here |
| `0x09` | 3 0 | diagnostic, NTSC/PAL token path (`ide` `0x20844f58`); bit 3 matches the `DGTL_SYNC_OUT pulled up` message |
| `0x60`, `0x62` | 6 5 / 6 5 1 | both: running value; the `0x62` pulses clock the pixel-clock doubler's serial program (`ide` `0x20864284`, kernel `0x71b4`) |
| `0x64` | 6 5 2 | kernel genlock, sync output on |
| `0x20`, `0x24` | 5 / 5 2 | diagnostic genlock, genlock input on / off |

Bit 29 (`0x20`) is set in every running value (`0x60`, `0x62`, `0x64`, `0x20`, `0x24`) and clear in the set-up values `0x40` and `0x09`. Bit 25 (`0x02`) is a strobe. Bit 26 (`0x04`) is the only bit the genlock writes vary. The two writers differ in two ways
the code does not explain: the kernel keeps bit 30 (`0x40`, set in the running value) and the diagnostic clears it, and
the kernel drives bit 26 from its **sync-output** argument (set when on) while the diagnostic drives it from its **genlock** argument
(set when off). The first difference is not a different board revision in any evidence read here (both routines come from
the same IP30 build family and neither tests a revision); the diagnostic is dated February 1997, the kernel archive 1998,
so a change of the field's meaning between board generations is possible but unsupported. Neither write is masked (each
stores the whole word). Verdict: **unknown**, graded so: **Unknown: whether bit 2 follows genlock-source or sync-output polarity on the board, would be settled by
watching the sync output pin while the kernel and the diagnostic each toggle genlock on an IMPACT board**.

### 1.5 Interrupts and the X and kernel paths

- The retrace interrupt, the swap-finish source and the swap command are in the HQ4 page and are not repeated: retrace is one
  of the four crosstalk interrupts the attach path connects, enabled by VC3 bit 0; swap goes through the CFIFO token `0x37`
  and the bit 10 source of the HQ4 interrupt block.
- The X server's swap path is `mgrasInitiateBufferSwap` (`impactpc.so` `0x5e2a4f84`) and `mgrasValidateSwapbuf`
  (`0x5e2a69c0`), with `RRM_MGR_SWAPBUF` as the kernel request. Swap groups and the delayed-swap logic live in the server core
  (the `dbc` entries above), so a group of windows on one board swaps through the same retrace-ordered path as a single window.
- No interrupt source is documented for external sync loss or acquisition, and none of the four connected handlers reads a
  sync status. Unknown whether the board has one.

### 1.6 What swap-group software and the diagnostic expect

- Swap-group software: nothing hardware-specific. Joining a group is a server-side list; the kernel sees ordinary swap requests.
  `glxQueryMaxSwapBarriersSGIX` returning zero on this board means clients are told there are no barriers.
- The diagnostic: no swap command and no interrupt. Its only frame-synchronous behaviour is the line-counter spins in
  section 4, which stand in for a retrace wait.

## 2. External status

What the engine exposes about video, sync and option boards, and who reads it. The kernel reads all of it once, at attach
(`MgrasGatherInfo`, `mgras_init.o` `0xadc`), except the option-board registers, which the option code reads at its own
probe. There is no polled or interrupt-driven external status line: nothing the kernel or the diagnostic reads changes with
the state of an external sync input, a video cable or a signal lock (software expectation from the full set of reads below;
a line the board has but the software never reads would not appear here).

| Address (board base +) | Access | Bits | What it reports | Read by | Grade |
|---|---|---|---|---|---|
| `0x071308` | byte | 7:4 | monitor ID: sense lines on the monitor connector; 0 means none identified; picks the default timing | kernel (`mgras_init.o` `0xdbc`, stored in the board record at +0x29); diagnostic `ide` `0x2082a81c` | software expectation |
| `0x071308` | byte | 2:0 | CMAP revision (the diagnostic checks it against `0x071708`) | diagnostic only | software expectation |
| `0x071708` | byte | 2:0 | CMAP revision | kernel (+0x3d), diagnostic `0x2082a828` | software expectation |
| `0x071708` | byte | 6:4 | RA board revision | kernel (+0x32), diagnostic `0x20849fdc` (printed as `RA Board version` when nonzero) | software expectation |
| `0x071708` | byte | 7 | clear when an option board is attached: the kernel stores `bit 7 == 0` at +0x35 of the board record | kernel `mgras_init.o` `0xde4` to `0xdfc` | software expectation |
| `0x071708` | byte | 6 | the diagnostic prints `MGRAS video board not installed` when it is set and `MGRAS video board found.` when clear | diagnostic `0x2084a024` to `0x2084a05c` | software expectation; conflicts with the row above, see open question 2 in the questions ledger's video and sync section |
| `0x072488` | word | top byte | GE count, product ID, MGRAS revision ([board identity](board-identity.md)); bit 7 is read by neither | kernel, diagnostic `0x2084a0cc` | software expectation |
| `0x072408` | word | top byte | RE count, TRAM fields, RB revision (reads); the same address takes the board configuration writes of section 1.4 | kernel, diagnostic | software expectation |
| `0x070008` | byte | high nibble | after a `0xff` write to `0x072c08`, the option board's ID nibble, accepted when it is 4 (single-read builds) | option probe, see [questions](../../questions/README.md#1-multi-channel-option-register-map) | established as the routine's words |
| `0x072c08` | byte | all | option board data port; the probe in this archive's IP30 build (`mgras_mco.o` `0x0`, an older shape than the 6.5.22 and 6.5.30 IP30 builds, which use the single read above) writes `0xff`, reads, writes 0, reads, requires equal reads and accepts 1 or a high nibble of `0xa`, returning the low nibble | `mgras_mco_probe` | established as the routine's words |
| `0x070008` | byte | all | the Digital Video driver's presence byte: `0x11` is a video board, `0xff` none (chips section 8.3); the option probe reads the same byte | srv probe, not the graphics driver | established for the reader, inferred for the byte |
| VC3 index `0x0b`, 16 bit | read via `0x072008` and `0x0720b0` | all | vertical line counter, read by the Digital Video driver and the diagnostic | srv `_srvWaitForVertLineCnt`; `mgras_tex.o` `MgrasGetVertLineCnt` (`0x810`); diagnostic spins (section 4) | software expectation |
| `0x020100` | word | 4:0 | display-bus room (not a status of the outside world; every VC3 and XMAP write waits for it) | kernel, diagnostic | established as the kernel's wait |

### 2.1 The option bit and what it selects

At attach the kernel's board record has three related bytes: +0x35, the option-attached flag from bit 7 above; +0x49, a flat-panel
type; +0x40, the multi-channel option's presence. The sequence (`mgras_init.o` `0xe44` to `0xeb4`), established as the routine's
words:

1. If the option flag is **set** (bit 7 clear): +0x49 becomes `0xff` and `mgras_mco_probe` (which first sets the device's display-bus control word) runs; its result goes to +0x40.
2. If it is **clear**: `mgras_fp_probe` runs first. It probes an I2C bus on the same device window as the option (below). A panel
   ID of 3 sets +0x49 to `0x82`, and 4 sets it to `0x83`. Any other ID sets it to 0. When the bus probe itself fails the routine returns before touching +0x49. A found or
   changed panel is also recorded in the hardware inventory (class `0x11`), which `hinv` shows.
   - Panel found (+0x49 not 0 or `0xff`): the option flag is cleared, the monitor ID at +0x29 is **replaced** by the panel type
     (`0x82` or `0x83`), and +0x40 is cleared. `0x82` is the monitor type that [display timing](../../software/kernel/display-timing.md)
     lists as using the 1024 by 768 timing.
   - No panel: `mgras_mco_probe` runs anyway.
3. If the option probe finds a board (+0x40 nonzero): the option flag is cleared and +0x36 is set to 1.

**Reconciling bit 7 (kernel) with bit 6 (diagnostic).** The kernel's RA revision is bits 6:4 and the diagnostic prints the same three
bits as `RA Board version` when they are nonzero, then separately tests bit 6 for its video-board message. Both cannot be right
if bit 6 is also the top bit of a revision field that takes values of 4 or more. The consistent reading is that bit 6 and bit 7 are
two separate absent lines, bit 6 for the video board the diagnostic names and bit 7 for the option connector the kernel probes
(multi-channel option or flat panel), and that the RA revision field is really bits 5:4 on the boards seen (so bit 6 never
carries a revision). That reading explains why the diagnostic's own messages never conflict, and why a kernel with no video board
still probes the option. It is **inferred** from the code only; the other reading (one line, one of the two routines wrong for
some board revision) cannot be excluded, and no board value is held.

IRIX source for the standalone diagnostic confirms the bit-6 half: it reads the second colour map's revision register (`cmap1.rev`, the byte at `0x071708`), stores bit 6 as the hardware-inventory field `VidBdPresent` and prints "video board not installed" when it is set; it also prints bits 6:4 as the RA board version, so the diagnostic itself reuses bit 6. No source states the kernel's bit-7 reading; that is the shipped object only. The byte is a read-only status register (no software writes it), so there is no initialiser value to read: its idle value is whatever the board straps give. Unknown: whether a base board without the video board reads bit 6 or bit 7 set, would be settled by reading `0x071708` on an IMPACT board with and without the video board.

So the byte at `0x071708` bit 7 is a hint the kernel confirms by probing; a model that always reports "no option" with an
unanswered probe (reads back unequal) gets a plain single-monitor board.

Two request handlers test +0x35: one returns error 19 (`ENODEV`) when it is set (`mgras.o` `0x5e68`), another calls
`mgras_fp_reinit` when it is clear (`0x620c`). Their request numbers were not read; the flat-panel and option requests are
unexamined here. Settled by the same request table as above.

### 2.2 The flat-panel I2C bus

Software expectation, `mgras_corona_i2c.o` of the same archive. It shares the option's device window:

- Set-up: `0x2128` to the display-bus control word at `+0x061058`, then the probe writes `0` to `+0x072c08` and `0x40` to
  `+0x072c88`, writes `0x55` to `+0x072c08` and `0x40` to `+0x072c88`, reads `+0x072c88` and requires `+0x072c08` to read back
  `0x55`, then repeats with `0xaa`; each access is followed by a 1 microsecond delay. So `+0x072c08` echoes what is written
  while the bus is idle (the probe's own test), and `+0x072c88` is a control byte written `0x40` after each data write.
- Panel ID: an I2C read from address `0x70` (a read of device `0x70 | 1` through `mgras_i2cStart`, `Receive`, `Stop`); the ID is
  bits 7:5 of the byte (`mgras_i2cPanelID`, `0x620`).
- Other entries (panel on and off, backlight up and down, audio volume, bass, treble and switch) use the same bus. They are not
  external status and are not read here; their routines would be read from the same kernel object.

A model with no panel must make the probe fail: leave `+0x072c08` unreadable as `0x55`, so `mgras_i2cProbe` returns 0.

### 2.3 The monitor's I2C controller

The Octane and Origin kernels drive a second I2C controller, in display-bus device 15's window: data byte at `+0x073c08`,
control byte at `+0x073c88`, with its own control word (`0x14a58` at `+0x061078`). They probe both buses, and the two are
separate windows: the flat-panel bus above is device 11 (`+0x072c08`, `+0x072c88`), the monitor bus device 15. Established
from `mgras_i2c.o` and `mgras_corona_i2c.o` of the 6.5.30 IP27 and IP30 `mgras.a`.

- Probe (`mgras_i2cDcbProbe`, `mgras_i2c.o` `0x264`): write `0` to the data byte and wait 500 microseconds; then write
  `0x40` to control, `0x55` to data and `0x40` to control, and require data to read back `0x55`; then `0xaa`, `0x40` and
  require `0xaa`. One microsecond follows each access. The control byte is never read by the probe. Established (IP30).
- The result is kept in the board record at `+0x38`: 2 present, 1 absent. `mgras_i2cProbe` (`0x6d0`) runs the probe only
  when that halfword is 0 and gives up at once when it is 1. Established (IP30).
- Its user is the monitor identity read: raster back-end set-up calls `mgras_i2cProbe` and then `mgras_validate_ddc_data`
  ([call order](../../software/kernel/hq4-host-interface.md)). So this is the DDC bus to the monitor, inferred from that
  routine's name. The controller is probably a PCD8584 like the flat-panel one, inferred from the same data and control
  pairing.

A model that keeps each window's bytes as written passes the probe and reports a controller. The Indigo2 kernel archive held
here has no `mgras_i2c.o`.

### 2.4 What is not exposed

- **External sync lock:** no register, bit or interrupt source reads it. Unknown whether the board has one.
- **Genlock input present, house sync, composite sync status:** none read. The Digital Video driver reads VC3's line counter
  to align to the video field instead (section 3).
- **Video cable or capture-board presence beyond the option byte:** the Digital Video driver's own presence check is on its board
  (see chips section 11), not on MGRAS.
- **Monitor-detect timing:** the monitor ID is a static sense value; whether it changes on hot-plug is unknown.

## 3. Video into the framebuffer, from the graphics side

The video board, its VGI1 channels, the TMI, CSC and GAL registers and the Digital Video driver's own paths are in chips
`devices/octane-digital-video/` (sections 2.3, 8.3, 10, 13, 14 and 16). This section records only the boundary on the graphics
side: what the graphics kernel, the X server and the GL library do, and the HQ4 and TE1 registers that carry the pixels. It
adds nothing about the video board's registers.

### 3.1 There is no direct video-to-framebuffer path

No graphics-kernel routine writes the pixel processors' framebuffer from the video side. Video reaches the framebuffer in
two steps, both through texture memory, or through a separate DMA that does not carry pixels:

1. **Video to texture** (the capture path). The video board's TMI chip writes frames into the texture RAM through the TE1's
   loader. The graphics kernel exposes it as ioctl `0x6d670016`.
2. **Texture to framebuffer.** An ordinary GL copy-texture or textured draw (`mgrTM_DoCopyTex` in libGLcore.so, `0xdabb960`)
   moves it onward; nothing in this path is video-specific.
3. **The HQ4 video DMA** (`+0x081000` block, below) is used by the video driver for the CSC tables and for `putframe`
   output, not for capture into the framebuffer. Its pixels never touch the raster engines.

### 3.2 The video-texture request (`0x6d670016`)

- **Kernel entry.** `MgrasVidTextureXfer` (`mgras_tex.o` `0x658`). It copies in a 0x28-byte record, calls the video driver's
  `srvVidTextureXfer`, and copies the record back. Established.
  - If the word at +4 is zero, it calls the driver at once with a zero second argument (a query: the driver reports the board's
    current state, below). Established.
  - If it is nonzero, it validates the window's fault state (`RRM_CheckValidFault`), takes a per-board semaphore at +0x7a8 of
    the device structure (priority `0x51a`) and calls the driver with a small record (device, board, and the user record's
    last word at +0x24). If taking the semaphore is interrupted it retries in one-tick timeouts, and it fails with -1 when a
    flag in the board's block (+0x44 of the block at +0xc8) is set. The semaphore is released by `MgrasVidTextureXferDone`
    (`0x890`), which the driver calls when the transfer finishes. Established as the routine's words; the flag's meaning is
    unknown.
- **What the driver checks** (`srv_tmi.o` `srvVidTextureXfer`, `0x192c`): the record's words +8, +0xc, +0x10 and +0x14 must equal
  the driver's current TMI geometry (start and size words from its channel, a bit from its register `0xfe`, and the GL type for
  its pixel format); +0x18 must be zero. On a mismatch it writes a status into +0x20: 2 board or TMI not ready, 3 start or
  size mismatch, 4 the register-`0xfe` word, 5 format, 6 a nonzero +0x18; success is 7, or 0 when the query finds no transfer
  running. The routine returns -1 for any other status, which the kernel turns into error 22 (`EINVAL`). +0x1c reports a
  board field (`0x23f8`). Software expectation for the structure; the meaning of each geometry word is inferred.
- **Start and finish hooks.** The driver starts the capture by calling `MgrasVidTextureXferStart` (`mgras_tex.o` `0x838`), after
  setting bit 0 of the HQ4 word at `+0x081018` by read-modify-write (`srv_tmi.o` `0xd6c` to `0xd74`). The start writes either
  the raster command-FIFO word `0x9300` to `+0x120400`, when the record's last word (+0x24) is nonzero, or the TE1 loader
  register `0x1a6` (`texture_loader_video_capture_start`) with 1 through `__glMgrasSet`, when it is zero. So the last word
  chooses between starting the capture in order with queued rendering (command FIFO, token `0x93`, not in gr4's token list) and
  starting it at once. Established for the two writes; the choice rule is inferred.
- **Line alignment.** The driver aligns a transfer to a scanline of the graphics display: `_srvWaitForVertLineCnt` (`srv_tmi.o`
  `0x290`) reads VC3's line counter (`MgrasGetVertLineCnt`, below) until it is outside the window of 5 lines either side of a reference
  line of 27 or 34 (`_srvCheckVertLineCnt`, `0x260`: 27 when a flag byte in its board record at +0x104 is nonzero, 34 when zero),
  retrying every 10 microseconds for at most `gal15itimeout` times 20 milliseconds, then logging a timeout and returning 0.
  The effect is that a transfer is not started while the graphics scan is within five lines of that line. Software
  expectation. A counter that sits inside the window forever makes this wait expire.

### 3.3 The line counter

`MgrasGetVertLineCnt` (`mgras_tex.o` `0x810`): a byte write of `0x0b` to `+0x072008`, then a 16-bit read of `+0x0720b0`; it
returns the value shifted so that the line number is in the low bits (`dsra32` by 16 of the 16-bit load). So VC3 index `0x0b`
must read as a counter that advances with display timing. Its range is not stated by any code seen: the driver compares with
27 or 34 and the diagnostic with 0 and 200 (section 4), so the counter runs at least from 0 to 200. Established for the
access; the counter's exact line origin and wrap are unknown (see [display timing](../../software/kernel/display-timing.md)).

### 3.4 The HQ4 video DMA block

Registers (all 32-bit stores except the descriptor), written by the Digital Video driver in `srv_hq4_vdma`
(`srv_hq4_dma.o` `0x168`) in this order, after the page list is built by `srv_hq4_setup_vdma`; constants are in
[registers.toml](registers.toml) (`HQ_VIDEO_DMA_*`):

1. `+0x011028` takes `0x02000000` (interrupt pending clear).
2. `+0x060018` takes a word built from three caller fields.
3. `+0x081018` takes a mode word; the driver forces the low nibble to `0xc`.
4. `+0x081000` takes a 64-bit descriptor: flag bits 25, 24, 23 and 19 and the low 48 bits of the buffer's physical address.
5. `+0x081010` takes the control word with bits 0 and 4 set, which starts the transfer.
6. `_srv_hq4_wait_dma` polls the 32-bit word at `+0x020000` for bit 12 clear, up to 200 times, 500 microseconds apart on
   board revision 1 (with a write of `0x55` to `+0x070808` every other pass at that interval), or a short nanosecond delay
   otherwise. On timeout it stores `2` to `+0x081010` and logs.

Callers: `srv_clut.o` (the CSC table load, via `_srv_csc_hq4_tdma`) and `srv_cc1_putframe.o` (two sites). The graphics kernel
objects write none of these registers. Grades: the order and values are software expectations; the roles of the
words are inferred (see the HQ3 README).

### 3.5 Who uses it

- Kernel: the Digital Video driver (`srv`), through four graphics-driver entries it imports: `MgrasWriteBfifo` (its DCB writes,
  41 call sites), `MgrasGetVertLineCnt`, `MgrasVidTextureXferStart` and `MgrasVidTextureXferDone`.
- GL: `mgrTM_VidTexWait` (libGLcore.so `0xdab49cc`) sends `0x6d670016` only when the cached video-texture bytes change;
  `mgrTM_DoCopyTex` sends it on its copy path; `__glMgrIsCurrentGLXReadVideo` (`0xda9387c`) says whether the current read
  drawable is a video source. libGL.so creates `GLX_SGIX_video_source` objects (`glXCreateGLXVideoSourceSGIX`) through libvl
  (`vlGetControl`), and `glx.so` advertises `GLX_SGIX_video_source`, `GLX_SGIX_video_resize` and `GLX_SGI_video_sync`.
- VL: the `impact` VL device and its nodes are created by the video overlay's `mgv.so` (chips section 10.8), not by anything
  in the graphics driver.
- Applications named in the shipped overlay documentation (Smoke, Flame) reach it through VL; their specifics are chips'.

## 4. What the diagnostic tests

The diagnostic is `usr/stand/ide` (IP30, Feb 5, 1997). Its field script defines the suites; the video, timing and sync
behaviour is in the **back end** suite (`bkend`) and the VC3, DAC and CMAP suites it calls. Every statement is a software
expectation; the diagnostic has no genlock, swap or interrupt test, and no test prints a pass for those features.

### 4.1 The sequence

`bkend` (script text in the program's read-only data) runs, stopping at the first nonzero status:

1. `mg_setboard`, then `mg_hqfifoinit`.
2. `dactest`: DAC reset and mode, address and palette tests, each separated by `mg_dacreset`.
3. `vc3test`: `mg_vc3reset`, `mg_vc3internalreg`, `mg_vc3addrsbus`, `mg_vc3databus`, `mg_vc3addrsuniq`, `mg_vc3patrn`: register
   and SRAM walking tests; no timing is running.
4. `cmaptest`: `mg_vc3init -t 0x107` (timing token `0x107`, 1280 by 1024 at 60 Hz, see [VC3.h](../vc3/VC3.h)) first, then the CMAP
   revision, data bus, pattern and address tests for CMAP 0 and 1.
5. `mg_reset`, then `mg_dcbdma_tests` (enable the DCB DMA path, repeat `dactest` and `vc3test`, disable it).
6. `mg_xmapdcbreg 0` and `1`, and `2` and `3` when `mg_setnumre4s -q` reports two raster engines.
7. **The video-timing walk:** `mg_starttiming`, `mg_crcwalk`; `mg_vc3init -t 0x139` (1280 by 1024 at 76 Hz), `mg_crcwalk`,
   `mg_reset`; `mg_stoptiming`, `mg_vc3init -t 0x159` (1600 by 1200 at 60 Hz), `mg_starttiming`, `mg_crcwalk`.
8. `mg_xmapinit`, four delays, then `mg_vc3cursorposition`.

### 4.2 What each step needs of the video side

| Step | Behaviour the model must provide | Hangs or fails if absent |
|---|---|---|
| `mg_vc3init -t TOKEN` | the DAC PLL programming (R 2, V 4 and control `0x91` to the DAC registers `0xc`, `0xf`, `0x9`, the 1280 by 1024 at 60 Hz values, then the token's own values), settle delays (arguments `0x1e` and `0xc350` to the delay routine at `0x208d6984`), then VC3 index `0x1f` written with `0x0100` (`ide` `0x208621ac`) and the timing tables loaded; prints `Video Timing Starting`, `Started Video Timing`; an unknown token prints `Unknown Timing Token Selected` and fails | a PLL that does not accept the writes is not detected; an unknown token is |
| `mg_starttiming` (`0x20846050`) | accepts VC3 index `0x1e` data `0x1e` and index `0x1d` data 0 as plain writes | none |
| `mg_stoptiming` (`0x208460e0`) | reads index `0x1e` back (byte index write to `0x072008`, 16-bit read at `0x0720b0`), clears bits 4:1, writes it back, then writes index `0x1d` zero | a read-back that does not return the written value changes what is written back |
| `mg_crcwalk` (`0x20852600`) | six repetitions, each of: a frame-boundary XMAP and buffer-select update (`0x2084daec`), clearing its own host-memory result words (`0x2084d930`), a frame-synchronous wait that also brackets a DAC command write (`0x2084d158`), a read of DAC registers `0x10`, `0x11`, `0x12` as 16-bit values (`0x2084cf74`, printed as `i = R G B`) and a comparison (`0x2082b5c0`) | the frame wait never ends |
| `mg_vc3cursorposition` (`0x20843a14`) | after writing cursor X (index 2) and Y (index 3), the line counter passes 200 and returns to 0 twice, then index `0x0e` (current cursor X) reads back the X that was written | the line wait never ends; a mismatch prints the written and read values |

The frame waits are the dominant hazard. They are unbounded loops that select VC3 index `0x0b` through `+0x072008` and read the
16-bit line count at `+0x0720b0` on every pass:

- `0x2084d174`: waits until the count reads 0, writes DAC register 8 (command register 4 in the ADV7162 numbering of the
  option pages) with `0xa0` and then `0xe0` through the DAC address halfword at `+0x071810` and data byte at `+0x071910`, waits
  until the count is at least 200, waits for 0 again, writes `0xc0` to the same register, then sets the address to `0x10`, `0x11`
  and `0x12` and reads each with a 16-bit load at `+0x071910`. Software expectation.
- `0x2084daec`: waits for 0, writes the XMAP words at `+0x071f00`, `+0x071c88` (index 0) and `+0x071d80` (the buffer-select
  word, three bytes packed), waits for 0 again between writes. Software expectation. This is the diagnostic's version of the
  retrace-ordered buffer flip the kernel does at its retrace interrupt.
- `mg_vc3cursorposition`: waits for at least 200, then 0, twice.

So the model's line counter must start from a value that reaches 0 within a frame, pass 200 within a frame, and wrap, for
every timing token above; a counter held at a constant, or one that never reads 0, hangs the suite.

### 4.3 The signature check

**Datasheet.** The ADV7160/ADV7162 data sheet (Analog Devices, Rev. 0, 1995; Library manifest path
`graphics/analog-devices/adv7160_7162.pdf`, sha256 `c8fa1a6dfc222d72655b9a33298198eae8675add875e96690e719b0dec713c24`, held in the
Origami Library cache as `library/cache/graphics/analog-devices/adv7160_7162.pdf`) has a signature analyzer in the pixel datapath, just before the DAC
decoders (page 40, Appendix 5, and the Command Register 4 description on page 29). Established from the data sheet:

- **Width and inputs.** 33 cells S0 to S32. The 30-bit pixel (10 bits each of blue, green and red) is the parallel input:
  cell S1 to S10 take B0 to B9, S11 to S20 take G0 to G9, S21 to S30 take R0 to R9, S31 and S32 take 0, and S0 takes cell S19.
  It sees the pixel after the palette and gamma stages (it is "just before the DAC decoders"), so it sees the 10-bit
  values, not the framebuffer bytes.
- **Structure.** Each cell is the exclusive-or of its input with the NAND of the feedback enable and the previous cell (cell 0's
  previous cell is S32): a rotating chain with the single extra tap S19 into S0, so the feedback polynomial has taps at stages 33
  and 20. The figure labels the enable `CR42` where the text says CR47; the text is used here. The figure does not show whether the gate after the NAND is an
  exclusive-or or its complement; IRIX source settles it (**established**): the diagnostic's own software model of the analyzer
  writes the rule as new signature = old signature exclusive-or present word, and notes that the hardware's NOT-then-XNOR form is the
  same thing. The model rotates the old signature by one place (old bits 31:0 become bits 32:1, old bit 32 becomes bit 0), takes
  the extra tap from signature bit 19, packs red into bits 30:21, green into 20:11 and blue into 10:1, and holds bits 32 and 31 of
  the present word at zero. Its reset clears all 33 bits to zero, and the model is clocked once per pixel over a 1280 by 1024
  frame (1,310,720 clocks). That agrees with the data sheet's cell wiring above.
- **Clocking.** It accumulates only during active display, while BLANK is high.
- **Control, Command Register 4 (DAC register 8).** CR45 (`0x20`) enables the signature clock; CR46 (`0x40`) taken low and then high
  resets the analyzer; CR47 (`0x80`) high enables the feedback, low latches the pixel straight in. The data sheet's procedure: set
  CR45 and CR47 during vertical retrace and toggle CR46; the signature is acquired over the next active screen; clear CR45 in the
  following retrace (allow at least 20 clocks for the pipeline) and read it.
- **Readout.** Registers `0x10` (red: S30 to S21), `0x11` (green: S20 to S11), `0x12` (blue: S10 to S1) and `0x13` (S32, S31 and
  S0 in bits 2:0), each read-only and 10 bits wide, read through the same address and data ports as the palette.

**The diagnostic follows that procedure exactly** (software expectation, `ide` `0x2084d158`): wait for line count 0 (retrace); write
register 8 with `0xa0` (CR47 and CR45 high, CR46 low) and then `0xe0` (CR46 high: reset released, accumulating); wait for the line
count to pass 200 and return to 0 (one full frame); write `0xc0` (CR45 low, clock off); set the address to `0x10`, `0x11` and
`0x12` and read each as a 16-bit value (in 8-bit-bus mode the top two bits come from bits 15:14 of the 16-bit read). It never
reads `0x13`. The three 10-bit values are stored into one host word as `(S30..S21) << 1 | (S20..S11) << 11 | (S10..S1) << 21`
(`0x2084d3b4` to `0x2084d478`), and `0x2084cf74` compares that word field by field against an expected word and returns the
number of fields that differ.

**What it compares against.** Not frame against frame, and not the stored table sums (IRIX source, **established**):

- The raster tests' `-d` option take their expected values from a table of 42 fixed red, green and blue triples (10 bits each),
  indexed by the test: the diagnostic fills the table with constants at start-up. The constants were captured from real boards: the
  diagnostic has a build mode that stores the signature read from the hardware into the table in place of comparing, and a
  routine that prints the table as source lines for pasting back. At run time a test resets the analyzer, takes a signature (the
  sequence above), and compares the three fields with its triple. The host table at `0x20a17970` in the shipped diagnostic is this
  table (entry word at +8; each triple packed as above, so bits 31 and 0 clear). The repeats in the table are tests that draw
  the same frame: indices 4, 6, 12 and 16 share one triple (17, 702, 877); 5 and 7 share (519, 989, 105); 8 and 10 share (920,
  383, 788); 9, 11, 15 and 19 share (398, 28, 16); 13 and 17 share (702, 784, 445); 14 and 18 share (801, 434, 704).

| Index | Test | Red | Green | Blue |
|---|---|---|---|---|
| 0 | red triangle | 274 | 669 | 330 |
| 1 | green triangle | 971 | 518 | 855 |
| 2 | blue triangle | 781 | 693 | 393 |
| 3 | alpha triangle | 5 | 217 | 282 |
| 4 | z triangle S1 T0 | 17 | 702 | 877 |
| 5 | z triangle S1 T1 | 519 | 989 | 105 |
| 6 | z triangle S1 T2 | 17 | 702 | 877 |
| 7 | z triangle S1 T3 | 519 | 989 | 105 |
| 8 | z triangle S1 T4 | 920 | 383 | 788 |
| 9 | z triangle S1 T5 | 398 | 28 | 16 |
| 10 | z triangle S1 T6 | 920 | 383 | 788 |
| 11 | z triangle S1 T7 | 398 | 28 | 16 |
| 12 | z triangle S2 T0 | 17 | 702 | 877 |
| 13 | z triangle S2 T1 | 702 | 784 | 445 |
| 14 | z triangle S2 T2 | 801 | 434 | 704 |
| 15 | z triangle S2 T3 | 398 | 28 | 16 |
| 16 | z triangle S2 T4 | 17 | 702 | 877 |
| 17 | z triangle S2 T5 | 702 | 784 | 445 |
| 18 | z triangle S2 T6 | 801 | 434 | 704 |
| 19 | z triangle S2 T7 | 398 | 28 | 16 |
| 20 | points | 691 | 711 | 174 |
| 21 | lines | 123 | 282 | 69 |
| 22 | polygon stipple | 271 | 862 | 630 |
| 23 | block fill | 716 | 71 | 840 |
| 24 | characters | 653 | 111 | 45 |
| 25 | TE1 textured polygon | 816 | 75 | 818 |
| 26 | TE1 untextured polygon | 101 | 773 | 146 |
| 27 | 3-D texture | 743 | 610 | 220 |
| 28 | 1-D texture | 163 | 509 | 1014 |
| 29 | texture load | 358 | 767 | 255 |
| 30 | scissored textured triangle | 349 | 281 | 877 |
| 31 | textured GL line | 436 | 585 | 183 |
| 32 | perspective texture | 264 | 296 | 312 |
| 33 | magnification | 735 | 722 | 873 |
| 34 | tall border | 664 | 638 | 516 |
| 35 | wide border | 50 | 849 | 736 |
| 36 | 4-D lookup table | 91 | 678 | 963 |
| 37 | multi-dimensional DMA | 800 | 311 | 827 |
| 38 | logic op | 317 | 154 | 34 |
| 39 | dither | 359 | 145 | 400 |
| 40 | untextured line | 242 | 408 | 98 |
| 41 | detail texture | 951 | 443 | 159 |

- They are not the 32-bit sums that the tests pass as their first argument (`0xc584ed6b` for the lines table and so on): the passed
  word is only printed (`0x2082b5c0` shows its fields on a mismatch). The two numbers are unrelated by the arithmetic of the
  data sheet; the sums stay what [the raster page](ide-raster-tests.md) says: the plain wrapping sum of the expected table words.
- `mg_crcwalk` is different: it loads a linear ramp into the gamma table (each entry is the index shifted left two places with
  both low bits set) and a matching colour-map ramp, then for each colour map (0, 1, and both) feeds a walking-one value through the
  diagnostic scan register on the pixel path (XMAP display-mode bits 13:11 select the diagnostic-scan source; bit 11 is RGB, bit
  12 graphics or video, bit 13 the diagnostic scan register) with the same value on the main-buffer select. Its expected triple comes from
  one of two places: a fixed table of precomputed triples, one per walking-one pattern per colour-map choice (for colour map 0
  and pattern `0x1`: red `0x3c0`, green `0xa8`, blue `0x10a`), or, without the shortcut, the software model above clocked over a
  whole 1280 by 1024 frame. The `0x2084dc80` routine in the shipped image is that frame loop and the constant table.

**Reproduction attempt (not reproduced; superseded by the model).** The analyzer above, with the enable gate read both ways, both reset
states (all zeros and all ones) and an all-black input, was clocked for every pixel count from 1 to 4,000,000 and the packed result compared with all 42
stored words. One chance-level hit came out (a 1 in 2 to 3 expectation for that many tries), so nothing was reproduced. The source
shows why: the stored triples are from the displayed test frames after XMAP, colour map and gamma, not from black, so a black-input
search could not hit them. A model should implement the exclusive-or analyzer on the actual 10-bit pixel stream. The
displayed frames behind individual triples remain **unknown** until each test's frame is rendered by the model and the analyzer
is run on it; a hit against the stored triple would settle both the frame and the model.

### 4.4 The genlock helper

The helper that sets and prints the genlock state (`ide` `0x208461a4`, usage `GenLockVal GenSyncVal`) calls the routine at
`0x208cbe40` (the diagnostic's `MgrasSetGenlock`), reads VC3 index `0x1e` back and prints whether bit 5 (`VC3 GENSYNC is set`)
and bit 6 (`VC3 GENLOCK is set`) are set. It is not in the 75-entry command table and has no direct call site, so it is
reached some other way or not at all; no suite in the field script calls it. Its only expectation is that bits 5 and 6 read
back as written.

## 5. What a model must do to pass the diagnostic

Not a hardware claim: this is the list of things the shipped diagnostic and the shipped drivers wait for, so a model that
provides them gets the video and sync parts of the suites to finish. Items marked (U) are unknown in detail.

1. **VC3 ports.** A byte write to `+0x072008` selects a register index; a 16-bit read at `+0x0720b0` returns that register; a
   32-bit write at `+0x072038` stores a 16-bit value (bits 23:8) at the index in bits 31:24. Registers `0x1d`, `0x1e` and `0x1f`
   must read back what was written.
2. **Line counter (index `0x0b`).** Advances with the display lines of the running timing, reaches at least 200 each frame, reads
   0 at the start of each frame, and wraps. It must do so for the tokens `0x107`, `0x139` and `0x159`, and also move on a
   board whose timing the kernel has started (the Digital Video driver's wait window is 5 lines either side of line 27 or 34).
3. **Cursor latch (index `0x0e`).** The current cursor X takes the written X at a frame boundary.
4. **Display control (index `0x1e`).** Bits 4:1 settable and clearable by the start and stop sequences; bit 0 settable (retrace
   enable); bits 5 and 6 settable by genlock requests and read back. No effect on the model's timing is needed for the
   diagnostic. For the kernel, bit 0 must make the retrace interrupt fire once per frame (inferred).
5. **Board configuration word (`+0x072408`).** Accepts writes of the values in section 1.4 without side effects the diagnostic
   observes; its reads still return the product word.
6. **Display-bus room (`+0x020100` bits 4:0).** Reads low enough that the `(n + 1) >> 1 < 8` test passes, or every VC3 and
   XMAP write stalls.
7. **Status bytes.** `+0x071308` and `+0x071708` bits 2:0 at least 2 (CMAP revisions; the diagnostic does not require them equal), bit 7 of `+0x071708` set for no
   option, the option probe at `+0x072c08` failing (reads that differ or an ID outside the accepted set) and `+0x072c08`
   not echoing `0x55` so the flat-panel probe fails.
8. **DAC signature analyzer.** DAC registers `0x10`, `0x11` and `0x12` return the data sheet's signature of the 10-bit pixel stream
   over one frame, with Command Register 4 (`0x20`, `0x40`, `0x80`) controlling it as in section 4.3, and the diagnostic's
   expected words depend on the exact displayed frame (unreproduced here). Without the analyzer the colour walk and every
   raster test with `-d` fail.
9. **For the Digital Video driver:** the HQ4 busy bit at `+0x020000` bit 12 clears within 200 polls after the DMA start stores,
   and the video-texture request's status codes of section 3.2.
10. **Not needed:** genlock lock status, swap-ready, external sync inputs, video-in signal detect. Nothing the diagnostic or
    kernel reads reports them.

## 6. DAC access, screen blanking and the identity checks

Source: the Octane diagnostic (`ide.IP30` 6.5.30; listing addresses are that object's), the 6.5.30 X server module and the
kernel. These are software expectations of a working board, not silicon measurements.

- **XMAP indexed registers** (`mg_xmapdcbreg`, `0xa80000002086907c`). With the index at `0x071c88` the test reads `0x071d00` under
  index byte 4 as the XMAP (PP1) revision and passes only on 0 or 1 (the shared bring-up path reads it the same way and keeps
  its low three bits); under index byte 8 it reads the FIFO capacity and passes only when the low nibble is 1; and it writes
  eight patterns to `0x071d80` under index byte 0 and reads them back in full ("main buffer select"), then under index 4 and
  compares the low 8 bits ("overlay buffer select"). `gfxinfo` prints the revision byte as the PP1 revision, and a captured
  ESI+T board prints `PP1 rev E`, a value of 4 that this test would fail; which side is wrong for E-series boards is unknown.
  The mode files `0x071e00` (tested mask `0x7fffff`) and `0x071e80` (mask `0x3ff`) are addressed with two index bytes, the entry
  number then 0, where the buffer select takes one; how the XMAP combines the two bytes is unknown. That the overlay buffer
  select at index 4 holds only 8 tested bits sits against the swap task's use of index 4 as a second mask word for windows 32
  and up ([two-engine boards](two-re.md#which-colour-buffer-scanout-shows)); unresolved until the kernel's index-4 write is
  read against this test.
- **VC3 register names** (`mg_vc3internalreg`, `0xa80000002083da2c`). The test stops timing, writes walking-one,
  walking-zero, 0 and `0xffff` patterns to registers 0 to `0x13` and requires full read-back. Names: 0 VID_EP, 1 CURS_EP, 2
  CURS_X_LOC, 3 CURS_Y_LOC, 4 DID_EP1, 5 DID_EP2, 6 SCAN_LENGTH, 7 RAM_ADDR, 8 VT_FRAME_TBL_PTR, 9 VT_LINE_SEQ_PTR, `0xa`
  VT_LINES_RUN, `0xb` VERT_LINE_COUNT, `0xc` CURS_TBL_PTR, `0xd` WORKING_CURS_Y, `0xe` CUR_CURSOR_X, `0xf` unused, `0x10`
  DID_FRAMETAB1, `0x11` DID_LINETAB1, `0x12` DID_FRAMETAB2, `0x13` DID_LINETAB2. Registers 4 and 5 are two display-ID entry
  points each with its own frame and line table, which agrees with the run-list layout in [visual buffers](visual-buffers.md) but
  does not say which serves the main planes. Register 7 is the SRAM address, so it reads back as the loaded address. Register
  `0x1f` carries the revision in bits 7:6 (`0xa80000002083e6b0`) and six status fields the diagnostic reports without judging
  (normal operation or soft reset, VTG, DID1 and DID2 FIFO underflow, cursor error, pixel-clock range).
- **DAC register access** (`mg_dacreset`, `0xa800000020854920`). DAC registers are addressed through the halfword at `0x071810`,
  register number in the high byte, and their data moves a byte at a time through `0x071910`. A byte write at `0x071811` sets the
  register number, which the halfword read shows in its high byte, not in its low byte (`registers.toml` and the kernel notes call
  `0x071811` the low byte of the address, by its offset; which byte lane a byte access uses is not derived, as
  [the DAC and XMAP page](../cmap/dac-and-xmap.md) says): the address test (`mg_dacaddrreg`, `0xa800000020853c2c`) writes a byte there and
  passes only when it reads back in bits 15:8 of the halfword, then writes the halfword with the pattern in its high byte and
  checks the same bits. The low byte is set only by a halfword write, as in `0x0402`, and is never read back. The reset pulses
  `0x071988` (3, 2, 3), writes `0x89` to command register 1 through the byte port (`0x071811` = 5, then data), writes register
  `0x0d00` = `0x40`, sets address 0 and requires it to read back 0, then reads register `0x0300` (DAC ID) and `0x0b00`
  (revision): ID `0x79` with revision 1 passes, ID `0x76` with revision 0 passes with a warning. It then writes and reads back,
  masked `0xff`, pixel mask `0x0400` = `0xff`, command registers `0x0500` = `0x89`, `0x0600` = `0xe4`, `0x0700` = `0xc0`,
  `0x0800` = `0x06` and cursor register `0x0402` = `0x01`. A captured desktop session writes `0x071811` = 5 and `0x89`, then the
  same `0x071810` addresses in the same order before each gamma-table load (`0xd00`, `0x400`, `0x500`, `0x600`, `0x700`, `0x800`,
  `0x402`, then 0), with the same data bytes except `0x0600`, which gets `0xec` there and `0xe4` in the diagnostic. Those
  writes are this register programming followed by address 0 for the table data. **Established** as software expectation from
  two SGI programs. The ADV7160/ADV7162 data sheet gives ID `0x79` to the ADV7162 and `0x76` to the ADV7160, so the DAC is the ADV7162,
  **inferred** from the ID match alone. **Settled by** the part's markings on a board, or an ID and revision read from one. The DAC mode test (`dactest`, error
  code `DAC005`) writes walking-one, walking-zero and fixed patterns to `0x071988` a byte at a time and requires each to read
  back whole as a byte; what the bits control beyond the reset pulse is unknown.
- **Screen blanking through the pixel mask.** The X server's screen saver blanks this board by zeroing the DAC pixel mask
  (**established** as software behaviour): `nfbSaveScreen` (`0x56b090`) calls the screen's blank hook with a flag that is 1
  when the saver turns on, and `mgrasBlankScreen` (`0x57efc0`) issues one ioctl, `0x6d670028`, carrying two byte writes,
  `0x071811` = 4 (DAC register `0x0400`, the pixel mask) then `0x071910` = 0 to blank or `0xff` to unblank. That is the
  path when the screen record's word at `+0xa0` is 0; when it is nonzero a helper (`0x58bcc0`) is called with 0 or `0xff`, a
  branch not examined. In a model run with the saver timed to 5 seconds, its expiry wrote exactly that pair with 0 and the next
  pointer movement wrote it with `0xff`; no VC3, XMAP or gamma write accompanied either (**observed**). The server's defaults
  on that disk were `timeout 600` and `prefer blanking yes`. What the display shows under a mask other than `0xff` is
  **inferred** (a common RAMDAC pixel read mask ANDs each component before the gamma table, and the ADV7160/ADV7162 data sheet
  (Analog Devices, Rev. 0, 1995, Figure 34 on page 23 and the Pixel Mask Register text on page 27) establishes register `004H`
  as the pixel mask register, an 8-bit read/write register whose bits are individually ANDed with the red, green and blue pixel
  input stream, `FFH` for normal operation: the server's 16-bit store of `0x0000` or `0xFFFF` is a bus-access width, and what
  the part does with the upper byte is unstated, with no effect on blank and restore; the register is `DAC_ADDR_PIXMASK` in
  `CMAP.h`, and the ADV473-class channels' port 2 stays inferred because no data sheet for that part is held); the part's power-up mask,
  partial-mask behaviour and whether the hardware cursor passes through the mask are **unknown**. The byte write at `0x071811`
  reaches register `0x0400` only if the address's low byte, kept from the last halfword write to `0x071810`, is 0; every
  captured gamma load ends with a halfword write of 0, and whether the board ignores the low byte for these registers is
  **unknown**.
- **Identity reads in the diagnostic's inventory** (`0xa80000002083e540`). It reads the board version bytes as the top bytes of
  32-bit reads of `0x072408` and `0x072488`. From the second: geometry-engine count in bits 1:0, GD revision in bits 3:2 (the
  kernel and the shared bring-up path take bits 4:2), product ID in bits 6:5. From the first: bits 1:0 equal to 1 mean four
  TRAMs (the kernel maps field values 0, 1 and 2 alike to four and 3 to none, [board identity](board-identity.md#product-id-and-what-it-decides); the two decodes agree only for 1). The diagnostic decodes product ID 2 as one RE4 and 3 as two and leaves the RE count untouched for 0 and 1; the shared
  bring-up path and the kernel decode 1 as one RE4 with no TRAM (the SI). The CMAP revision check (`mg_cmaprev`,
  `0xa800000020824794`) takes bits 2:0 of `0x071308` and of `0x071708`, reports an error and returns -1 when either is below
  2 and warns at 5 or above; the inventory warns when that result is 4 or more, which includes the -1 error return, and
  continues, so only 2 and 3 pass silently. Its "CMAP Revisions Mismatch" text is the message for a revision below 2; the two
  chips are never compared with each other. Bits 2:0 of `0x071308` are therefore the first CMAP's revision, beside the monitor ID the kernel takes from bits 7:4
  of the same byte. **Established** as software expectation.

## 7. The pointer's offset in the cursor registers

VC3 registers 2 and 3 hold the hardware cursor's X and Y, the same indices the VC2 uses for `CURSX` and `CURSY` (Linux
`include/video/newport.h`). **Inferred:** the value is the column and row of the 32 by 32 glyph's top-left pixel plus 31, so a
pair of (31, 31) puts the glyph's corner at the screen's corner. The evidence is what the 6.5.30 desktop wrote in a model run:
every enabled write fits register = pointer - hotspot + K with one K and a fixed hotspot per cursor shape.

| Shape's hotspot if K = 31 | Pointer | Written |
| --- | --- | --- |
| (0, 0) | (0, 0), (48, 48), (640, 512) | (31, 31), (79, 79), (671, 543) |
| (1, 1), the common arrow | (0, 0), (640, 512), (640, 700) | (30, 30), (670, 542), (670, 730) |
| (14, 1) | (0, 0) | (17, 30) |
| (13, 0) | (48, 48) | (66, 79) |

The trace fixes K minus the hotspot for each shape, not K alone; 31 is the smallest K that keeps every observed hotspot
non-negative. A larger K with every hotspot shifted equally is not excluded. A raw pair of (640, 512) is written before cursor
control bit 1 is set and looks like driver initialisation, not a pointer position. The VC2 sibling is consistent: the Linux
Newport console programs `CURSY` as the text row's top plus 31 and `CURSX` as the column's left edge plus 29, or 21 on board
revision 3 (that driver's glyph layout was not checked). The IRIX server writes the same offset on both axes for the VC3 in the
1280 by 1024 mode and no other mode was captured, so the X offset may vary with the video pipeline. **Settled by:** the VC3
specification, or real output with the pointer warped to a known position at pixel-exact capture (a photograph tells 31 from 0,
not 31 from 32).

## 8. The DAC's power-on state

The one chip on the board whose reset behaviour a held document gives is the colour DAC. The Analog Devices ADV7160/ADV7162 data sheet (Rev. 0, 1995, `graphics/analog-devices/adv7160_7162.pdf` in the Origami Library cache, printed and PDF page 24, "Power-On Reset") says the part resets itself when its supply rises, for 1 microsecond, and must not be accessed during it. After it the mode register and command registers 2 and 3 have every bit set, and the address register and command registers 1, 4 and 5 have every bit clear, and the pixel sequence restarts at A. **Established** for the part; that the board's DAC is that part rests on the identity read, which the diagnostic accepts at the ADV7162's value `0x79` (and at the ADV7160's `0x76` with a warning; see [the DAC and XMAP page](../cmap/dac-and-xmap.md)). The data sheet says nothing of how the board's PROM or the host interface resets the DAC afterwards, so what the registers hold when a driver first looks is the PROM's doing (see [state left in the board](prom-handoff.md#state-left-in-the-board)).

Searched the Library for a manual or specification with reset state for the other MGRAS chips (host interface, raster engine, texture engine, video controller, pixel processor) and found none: the Octane Technical Report (section 4.2.1) describes their roles and gives no register values, and the other Impact documents held are product guides. Those chips' reset values stay unknown.
